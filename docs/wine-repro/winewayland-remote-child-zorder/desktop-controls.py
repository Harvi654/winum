"""Observe the nested compositor's X output while the Wine applications use Wayland."""
import os
import statistics
import subprocess
import sys
import time
from collections import Counter
from pathlib import Path

from PIL import ImageGrab

out = Path(sys.argv[1])
host = os.environ.copy()
guest = host.copy()
guest.pop("DISPLAY")
guest["WINEDEBUG"] = "-all,+pid,trace+loaddll"


def key(*args):
    subprocess.run(["xdotool", *args], env=host, check=True, timeout=5)


def capture():
    return ImageGrab.grab(xdisplay=host["DISPLAY"]).convert("RGB")


def color(rgb):
    r, g, b = rgb
    if r > 135 and r > 2 * max(b, g):
        return "red"
    if g > 120 and g > 2 * max(r, b):
        return "green"
    if b > 135 and b > 2 * max(r, g):
        return "blue"
    return "other"


def find_red_center():
    image = capture()
    points = [(x, y) for y in range(0, image.height, 8) for x in range(0, image.width, 8)
              if color(image.getpixel((x, y))) == "red"]
    if len(points) < 100:
        return None
    pt = tuple(int(statistics.median(axis)) for axis in zip(*points))
    return pt if color(image.getpixel(pt)) == "red" else None


def wait_ready(process, log, marker):
    until = time.monotonic() + 40
    while process.poll() is None and time.monotonic() < until:
        if marker in log.read_text(errors="replace") and (point := find_red_center()):
            return point
        time.sleep(0.25)
    raise RuntimeError(f"No rendered red client for {log.stem}")


def run(label, exe, args):
    log = out / (label + ".log")
    with log.open("w") as stream:
        process = subprocess.Popen(["wine", "C:\\order\\" + exe, *args], env=guest,
                                   stdout=stream, stderr=subprocess.STDOUT)
        try:
            layered = label == "layered"
            pt = wait_ready(process, log, "presented image" if layered else "child A ")
            if layered:
                key("mousemove", str(pt[0] + 20), str(pt[1]), "mousedown", "1")
                pixels = Counter()
                try:
                    for _ in range(15):
                        time.sleep(0.18)
                        pixels[color(capture().getpixel(pt))] += 1
                finally:
                    key("mouseup", "1")
                print("layered_compositor_samples", dict(pixels))
                if len({"red", "green", "blue"}.intersection(pixels)) < 2:
                    raise RuntimeError("The drag produced fewer than two displayed colors")
            else:
                print(label, "before=red")
                key("key", "space")
                marker = "helper: child B " if label == "foreign" else "child B "
                until = time.monotonic() + 8
                while marker not in log.read_text(errors="replace") and time.monotonic() < until:
                    time.sleep(0.1)
                time.sleep(0.75)
                print(label, "with_B=" + color(capture().getpixel(pt)))
                key("key", "space")
                time.sleep(0.3)
                print(label, "removed_300ms=" + color(capture().getpixel(pt)))
                time.sleep(1.7)
                print(label, "removed_2s=" + color(capture().getpixel(pt)))
            key("key", "Escape")
            if process.wait(timeout=12):
                raise RuntimeError(f"{label} exited with {process.returncode}")
        finally:
            subprocess.run(["wineserver", "-k"], env=guest, timeout=10)
            process.wait(timeout=12)
    text = log.read_text(errors="replace")
    if "winewayland.drv" not in text or "winex11.drv" in text or "FAIL" in text:
        raise RuntimeError(f"{label}: driver or application failure")
    evidence = [line for line in text.splitlines() if
                ("destroyed after " in line and " presents" in line) or "layered popup:" in line
                or (label == "foreign" and "helper process ended" in line)]
    if not evidence:
        raise RuntimeError(f"{label}: input sequence not acknowledged")
    print(*evidence, sep="\n")


for placement in ("plain", "raise", "nested", "foreign"):
    args = ["manual"] if placement == "plain" else ["manual", placement]
    run(placement, "present-stack-vk-x86_64.exe", args)
run("layered", "present-drag-vk-x86_64.exe", ["child", "layered"])
