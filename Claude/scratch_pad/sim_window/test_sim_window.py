import sys
sys.dont_write_bytecode = True
import sys, struct, importlib.util
import os
ROOT = os.path.abspath(os.path.join(os.path.dirname(__file__), "..", "..", ".."))
spec = importlib.util.spec_from_file_location("sw", os.path.join(ROOT, "tools", "sim_window.py"))
sw = importlib.util.module_from_spec(spec); spec.loader.exec_module(sw)

def frame(w, h, pix):
    return b"FRAM" + struct.pack("<HH", w, h) + bytes(pix)

# two frames: 2x1 px (red, green) and 1x2 px (blue, white), with UART text between and split chunks
f1 = frame(2, 1, [0xF8, 0x00, 0x07, 0xE0])
f2 = frame(1, 2, [0x00, 0x1F, 0xFF, 0xFF])
stream = b"Version 1.0\r\n> " + f1 + b"noise FR" + f2 + b"\r\n"
chunks = [stream[i:i+3] for i in range(0, len(stream), 3)]   # worst-case splitting
got = list(sw.read_frames(chunks))
assert len(got) == 2, got
assert got[0] == (2, 1, bytes([0xF8, 0x00, 0x07, 0xE0])), got[0]
assert got[1] == (1, 2, bytes([0x00, 0x1F, 0xFF, 0xFF])), got[1]
ppm = sw.rgb565_to_ppm(2, 1, bytes([0xF8, 0x00, 0x07, 0xE0]))
assert ppm == b"P6 2 1 255\n" + bytes([255,0,0, 0,255,0]), ppm
print("sim_window parser: ALL PASSED")
