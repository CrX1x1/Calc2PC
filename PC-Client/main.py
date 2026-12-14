import asyncio
import os #env var
import ble
import gateway
try:
    TOKEN = os.environ.get("TOKEN") # careful with your discord token
except KeyError:
    raise RuntimeError("TOKEN env var not set, please set it to your user token.")
if TOKEN is None: #ai gave this suggestion
    raise RuntimeError("TOKEN env var not set, please set it to your user token.")
id_pair = tuple[int, int] #guild_id, channel_id

CHANNELS: dict[str, id_pair] = { #don't even try looking up the server id lol, it's random
    "general": (int(input("Enter guild ID: ")), int(input("Enter channel ID: "))),  # (guild_id, channel_id)
    "bot-commands": (8974539823587634555, 123456789012345678),  # Replace with your actual channel ID
}

CHANNEL_KEY = "general"

async def _injector(tx_queue: asyncio.Queue[bytes], max_len: int = 240):
    while True:
        try:
            raw = await asyncio.to_thread(input, "")
        except EOFError:
            return
        line = raw.strip("\r\n")
        if not line:
            continue
        await tx_queue.put(line.encode("utf-8")[:max_len - 1] + b"\n")

async def main() -> None:
    global ble, gateway, CHANNEL_KEY, TOKEN
    channel_id = CHANNELS.get(CHANNEL_KEY)
    if channel_id is None:
        raise ValueError(f"Channel key '{CHANNEL_KEY}' not found in CHANNELS dictionary.")

    tx_queue: asyncio.Queue[bytes] = asyncio.Queue()
    rx_queue: asyncio.Queue[bytes] = asyncio.Queue()

    ble = ble.BLEClient(tx_queue = tx_queue, rx_queue = rx_queue)
    gateway = gateway.DiscordGateway(token = TOKEN, guild_channel_id = channel_id, tx_queue = tx_queue, rx_queue = rx_queue)

    injector_task = asyncio.create_task(_injector(tx_queue))
    ble_task = asyncio.create_task(ble.run())
    try:
        await gateway.run()
    finally:
        ble.stop()
        ble_task.cancel()
        injector_task.cancel()
        await asyncio.gather(ble_task, injector_task, return_exceptions=True)

if __name__ == "__main__":
    try:
        asyncio.run(main())
    except KeyboardInterrupt:
        print("Exiting...")