import asyncio
from bleak import BleakScanner

async def run():
    print("Scanning... (this may take 5-10 seconds)")
    # Explicitly set a 10-second scan window
    devices = await BleakScanner.discover(timeout=10.0)
    
    if not devices:
        print("No devices found. Check if Bluetooth is enabled.")
    
    for d in devices:
        # d.address is the ID you are looking for
        print(f"Name: {d.name}, ID/Address: {d.address}")

asyncio.run(run())