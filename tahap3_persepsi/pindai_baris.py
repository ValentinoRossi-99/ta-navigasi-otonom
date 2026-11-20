"""Cetak jarak median per pita baris di kolom tengah, untuk mencari batas lantai."""
import numpy as np
import pyrealsense2 as rs

pipe = rs.pipeline()
cfg = rs.config()
cfg.enable_stream(rs.stream.depth, 640, 480, rs.format.z16, 30)
prof = pipe.start(cfg)
skala = prof.get_device().first_depth_sensor().get_depth_scale()
try:
    for _ in range(30):
        pipe.wait_for_frames()
    d = np.asanyarray(pipe.wait_for_frames().get_depth_frame().get_data()) * skala
    for atas in range(0, 480, 40):
        pita = d[atas:atas + 40, 200:440]
        valid = pita[(pita > 0.3) & (pita < 6)]
        print("baris {:3d}-{:3d}: {}".format(
            atas, atas + 40, "{:.2f} m".format(np.median(valid)) if valid.size > 50 else "-"))
finally:
    pipe.stop()
