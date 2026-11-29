import serial
import time

print("Opening WROOM...")

wroom = serial.Serial("COM6", 115200, timeout=2)

print("WROOM PORT OPEN!")

time.sleep(2)

wroom.write(b"BACKEND:ONLINE\n")

print("Message sent!")

wroom.close()
print("Port closed.")