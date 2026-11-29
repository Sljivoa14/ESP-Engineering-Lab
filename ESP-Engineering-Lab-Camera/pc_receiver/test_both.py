import serial
import time

try:
    print("Opening camera COM4...")
    camera = serial.Serial("COM4", 115200, timeout=2)
    print("Camera connected!")

    time.sleep(1)

    print("Opening WROOM COM6...")
    wroom = serial.Serial("COM6", 115200, timeout=2)
    print("WROOM connected!")

    time.sleep(2)

    wroom.write(b"BACKEND:ONLINE\n")
    print("Sent BACKEND:ONLINE to WROOM")

    camera.close()
    wroom.close()

    print("Both ports tested successfully!")

except serial.SerialException as e:
    print("SERIAL ERROR:", e)
    