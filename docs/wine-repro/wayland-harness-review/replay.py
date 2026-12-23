"""Reproduce the historical analyzer's blind spots on generated PNGs."""
import argparse
import hashlib
from pathlib import Path
import subprocess
import sys
import tempfile



REV = "eac71115ef7f4fd8d334d70876a4a6a5e5d4d629"
DIGEST = "94b31c2f3546585dc94eee54d338cee48d27b967031a3fa13a7ad70a32224401"
BLUE = (0, 0, 255)
GREEN = (0, 255, 0)
BLACK = (0, 0, 0)
WHITE = (255, 255, 255)


def fixtures(scale):
    from PIL import Image
    w, h = int(640 * scale), int(480 * scale)
    bottom = h - int(20 * scale)
    base = Image.new("RGB", (w, h), GREEN)
    yield "green-only", base.copy()
    base.paste(BLUE, (w // 4, h // 2, 3 * w // 4, bottom))
    yield "valid", base
    for name, left, right in [
        ("shifted", w // 4 + 16, 3 * w // 4 + 16),
        ("undersized", w // 4 + 16, 3 * w // 4 - 16),
    ]:
        image = Image.new("RGB", (w, h), GREEN)
        image.paste(BLUE, (left, h // 2, right, bottom))
        yield name, image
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
    from PIL import Image
    parser = argparse.ArgumentParser()
    parser.add_argument("--analyzer", type=Path, help="trusted local replacement")
    args = parser.parse_args()
    if args.analyzer:
        source = args.analyzer.read_bytes()
    else:
        source = subprocess.check_output(
            ["git", "show", REV + ":tools/wayland-harness/analyze.py"])
        if hashlib.sha256(source).hexdigest() != DIGEST:
            raise ValueError("unexpected historical analyzer")
    print("sha256=" + hashlib.sha256(source).hexdigest())
    mismatches = total = 0
    with tempfile.TemporaryDirectory() as folder:
        probe = Path(folder) / "analyze.py"
        probe.write_bytes(source)
        for scale in (1, 1.25):
            for name, image in fixtures(scale):
                if name == "valid":
                    # Preserve the origin case and add a displaced capture.
                    cases = [(0, 0), (10, 4)]
                else:
                    cases = [(0, 0)]
                for x, y in cases:
                    png = probe.with_name(f"{scale}-{name}-{x}-{y}.png")
                    capture = Image.new("RGB", (image.width + 32, image.height + 32), BLACK)
                    capture.paste(image, (round(x * scale), round(y * scale)))
                    capture.save(png)
                    out = subprocess.check_output(
                        [sys.executable, "-I", str(probe), str(png),
                         str(x), str(y), "640", "480", str(scale)], text=True, timeout=10)
                    fields = [v for v in out.split() if v.startswith("ok=")]
                    if fields not in (["ok=True"], ["ok=False"]):
                        raise ValueError("missing or ambiguous analyzer verdict")
                    expected = name == "valid"
                    mismatches += (fields[0] == "ok=True") != expected
                    total += 1
                    print(scale, name, x, y, f"expected={expected}", fields[0])
    print("FAIL" if mismatches else "PASS", f"cases={total} mismatches={mismatches}")
    return int(bool(mismatches))


if __name__ == "__main__":
    try:
        sys.exit(main())
    except (ImportError, OSError, ValueError, subprocess.SubprocessError) as error:
        print("INCOMPLETE", error, file=sys.stderr)
        sys.exit(2)
