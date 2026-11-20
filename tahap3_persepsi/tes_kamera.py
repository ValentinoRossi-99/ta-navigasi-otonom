"""Uji aliran RGB-D D455: cetak jarak titik tengah citra."""
import pyrealsense2 as rs

pipe = rs.pipeline()
cfg = rs.config()
cfg.enable_stream(rs.stream.depth, 640, 480, rs.format.z16, 30)
cfg.enable_stream(rs.stream.color, 640, 480, rs.format.bgr8, 30)
pipe.start(cfg)
align = rs.align(rs.stream.color)

try:
    for i in range(90):
        frames = align.process(pipe.wait_for_frames())
        d = frames.get_depth_frame()
        c = frames.get_color_frame()
        if not d or not c:
            continue
        if i % 10 == 0:
            print("jarak titik tengah: {:.3f} m".format(d.get_distance(320, 240)))
finally:
    pipe.stop()
