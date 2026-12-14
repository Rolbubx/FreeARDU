#!/usr/bin/env python3
"""FreeARDU screen simulator: shows the frames the firmware sends over UART.

Run the simulation firmware in Renode (see Renode_sim.resc), which exposes
the UART as a pseudo-terminal at /tmp/freeardu-display, then:

    python3 tools/sim_window.py                        # reads /tmp/freeardu-display
    python3 tools/sim_window.py --pty /tmp/freeardu-display --zoom 2

Frame format (sent by drivers/display/sim.c):
    "FRAM" | width (u16 LE) | height (u16 LE) | width*height RGB565 pixels

Other UART text is skipped.
"""
import argparse
import os
import queue
import struct
import threading
import time
import tty

MAGIC = b"FRAM"


def read_frames(stream_chunks):
    """Yields (width, height, rgb565_bytes) from an iterable of byte chunks."""
    buf = bytearray()
    for chunk in stream_chunks:
        buf += chunk
        while True:
            i = buf.find(MAGIC)
            if i < 0:
                del buf[:-(len(MAGIC) - 1)]   # keep a possible partial magic
                break
            if len(buf) < i + 8:
                del buf[:i]
                break
            w, h = struct.unpack_from("<HH", buf, i + 4)
            end = i + 8 + w * h * 2
            if len(buf) < end:
                del buf[:i]
                break
            yield w, h, bytes(buf[i + 8:end])
            del buf[:end]


def rgb565_to_ppm(w, h, data):
    """Converts a frame to a binary PPM (P6), which tkinter reads directly."""
    out = bytearray(w * h * 3)
    j = 0
    for k in range(0, len(data), 2):
        p = (data[k] << 8) | data[k + 1]
        out[j] = ((p >> 11) & 0x1F) * 255 // 31
        out[j + 1] = ((p >> 5) & 0x3F) * 255 // 63
        out[j + 2] = (p & 0x1F) * 255 // 31
        j += 3
    return b"P6 %d %d 255\n" % (w, h) + bytes(out)


def pty_chunks(path, timeout=30.0):
    """Raw bytes from Renode's pseudo-terminal (no telnet escaping)."""
    deadline = time.monotonic() + timeout
    while not os.path.exists(path):
        if time.monotonic() > deadline:
            raise SystemExit(f"{path} does not exist: start Renode first (Renode_sim.resc)")
        time.sleep(0.2)
    fd = os.open(path, os.O_RDWR | os.O_NOCTTY)
    tty.setraw(fd)
    try:
        while True:
            chunk = os.read(fd, 65536)
            if not chunk:
                return
            yield chunk
    finally:
        os.close(fd)


def main():
    try:
        import tkinter as tk
    except ImportError:
        raise SystemExit("tkinter is missing: install python3-tk (Debian/Ubuntu) or use the Python from python.org")

    ap = argparse.ArgumentParser(description="FreeARDU screen simulator")
    ap.add_argument("--pty", default="/tmp/freeardu-display")
    ap.add_argument("--zoom", type=int, default=2)
    args = ap.parse_args()

    frames = queue.Queue()

    def reader():
        for w, h, data in read_frames(pty_chunks(args.pty)):
            # keep only the newest frame if the window is behind
            while not frames.empty():
                try:
                    frames.get_nowait()
                except queue.Empty:
                    break
            frames.put((w, h, data))
        frames.put(None)

    threading.Thread(target=reader, daemon=True).start()

    root = tk.Tk()
    root.title("FreeARDU simulator")
    label = tk.Label(root, bd=0)
    label.pack()
    state = {"img": None}

    def poll():
        try:
            item = frames.get_nowait()
        except queue.Empty:
            item = False
        if item is None:
            root.destroy()
            return
        if item:
            w, h, data = item
            img = tk.PhotoImage(data=rgb565_to_ppm(w, h, data))
            if args.zoom > 1:
                img = img.zoom(args.zoom)
            state["img"] = img        # keep a reference or tkinter drops it
            label.configure(image=img)
        root.after(15, poll)

    poll()
    root.mainloop()


if __name__ == "__main__":
    main()
