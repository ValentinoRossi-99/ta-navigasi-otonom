"""Tahap 1: uji protokol serial dan watchdog.
Pemakaian: python tes_serial.py [/dev/ttyUSB0]
"""
import sys
import time

import serial

port = sys.argv[1] if len(sys.argv) > 1 else "/dev/ttyUSB0"
ser = serial.Serial(port, 115200, timeout=0.02)
time.sleep(2.0)  # Mega me-reset diri saat port dibuka
ser.reset_input_buffer()


def kirim(vx, vy, w):
    ser.write("V,{:.3f},{:.3f},{:.3f}\n".format(vx, vy, w).encode())


def baca():
    s = ser.readline().decode(errors="ignore").strip()
    if s:
        print(s)


print("Fase 1: kirim perintah 20 Hz selama 2 detik")
t0 = time.time()
while time.time() - t0 < 2.0:
    kirim(0.2, 0.0, 0.1)
    time.sleep(0.03)
    baca()

print("Fase 2: berhenti mengirim selama 1 detik, harapannya muncul STOP")
t0 = time.time()
while time.time() - t0 < 1.0:
    baca()

print("Fase 3: kirim paket rusak, harapannya ERR")
ser.write(b"X,1,2,3\n")
time.sleep(0.1)
baca()

ser.close()
