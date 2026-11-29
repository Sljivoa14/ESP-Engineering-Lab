import serial
import time

print("Testing ESP32-S3 on COM4...")

try:
    ser = serial.Serial("COM4", 115200, timeout=2)

    print("COM4 OPENED SUCCESSFULLY!")

    time.sleep(2)

    for i in range(5):
        data = ser.readline()
        print(data.decode(errors="ignore").strip())

    ser.close()
    print("COM4 CLOSED SUCCESSFULLY!")

except serial.SerialException as e:
    print("ERROR:", e)