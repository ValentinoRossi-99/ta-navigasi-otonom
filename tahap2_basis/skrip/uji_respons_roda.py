"""Respons langkah satu roda, dicatat ke CSV.
Pemakaian : python uji_respons_roda.py PORT RODA TARGET_RPS [DURASI_DETIK]
Contoh    : python uji_respons_roda.py /dev/ttyUSB0 1 0.8
Hasil     : bukti/respons_roda1_0.8.csv
Target dalam putaran per detik. Langkah naik terjadi 0,5 detik setelah mulai.
"""
import csv
import os
import sys
import time

import serial

if len(sys.argv) < 4:
    sys.exit(__doc__)
port = sys.argv[1]
roda = int(sys.argv[2])
target = float(sys.argv[3])
durasi = float(sys.argv[4]) if len(sys.argv) > 4 else 4.0
if roda not in (1, 2, 3):
    sys.exit("RODA harus 1, 2, atau 3")

ser = serial.Serial(port, 115200, timeout=0.02)
time.sleep(2.0)  # Mega me-reset diri saat port dibuka
ser.reset_input_buffer()


def kirim(t):
    v = [0.0, 0.0, 0.0]
    v[roda - 1] = t
    ser.write("W,{:.3f},{:.3f},{:.3f}\n".format(*v).encode())


os.makedirs("bukti", exist_ok=True)
nama = "bukti/respons_roda{}_{}.csv".format(roda, target)
ser.write(b"S\n")      # membuka kunci pengaman dari uji sebelumnya
ser.write(b"L,1\n")

with open(nama, "w", newline="") as f:
    w = csv.writer(f)
    w.writerow(["ms", "target1", "target2", "target3",
                "ukur1", "ukur2", "ukur3", "pwm1", "pwm2", "pwm3"])
    t0 = time.time()
    t_kirim = 0.0
    while time.time() - t0 < durasi:
        if time.time() - t_kirim > 0.1:          # perintah tiap 100 ms agar watchdog tidak aktif
            kirim(target if time.time() - t0 > 0.5 else 0.0)
            t_kirim = time.time()
        s = ser.readline().decode(errors="ignore").strip()
        if s.startswith("T,"):
            p = s.split(",")
            if len(p) == 11:
                w.writerow(p[1:])
        elif s.startswith("ERR,ENC"):
            print("PENGAMAN AKTIF dari Arduino:", s,
                  "(encoder tidak menghitung saat motor diberi daya)")
            break

ser.write(b"S\n")
ser.write(b"L,0\n")
ser.close()
print("selesai ->", nama)
