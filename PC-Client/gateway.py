import asyncio
import io
from typing import Optional
import discord #ensure it is discord.py-self
import PIL
from datetime import timezone, timedelta, datetime

TYPING_TTL = timedelta(seconds=10) 
TYPING_INTERVAL = 5

id_pair = tuple[int, int] #guild_id, channel_id

def resize_image(image: PIL.Image.Image, max_h: int = 40, max_w: int = 200) -> PIL.Image.Image:
    # resize image to fit. allow wide images but constrain height more
    o_w, o_h = image.size
    if o_h <= 0 or o_w <= 0:
        raise ValueError("magical image size, woah")

    w_scale = max(1, round(o_w * (max_h / o_h)))
    resized = image.resize((w_scale, max_h), PIL.Image.Resampling.LANCZOS)

    if resized.width > max_w:
        resized = resized.crop((0, 0, max_w, resized.height))
    return resized

class DiscordGateway:
    def __init__(self, token: str,
                 guild_channel_id: id_pair,
                 tx_queue: asyncio.Queue[bytes],
                 rx_queue: asyncio.Queue[bytes],
                 max_len: int = 240,
    ) -> None:
        self.token = token
        self.guild_id, self.channel_id = guild_channel_id
        self.tx_queue = tx_queue
        self.rx_queue = rx_queue
        self.max_len = max_len
        self.client = discord.Client()
        self._resolved_channel_id: Optional[int] = None
        self._resolved_channel: Optional[discord.abc.Messageable] = None
        self._typing: dict[int, tuple[str, datetime]] = {}
        self._register_events()

    def _register_events(self) -> None:
        @self.client.event
        async def on_ready() -> None:
            print(f"[Discord] Logged in as {self.client.user}")
            print(f"[Discord] Connected to guild ID {self.guild_id}, channel ID {self.channel_id}")

        @self.client.event
        async def on_message(message: discord.Message) -> None:
            '''
            if message.author == self.client.user:
                return
            ''' # don't ignore self messages, use as indicator to show that the message has been received by discord overlords
            self._typing.pop(message.author.id, None) # bye bye, they already spat it out
            if not message.channel or message.channel.id != self.channel_id:
                return
            if not message.guild or message.guild.id != self.guild_id:
                return
            parts: list[str] = []
            if message.content:
                parts.append(message.content)
            # only number of files
            if message.attachments:
                parts.append(f"{len(message.attachments)} attachment(s)")
            # experimental approach: include 30*40px downscaled image.
            # skipped for now, don't feel like it and calc is in grayscale palettized mode.
            '''
            if message.attachments:
                for attachment in message.attachments:
                    if attachment.content_type and (attachment.content_type.startswith("image/") or attachment.filename.lower().endswith((".png", ".jpg", ".jpeg", ".gif"))):
                        try:
                            if attachment.size > 1024 * 1024:  # Skip images and files larger than 1MB
                                print(f"[Discord] Skipping attachment {attachment.filename}, size {attachment.size} bytes (too large).")
                                continue
                            image_bytes = await attachment.read()
                            image = PIL.Image.open(io.BytesIO(image_bytes))
                            image = resize_image(image, max_h=40, max_w=30)
                            parts.append(f"[Image: {attachment.filename}, size: {image.size}]")
                        except Exception as e:
                            print(f"[Discord] Failed to process image attachment: {e}")
                    else:
                        print(f"[Discord] non-image attachment {attachment.filename} skipped.")
            '''
            if not parts:
                return
            dt = message.created_at
            if dt.tzinfo is None:
                dt = dt.replace(tzinfo=timezone.utc)
            ts = dt.astimezone().strftime("%H:%M:%S")
            formatted_message = f"[{ts}]|{message.author.name}|{' '.join(parts)}"
            text = formatted_message.replace("\n", " ") # fix suggested by AI
            await self.tx_queue.put(text.encode("utf-8")[: self.max_len - 1] + b"\n")
        @self.client.event
        async def on_typing(channel, user, when) -> None:
            if user.id == self.client.user.id:
                return
            if channel.id == self.channel_id:
                now = datetime.now(timezone.utc)
                self._typing[user.id] = (user.name, now + TYPING_TTL)


    async def _resolve_channel(self, target_id: int) -> Optional[discord.abc.Messageable]:
        if self._resolved_channel_id == target_id and self._resolved_channel is not None:
            return self._resolved_channel
        guild = self.client.get_guild(self.guild_id)
        if guild is not None:
            channel = guild.get_channel(target_id)
        else:
            channel  = self.client.get_channel(target_id)
        if channel is None:
            try:
                channel = await self.client.fetch_channel(target_id)
            except discord.NotFound:
                print(f"[Discord] Channel with ID {target_id} not found.")
                return None
            except discord.Forbidden:
                print(f"[Discord] Forbidden to access channel with ID {target_id}.")
                return None
            except discord.HTTPException as e:
                print(f"[Discord] HTTP error while fetching channel: {e}")
                return None
        if target_id == self.channel_id:
            self._resolved_channel = channel
            self._resolved_channel_id = target_id
        return channel

    async def switch_channel(self, channel_id: int) -> None:
        self._typing.clear()
        """Resolve and activate a new channel for incoming and outgoing messages."""
        channel = await self._resolve_channel(channel_id)
        if channel is None:
            print(f"[Discord] Failed to switch to channel ID {channel_id}.")
            return
        self.channel_id = channel_id
        self._resolved_channel = channel
        self._resolved_channel_id = channel_id
        print(f"[Discord] Switched to channel ID {channel_id}.")

    async def _rx_consumer(self) -> None:
        await self.client.wait_until_ready()
        while not self.client.is_closed():
            data = await self.rx_queue.get()
            try:
                text = data.decode("utf-8", errors="replace").strip()
                if text:
                    channel_id = self.channel_id
                    channel = self._resolved_channel if self._resolved_channel_id == channel_id else None
                    if channel is None:
                        channel = self.client.get_channel(channel_id)
                        if channel is None:
                            channel = await self.client.fetch_channel(channel_id)
                        if channel_id == self.channel_id:
                            self._resolved_channel = channel
                            self._resolved_channel_id = channel_id
                    if text.startswith("/ch "):
                        channel_id_str = text[4:].strip()
                        if channel_id_str.isdigit():
                            await self.switch_channel(int(channel_id_str))
                        continue
                    if channel_id == self.channel_id and channel is not None:
                        await channel.send(text)
            except discord.HTTPException as e:
                print(f"[Discord] Failed to send message: {e}")
            except Exception as e:
                print(f"[Discord] Unexpected error: {e}")
            finally:
                self.rx_queue.task_done()
    async def _typing_cleanup(self) -> None:
        await self.client.wait_until_ready()

        while not self.client.is_closed():
            now = datetime.now(timezone.utc)
            expired = [
                uid for uid, (_, expiry) in self._typing.items()
                if expiry <= now
            ]
            for uid in expired:
                self._typing.pop(uid, None)

            usernames = ",".join(name for name, _ in self._typing.values())
            text = f"TYPING|{usernames}"
            await self.tx_queue.put(text.encode("utf-8")[: self.max_len - 1] + b"\n")
            await asyncio.sleep(TYPING_INTERVAL)
    async def run(self) -> None:
        typing_task = asyncio.create_task(self._typing_cleanup())
        task = asyncio.create_task(self._rx_consumer())
        try:
            await self.client.start(self.token)
        finally:
            typing_task.cancel()
            task.cancel()
            await asyncio.gather(typing_task, task, return_exceptions=True)