"""Check RGB samples from the compositor output, including every captured MR frame."""

from pathlib import Path
import re
import sys


def read_pixels(path):
    result = {}
    for line in path.read_text().splitlines():
        name, *samples = line.split()
        result[name] = {
            sample.split("=", 1)[0]: tuple(map(int, re.findall(r"\d+", sample.split("=", 1)[1])[:3]))
            for sample in samples
        }
    return result


def near(pixel, reference):
    return len(pixel) == 3 and all(abs(a - b) <= 12 for a, b in zip(pixel, reference))


def main(results):
    green, red, black = (30, 180, 90), (210, 45, 70), (0, 0, 0)
    passed = True
    for variant in ("baseline", "b"):
        pixels = read_pixels(results / f"{variant}-pixels.txt")
        before, after = pixels["before"], pixels["after"]
        expected = black if variant == "baseline" else green
        match = (near(before["control"], green) and near(before["corner"], expected)
                 and near(before["covered"], expected) and near(after["control"], green)
                 and near(after["corner"], green) and near(after["covered"], red))
        print(f"{variant}: before={before}, after={after}, matched={match}")
        passed &= match

    frames = (results / "b-ordinary.rgb").read_bytes()
    frame_bytes = 16 * 16 * 3
    if len(frames) % frame_bytes:
        raise ValueError("Incomplete screenshot frame")
    values = [sum(frames[offset:offset + frame_bytes]) // frame_bytes
              for offset in range(0, len(frames), frame_bytes)]
    first_white = next((i for i, value in enumerate(values) if value >= 240), len(values))
    observed = values[first_white:]
    dark = sum(value < 220 for value in observed)
    print(f"MR 12321: sampled={len(values)}, white-onward={len(observed)}, dark={dark}")
    return passed and len(observed) >= 300 and dark == 0


if __name__ == "__main__":
    sys.exit(0 if main(Path(sys.argv[1])) else 1)
