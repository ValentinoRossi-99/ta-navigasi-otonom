"""Deteksi ArUco, jarak dari pose (solvePnP) dibandingkan jarak dari depth."""
import time

import cv2
import numpy as np
import pyrealsense2 as rs

UKURAN_MARKER_M = 0.120   # GANTI: sisi persegi hitam hasil cetak, dalam meter
ID_TARGET = 0

kamus = cv2.aruco.getPredefinedDictionary(cv2.aruco.DICT_4X4_50)
detektor = cv2.aruco.ArucoDetector(kamus, cv2.aruco.DetectorParameters())

h = UKURAN_MARKER_M / 2.0
OBJ = np.array([[-h, h, 0], [h, h, 0], [h, -h, 0], [-h, -h, 0]], dtype=np.float32)

pipe = rs.pipeline()
cfg = rs.config()
cfg.enable_stream(rs.stream.depth, 640, 480, rs.format.z16, 30)
cfg.enable_stream(rs.stream.color, 640, 480, rs.format.bgr8, 30)
prof = pipe.start(cfg)
skala = prof.get_device().first_depth_sensor().get_depth_scale()
align = rs.align(rs.stream.color)
intr = prof.get_stream(rs.stream.color).as_video_stream_profile().get_intrinsics()
K = np.array([[intr.fx, 0, intr.ppx], [0, intr.fy, intr.ppy], [0, 0, 1]], dtype=np.float64)
D = np.array(intr.coeffs, dtype=np.float64)


def jarak_depth(depth_img, cx, cy, r=4):
    """Median depth di jendela kecil sekitar titik tengah marker."""
    patch = depth_img[max(cy - r, 0):cy + r + 1, max(cx - r, 0):cx + r + 1]
    nilai = patch[patch > 0]
    return float(np.median(nilai)) * skala if nilai.size else None


t_cetak = 0.0
try:
    while True:
        frames = align.process(pipe.wait_for_frames())
        df, cf = frames.get_depth_frame(), frames.get_color_frame()
        if not df or not cf:
            continue
        depth = np.asanyarray(df.get_data())
        warna = np.asanyarray(cf.get_data())

        sudut, ids, _ = detektor.detectMarkers(warna)
        if ids is not None:
            cv2.aruco.drawDetectedMarkers(warna, sudut, ids)
            for c, i in zip(sudut, ids.flatten()):
                if i != ID_TARGET:
                    continue
                pts = c.reshape(4, 2).astype(np.float32)
                ok, rvec, tvec = cv2.solvePnP(OBJ, pts, K, D, flags=cv2.SOLVEPNP_IPPE_SQUARE)
                if not ok:
                    continue
                x, y, z = tvec.flatten()
                cx, cy = pts.mean(axis=0).astype(int)
                zd = jarak_depth(depth, int(cx), int(cy))
                t1 = "pose  Z={:.3f} m  X={:+.3f} m".format(z, x)
                t2 = "depth Z=" + ("{:.3f} m".format(zd) if zd else "n/a")
                cv2.putText(warna, t1, (10, 25), cv2.FONT_HERSHEY_SIMPLEX, 0.6, (0, 255, 0), 2)
                cv2.putText(warna, t2, (10, 50), cv2.FONT_HERSHEY_SIMPLEX, 0.6, (0, 255, 255), 2)
                if time.time() - t_cetak > 0.5:
                    print(t1, "|", t2)
                    t_cetak = time.time()

        cv2.imshow("aruco", warna)
        if cv2.waitKey(1) & 0xFF == ord("q"):
            break
finally:
    pipe.stop()
    cv2.destroyAllWindows()
