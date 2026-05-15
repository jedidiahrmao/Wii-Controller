import asyncio # allows for asynchronous programming; to listen to two controllers at a time
from bleak import BleakClient # communicates with BLE devices
from pynput.keyboard import Key, Controller # to press the keyboard

# --- CONFIGURATION ---
DEVICE_1 = {"addr": "34:85:18:6C:F6:35", "name": "ESP_1"} # specific address for ESP1 (WASD)
DEVICE_2 = {"addr": "34:85:18:6D:05:89", "name": "ESP_2"} # address for ESP2 (arrows)
CHARACTERISTIC_UUID = "6E400003-B5A3-F393-E0A9-E50E24DCCA9E" # exactly the transmit characteristic ID from the ESP32

keyboard = Controller() # define the keyboard object

# Specialized handlers to press the keyboard for each ESP
def handle_device_1(sender, data):
    message = data.decode('utf-8').strip() # decode the message 
    print(f"[{DEVICE_1['name']}] Received: {message}") # for troubleshooting
    if message == "D_ON": 
        keyboard.press('d') 
        keyboard.release('w')
    elif message == "A_ON": 
        keyboard.press('a')
        keyboard.release('w')
    elif message == "S_ON": 
        keyboard.press('s')
        keyboard.release('w')
    elif message == "OFF": 
        keyboard.release('d')
        keyboard.release('a')
        keyboard.release('w')
        keyboard.release('s')
    elif message == "JUMP_ON":
        keyboard.press('w')

def handle_device_2(sender, data): # same thing, but for arrows
    message = data.decode('utf-8').strip()
    # print(f"[{DEVICE_2['name']}] Received: {message}")
    if message == "RIGHT_ON": 
        keyboard.press(Key.right)
        keyboard.release(Key.up)
    elif message == "LEFT_ON": 
        keyboard.press(Key.left)
        keyboard.release(Key.up)
    elif message == "DOWN_ON": 
        keyboard.press(Key.down)
        keyboard.release(Key.up)
    elif message == "OFF": 
        keyboard.release(Key.right)
        keyboard.release(Key.left)
        keyboard.release(Key.down)
        keyboard.release(Key.up)
    elif message == "UP_ON":
        keyboard.press(Key.up)

async def connect_and_listen(device_info, handler): # async function
    """Function to manage the connection for a single device."""
    while True:
        try:
            print(f"Attempting to connect to {device_info['name']} ({device_info['addr']})...")
            async with BleakClient(device_info['addr']) as client: # assign address to client variable
                print(f"Connected to {device_info['name']}") # notification that we connected
                await client.start_notify(CHARACTERISTIC_UUID, handler) # start notifying (bleak) from the transmit UUID
                while client.is_connected:
                    await asyncio.sleep(1) # allow other tasks to run during this 1 section
        except Exception as e: # if error, wait 5 seconds and attempt a reconnect
            print(f"Connection error on {device_info['name']}: {e}. Retrying in 5s...")
            await asyncio.sleep(5)

async def main():
    # Run both connections concurrently
    await asyncio.gather(connect_and_listen(DEVICE_1, handle_device_1),
        connect_and_listen(DEVICE_2, handle_device_2)
    )

if __name__ == "__main__":
    asyncio.run(main())