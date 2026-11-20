"""Modul persepsi Tahap 3: marker ArUco dan zona rintangan dari depth D455.

Dipanggil oleh kendali reaktif (Tahap 4). Parameter pemasangan kamera ada di
KONFIG supaya mudah diubah tanpa menyentuh logika. Sengaja ditulis kompatibel
dengan Python 3.6 dan OpenCV lama untuk Jetson Nano.
"""
import math
import time

import cv2
import numpy as np
import pyrealsense2 as rs

KONFIG = {
    "ukuran_marker_m": 0.12,   # ganti sesuai hasil ukur penggaris
    "id_target": 0,
    "baris_atas": 160,         # SEMENTARA: tentukan setelah kamera terpasang
    "baris_bawah": 320,        # SEMENTARA
    "jarak_min": 0.3,
    "jarak_maks": 3.0,
    "persentil": 5,
    "min_piksel_valid": 200,
    "toleransi_fusi": 0.15,    # selisih relatif pose dan depth yang masih dianggap cocok
}


class Persepsi:
    def __init__(self, konfig=None):
        self.k = dict(KONFIG)
        if konfig:
            self.k.update(konfig)
        kamus = cv2.aruco.getPredefinedDictionary(cv2.aruco.DICT_4X4_50)
        if hasattr(cv2.aruco, "ArucoDetector"):
            det = cv2.aruco.ArucoDetector(kamus, cv2.aruco.DetectorParameters())
            self._deteksi = det.detectMarkers
        else:  # OpenCV lama (umum di Jetson Nano)
            par = cv2.aruco.DetectorParameters_create()
            self._deteksi = lambda img: cv2.aruco.detectMarkers(img, kamus, parameters=par)
        h = self.k["ukuran_marker_m"] / 2.0
        self._obj = np.array([[-h, h, 0], [h, h, 0], [h, -h, 0], [-h, -h, 0]],
                             dtype=np.float32)
        self._pipe = None

    def mulai(self):
        self._pipe = rs.pipeline()
        cfg = rs.config()
        cfg.enable_stream(rs.stream.depth, 640, 480, rs.format.z16, 30)
        cfg.enable_stream(rs.stream.color, 640, 480, rs.format.bgr8, 30)
        prof = self._pipe.start(cfg)
        self._skala = prof.get_device().first_depth_sensor().get_depth_scale()
        self._align = rs.align(rs.stream.color)
        i = prof.get_stream(rs.stream.color).as_video_stream_profile().get_intrinsics()
        self._K = np.array([[i.fx, 0, i.ppx], [0, i.fy, i.ppy], [0, 0, 1]],
                           dtype=np.float64)
        self._D = np.array(i.coeffs, dtype=np.float64)

    def tutup(self):
        if self._pipe is not None:
            self._pipe.stop()
            self._pipe = None

    def baca(self):
        """Satu frame -> dict hasil persepsi, atau None kalau frame tidak lengkap."""
        frames = self._align.process(self._pipe.wait_for_frames())
        df, cf = frames.get_depth_frame(), frames.get_color_frame()
        if not df or not cf:
            return None
        depth_m = np.asanyarray(df.get_data()).astype(np.float32) * self._skala
        citra = np.asanyarray(cf.get_data())
        hasil = {"waktu": time.time(), "citra": citra}
        hasil.update(self._marker(citra, depth_m))
        hasil["zona"] = self._zona(depth_m)   # (kiri, tengah, kanan), None = tidak ada data
        return hasil

    def _marker(self, citra, depth_m):
        out = {"marker": False, "jarak_pose": None, "jarak_depth": None,
               "jarak": None, "x": None, "sudut_deg": None, "pts": None}
        sudut, ids, _ = self._deteksi(citra)
        if ids is None:
            return out
        for c, i in zip(sudut, ids.flatten()):
            if i != self.k["id_target"]:
                continue
            pts = c.reshape(4, 2).astype(np.float32)
            ok, _, tvec = cv2.solvePnP(self._obj, pts, self._K, self._D,
                                       flags=cv2.SOLVEPNP_IPPE_SQUARE)
            if not ok:
                continue
            x, _, z = tvec.flatten()
            cx, cy = [int(v) for v in pts.mean(axis=0)]
            zd = self._jarak_depth(depth_m, cx, cy)
            out.update(marker=True, jarak_pose=float(z), jarak_depth=zd,
                       x=float(x), sudut_deg=math.degrees(math.atan2(x, z)),
                       jarak=self._fusi(float(z), zd), pts=pts)
            break
        return out

    @staticmethod
    def _jarak_depth(depth_m, cx, cy, r=4):
        patch = depth_m[max(cy - r, 0):cy + r + 1, max(cx - r, 0):cx + r + 1]
        v = patch[patch > 0]
        return float(np.median(v)) if v.size else None

    def _fusi(self, zp, zd):
        """Aturan awal: kalau pose dan depth cocok, rata-ratakan; kalau tidak, pakai pose.
        Perbaiki aturan ini setelah ada data galat per jarak."""
        if zd is None:
            return zp
        if abs(zd - zp) / zp < self.k["toleransi_fusi"]:
            return 0.5 * (zp + zd)
        return zp

    def _zona(self, depth_m):
        pita = depth_m[self.k["baris_atas"]:self.k["baris_bawah"], :]
        hasil = []
        for a, b in ((0, 213), (213, 427), (427, 640)):
            z = pita[:, a:b]
            v = z[(z > self.k["jarak_min"]) & (z < self.k["jarak_maks"])]
            ok = v.size >= self.k["min_piksel_valid"]
            hasil.append(float(np.percentile(v, self.k["persentil"])) if ok else None)
        return tuple(hasil)


def _f(v):
    return "-" if v is None else "{:.2f}".format(v)


if __name__ == "__main__":
    p = Persepsi()
    p.mulai()
    t = 0.0
    try:
        while True:
            h = p.baca()
            if h is None:
                continue
            if time.time() - t > 0.5:
                print("marker={} jarak={} sudut={} zona={}".format(
                    h["marker"], _f(h["jarak"]), _f(h["sudut_deg"]),
                    tuple(_f(z) for z in h["zona"])))
                t = time.time()
            cv2.imshow("persepsi", h["citra"])
            if cv2.waitKey(1) & 0xFF == ord("q"):
                break
    finally:
        p.tutup()
        cv2.destroyAllWindows()
