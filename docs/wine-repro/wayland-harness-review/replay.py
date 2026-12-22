"""Reproduce the historical analyzer's blind spots on generated PNGs."""
import hashlib
from pathlib import Path
import subprocess
import sys
import tempfile

from PIL import Image

REV = "eac71115ef7f4fd8d334d70876a4a6a5e5d4d629"
DIGEST = "94b31c2f3546585dc94eee54d338cee48d27b967031a3fa13a7ad70a32224401"
BLUE = (0, 0, 255)
GREEN = (0, 255, 0)
BLACK = (0, 0, 0)
WHITE = (255, 255, 255)


def fixtures(scale):
    w, h = int(640 * scale), int(480 * scale)
    bottom = h - int(20 * scale)
    base = Image.new("RGB", (w, h), GREEN)
    yield "green-only", base.copy()
    base.paste(BLUE, (w // 4, h // 2, 3 * w // 4, bottom))
    yield "valid", base
    for name, color, box in [
        ("all-blue", BLUE, (0, 0, w, h)),
        ("partial-stripe", WHITE, (0, h - 2, w // 3, h)),
        ("missing-center", BLACK, (w // 8, h // 8, 7 * w // 8, 3 * h // 8)),
        ("overflow", BLUE, (w // 4, bottom, 3 * w // 4, h)),
        ("lower-black", BLACK, (w // 4, 4 * h // 5, 3 * w // 4, bottom)),
        ("full-stripe", WHITE, (0, h - 2, w, h)),
    ]:
        image = base.copy()
        image.paste(color, box)
        yield name, image


def main():
    source = subprocess.check_output(
        ["git", "show", REV + ":tools/wayland-harness/analyze.py"])
    if hashlib.sha256(source).hexdigest() != DIGEST:
        sys.exit("Unexpected analyzer content")
    mismatches = 0
    with tempfile.TemporaryDirectory() as folder:
        probe = Path(folder) / "analyze.py"
        probe.write_bytes(source)
        for scale in (1, 1.25):
            for name, image in fixtures(scale):
                png = probe.with_name(f"{scale}-{name}.png")
                image.save(png)
                out = subprocess.check_output(
                    [sys.executable, "-I", str(probe), str(png),
                     "0", "0", "640", "480", str(scale)], text=True, timeout=10)
                verdict = out.split()[-1]
                if verdict not in ("ok=True", "ok=False"):
                    sys.exit("Missing analyzer verdict")
                expected = name == "valid"
                mismatches += (verdict == "ok=True") != expected
                print(scale, name, f"expected={expected}", verdict)
    print(f"mismatches={mismatches}")
    return int(bool(mismatches))


if __name__ == "__main__":
    sys.exit(main())
