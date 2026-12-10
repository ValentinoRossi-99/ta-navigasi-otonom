"""Respons langkah di lantai dan metrik otomatis.
Pemakaian: python uji_pid_lantai.py ETIKET [vx vy w durasi]
Contoh   : python uji_pid_lantai.py dasar 0.1 0 0 3
"""
import csv, os, sys, time
import serial

etiket = sys.argv[1]
vx, vy, w = (float(a) for a in sys.argv[2:5]) if len(sys.argv) >= 5 else (0.1, 0.0, 0.0)
dur = float(sys.argv[5]) if len(sys.argv) > 5 else 3.0
perintah = "V,{},{},{}\n".format(vx, vy, w).encode()

s = serial.Serial("/dev/ttyUSB0", 115200, timeout=0.01)
time.sleep(2.2); s.reset_input_buffer()
s.write(b"S\n"); s.write(b"L,1\n")
rows = []
t0 = time.time(); tk = 0
while time.time() - t0 < dur:
    if time.time() - tk > 0.1:
        s.write(perintah); tk = time.time()
    l = s.readline().decode(errors="ignore").strip()
    if l.startswith("T,"):
        try:
            rows.append([float(x) for x in l.split(",")[1:]])
        except ValueError:
            pass
    elif l and not l.startswith("OK"):
        print(">>", l)
s.write(b"S\n"); s.write(b"L,0\n"); s.close()

os.makedirs("bukti", exist_ok=True)
nama = "bukti/pid_{}.csv".format(etiket)
with open(nama, "w", newline="") as f:
    wr = csv.writer(f)
    wr.writerow(["ms", "t1", "t2", "t3", "u1", "u2", "u3", "p1", "p2", "p3"])
    wr.writerows(rows)

mulai = next((r[0] for r in rows if any(abs(x) > 0.02 for x in r[1:4])), None)
if mulai is None:
    sys.exit("tidak ada data dengan target aktif")
print("etiket:", etiket, "| perintah:", perintah.decode().strip(), "| data:", len(rows), "baris")
print("roda  target  puncak  lonjakan%  naik90%(s)  tenang10%(s)  tunak   galat%  pwm_tunak")
for i in range(3):
    tg = max(abs(r[1 + i]) for r in rows)
    if tg < 0.05:
        continue
    seri = [((r[0] - mulai) / 1000.0, abs(r[4 + i]), abs(r[7 + i])) for r in rows if r[0] >= mulai]
    puncak = max(x[1] for x in seri)
    naik = next((x[0] for x in seri if x[1] >= 0.9 * tg), float("nan"))
    tenang = 0.0
    for x in seri:
        if abs(x[1] - tg) > 0.1 * tg:
            tenang = x[0]
    akhir = [x for x in seri if x[0] >= seri[-1][0] - 1.0]
    tunak = sum(x[1] for x in akhir) / len(akhir)
    pwm = sum(x[2] for x in akhir) / len(akhir)
    print("{:>4}  {:6.3f}  {:6.3f}  {:8.1f}  {:10.2f}  {:12.2f}  {:6.3f}  {:6.1f}  {:8.1f}".format(
        i + 1, tg, puncak, 100 * (puncak - tg) / tg, naik, tenang, tunak, 100 * (tunak - tg) / tg, pwm))
print("disimpan ->", nama)
