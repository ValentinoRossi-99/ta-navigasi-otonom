"""Zona rintangan dari depth: kiri, tengah, kanan."""
import time

import cv2
import numpy as np
import pyrealsense2 as rs

BARIS_ATAS, BARIS_BAWAH = 160, 320    # pita horizontal yang dianalisis (piksel)
JARAK_MIN, JARAK_MAX = 0.3, 3.0       # abaikan data di luar rentang ini (m)
BATAS_BAHAYA, BATAS_WASPADA = 0.6, 1.0
PERSENTIL = 5                         # jarak "terdekat" yang tahan noise

pipe = rs.pipeline()
cfg = rs.config()
cfg.enable_stream(rs.stream.depth, 640, 480, rs.format.z16, 30)
cfg.enable_stream(rs.stream.color, 640, 480, rs.format.bgr8, 30)
prof = pipe.start(cfg)
skala = prof.get_device().first_depth_sensor().get_depth_scale()
align = rs.align(rs.stream.color)

BATAS_KOLOM = [(0, 213), (213, 427), (427, 640)]
NAMA = ["kiri", "tengah", "kanan"]


def jarak_zona(zona_m):
    valid = zona_m[(zona_m > JARAK_MIN) & (zona_m < JARAK_MAX)]
    if valid.size < 200:        # terlalu sedikit data valid, anggap kosong
        return None
    return float(np.percentile(valid, PERSENTIL))


def warna_zona(j):
    if j is None:
        return (160, 160, 160)
    if j < BATAS_BAHAYA:
        return (0, 0, 255)
    if j < BATAS_WASPADA:
        return (0, 255, 255)
    return (0, 200, 0)


t_cetak = 0.0
try:
    while True:
        frames = align.process(pipe.wait_for_frames())
        df, cf = frames.get_depth_frame(), frames.get_color_frame()
        if not df or not cf:
            continue
        depth_m = np.asanyarray(df.get_data()).astype(np.float32) * skala
        warna = np.asanyarray(cf.get_data())
        pita = depth_m[BARIS_ATAS:BARIS_BAWAH, :]

        hasil = []
        for (a, b), nama in zip(BATAS_KOLOM, NAMA):
            j = jarak_zona(pita[:, a:b])
            hasil.append(j)
            w = warna_zona(j)
            cv2.rectangle(warna, (a, BARIS_ATAS), (b - 1, BARIS_BAWAH), w, 2)
            teks = "{}: {}".format(nama, "{:.2f} m".format(j) if j else "kosong")
            cv2.putText(warna, teks, (a + 8, BARIS_ATAS + 24),
                        cv2.FONT_HERSHEY_SIMPLEX, 0.6, w, 2)

        if time.time() - t_cetak > 0.5:
            print(" | ".join("{} {}".format(n, "{:.2f}".format(j) if j else "-")
                             for n, j in zip(NAMA, hasil)))
            t_cetak = time.time()

        cv2.imshow("zona rintangan", warna)
        if cv2.waitKey(1) & 0xFF == ord("q"):
            break
finally:
    pipe.stop()
    cv2.destroyAllWindows()
