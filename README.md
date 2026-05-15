# Wii Controller

This gets two ESP32s with gyroscope/accelerometer units to press WASD (and arrow keys) to play two-player games.

The ```AWD_BLE.ino``` file is meant to be uploaded onto one ESP32 connected with a BMI160 gyroscope/accelerometer unit. The ```LUR_BLE``` is meant to be uploaded onto the second.

Run ```FindDevices.py``` to find the addresses of the two ESP32s and edit their UUIDs (addresses) in ```RunScript.py```.

Then, power the ESP32s and run ```RunScript.py``` on your laptop to run the game. Make sure you click in the game, as the project works by simply simulating a keyboard.
