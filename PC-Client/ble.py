import asyncio
from typing import Callable, Optional
from bleak import BleakClient, BleakScanner

DEVICE_NAME = "Calc2PC_BLE"
WRITE_UUID = "78bb167d-4a9a-4f36-8b30-03887a6e9f7e"
NOTIFY_UUID = "78bb167d-4a9a-4f36-8b30-03887a6e9f7f"

class BLEClient:
    def __init__(self, tx_queue: asyncio.Queue[bytes],
                 rx_queue: asyncio.Queue[bytes],
                 device_name: str = DEVICE_NAME,
                 write_uuid: str = WRITE_UUID,
                 notify_uuid: str = NOTIFY_UUID,
                 on_status: Optional[Callable[[str], None]] = None) -> None:
        self.tx_queue = tx_queue
        self.rx_queue = rx_queue
        self.device_name = device_name
        self.write_uuid = write_uuid
        self.notify_uuid = notify_uuid
        self.on_status = on_status or (lambda status: print(f"[BLEClient] {status}"))
        self._stop_event = asyncio.Event()
        self._rx_buf = bytearray()
    def stop(self) -> None:
        self._stop_event.set()

    async def _handle_notify(self, _sender, data: bytearray) -> None:
        self._rx_buf += data
        while (i := self._rx_buf.find(b"\n")) != -1:# this patch suggested and done by AI
            line = bytes(self._rx_buf[:i])
            del self._rx_buf[:i + 1]
            if line:
                await self.rx_queue.put(line)
    async def run(self) -> None:
        while not self._stop_event.is_set():
            try:
                self.on_status(f"Scanning for {self.device_name}...")
                devices = await BleakScanner.find_device_by_name(self.device_name, timeout=5.0)
                if devices is None:
                    await asyncio.sleep(1)
                    continue

                self.on_status(f"Found {self.device_name}, connecting...")
                async with BleakClient(devices) as client:
                    self.on_status(f"Connected to {self.device_name}, subscribing to notifications...")
                    await client.start_notify(self.notify_uuid, self._handle_notify)

                    while client.is_connected and not self._stop_event.is_set():
                        try:
                            data = await asyncio.wait_for(self.tx_queue.get(), timeout=1.0)
                        except asyncio.TimeoutError:
                            continue

                        try:
                            chunk = max(20, client.mtu_size - 3)  # BLE payload size limit
                            for i in range(0, len(data), chunk):
                                await client.write_gatt_char(self.write_uuid, data[i:i + chunk], response=False)
                        finally:
                            self.tx_queue.task_done()
            except asyncio.CancelledError:
                break
            except Exception as e:
                self.on_status(f"Error: {e}, retrying...")
                await asyncio.sleep(1)