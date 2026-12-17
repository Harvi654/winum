"""Sample a nested Weston display on a private Xvfb server in CI."""
# AI-assisted (Codex), original code. LGPL-2.1-or-later.
import os
import re
import subprocess
import sys
import time
from pathlib import Path

from PIL import ImageGrab


def sample(image, box):
    # The test paints exactly one magenta square on its black root.
    r, g, b = image.split()
    mask = r.point(lambda v: 255 if v > 220 else 0)
    mask.paste(0, mask=g.point(lambda v: 255 if v > 30 else 0))
    mask.paste(0, mask=b.point(lambda v: 255 if v < 220 else 0))
    marker = mask.getbbox()
    if not marker or mask.histogram()[255] != 24 * 24:
        raise RuntimeError(f"Unusable client origin marker {marker}")
    left, top, right, bottom = marker
    if right - left != 24 or bottom - top != 24:
        raise RuntimeError(f"Unexpected marker size {marker}")
    x, y, w, h = box
    points = [(12, 12), (40, 12), (12, 40), (40, 40), (100, 100),
              (-16, 72), (w + 16, 72), (72, -16), (72, h + 16),
              (w - 12, h - 12), (228, 72)]
    colors = []
    for dx, dy in points:
        u, v = left - 12 + x + dx, top - 12 + y + dy
        if not (0 <= u < image.width and 0 <= v < image.height):
            raise RuntimeError("Probe outside the nested display")
        colors.append("%02x%02x%02x" % image.getpixel((u, v)))
    return colors


def observe(out, arch):
    env = dict(os.environ, WINEDEBUG="-all,+pid,trace+loaddll,trace+waylanddrv")
    del env["DISPLAY"]
    stdout = out / (arch + ".out")
    stderr = out / (arch + ".log")
    with stdout.open("wb") as stream, stderr.open("wb") as log:
        proc = subprocess.Popen(["wine", rf"C:\clip\client-clip-{arch}.exe", "--step"],
                                stdout=stream, stderr=log, env=env)
        rows = []
        try:
            for index in range(8):
                deadline = time.monotonic() + 35
                while True:
                    data = stdout.read_text(errors="replace")
                    lines = re.findall(r"^phase=.* hits=[CPR?]{11}$", data, re.M)
                    if len(lines) == index + 1:
                        break
                    if proc.poll() is not None or time.monotonic() >= deadline:
                        raise RuntimeError(f"Missing sample {index} for {arch}: {data[-240:]}")
                    time.sleep(0.1)
                fields = dict(item.split("=") for item in lines[-1].split())
                image = ImageGrab.grab(xdisplay=os.environ["DISPLAY"]).convert("RGB")
                colors = sample(image, tuple(map(int, fields["box"].split(","))))
                print(arch, lines[-1].split(" rgb=")[0], "hits=" + fields["hits"],
                      "compositor=" + ",".join(colors), flush=True)
                rows.append(colors)
                subprocess.run(["xdotool", "key", "space"], check=True, timeout=5)
            if proc.wait(timeout=12) or "measurement=complete samples=8 swaps=4" not in stdout.read_text():
                raise RuntimeError("Incomplete measurement")
        finally:
            if proc.poll() is None:
                proc.terminate()
                proc.wait(timeout=5)
    loads = stderr.read_text(errors="replace").lower()
    if "winewayland.drv" not in loads or "winex11.drv" in loads:
        raise RuntimeError("Wrong graphics driver")
    if len(set(rows[0][:5])) < 2:
        raise RuntimeError("Full-size color control unavailable")
    return rows


if __name__ == "__main__":
    directory = Path(sys.argv[1])
    results = [observe(directory, arch) for arch in ("x86_64", "i686")]
    print("matching_architectures=" + str(results[0] == results[1]))
