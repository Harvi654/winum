"""Read K1 phase markers on stdin and sample the active KWin window."""
import re
import subprocess
import sys
import tempfile
from pathlib import Path
from time import monotonic

from PIL import Image

N3 = ("move", "frame")
PHASES = {
    **{mode: "green quiet late blue" for mode in N3},
    "original": "green raised blue repaint cyan",
    "hide": "green hidden shown blue",
    "repaint": "green hidden hidden-yellow shown blue",
}
MARK = re.compile(r"sample=(local|remote)/([a-z-]+) foreground=([01]) outer=(\d+)x(\d+) origin=(-?\d+),(-?\d+) colors=[KRGBCY?]{3}")
PALETTE = {"K": (0,0,0), "G": (0,255,0), "B": (0,0,255), "R": (255,0,0),
           "Y": (255,255,0), "C": (0,255,255)}


def color(image, box):
    limits = image.crop(box).getextrema()
    for name, rgb in PALETTE.items():
        if all(lo >= value - 32 and hi <= value + 32
               for (lo, hi), value in zip(limits, rgb)):
            return name
    return "?"


def read_scene(image, geometry, n3=False):
    w, h, x, y = geometry
    if not (0 <= x <= w-400 and 0 <= y <= h-240):
        return "geometry"
    if image.size == (400, 240):
        x = y = 0
    elif image.size != (w, h):
        return "size"
    if "A" in image.getbands() and image.getchannel("A").crop((x,y,x+400,y+240)).getextrema()[0] < 250:
        return "transparent"
    client = image.crop((x,y,x+400,y+240)).convert("RGB")
    for box in ((4,4,396,36), (4,204,396,236), (4,40,36,200), (364,40,396,200)):
        if color(client, box) != "K":
            return "margins"
    # Check the interiors, not just the three reference points.
    regions = ((40,80), (80,160), (160,280), (280,320), (320,360)) if n3 else (
        (40,160), (160,280), (280,360))
    code = "".join(color(client, (a+3,43,b-3,197))
                   for a,b in regions)
    return code if "?" not in code else "mixed"


def capture(geometry, n3=False):
    # A new private directory for each request prevents reuse after failure.
    try:
        with tempfile.TemporaryDirectory(dir="/dev/shm", prefix="k1-") as tmp:
            output = Path(tmp) / "window.png"
            result = subprocess.run(["spectacle", "-b", "-n", "-a", "-o", str(output)],
                                    stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL,
                                    stdin=subprocess.DEVNULL, timeout=1.35)
            if result.returncode or not output.is_file():
                return "capture"
            with Image.open(output) as image:
                return read_scene(image, geometry, n3)
    except subprocess.TimeoutExpired:
        return "timeout"
    except (OSError, ValueError, Image.DecompressionBombError):
        return "image"


def observe(lines, mode, grab=None):
    if grab is None:
        grab = lambda geometry: capture(geometry, mode in N3)
    expected = [(scene, phase) for scene in ("local","remote") for phase in PHASES[mode].split()]
    seen = []
    samples = {}
    complete = True
    ended = False
    for line in lines:
        line = line.rstrip("\r\n")
        print(line, flush=True)
        if line == "measurement=complete":
            ended = True
        if not line.startswith("sample="):
            continue
        match = MARK.fullmatch(line)
        if not match:
            complete = False
            continue
        scene, phase, focus, *geometry = match.groups()
        seen.append((scene, phase))
        start = monotonic()
        result = grab(tuple(map(int, geometry))) if focus == "1" else "focus"
        elapsed = round((monotonic()-start)*1000)
        if elapsed >= 1500:
            result = "late"
        if not re.fullmatch("[KRGBCY]{5}" if mode in N3 else "[KRGBCY]{3}", result):
            complete = False
        elif result[-1] != ("Y" if mode == "repaint" and phase in ("hidden-yellow","shown","blue") else "R"):
            result += "-control"
            complete = False
        elif mode in N3:
            # Keep unexpected edge colors visible. Only the producer core
            # after an explicit swap and the far red control gate sampling.
            if phase in ("green", "blue") and result[1] != phase[0].upper():
                result += "-core"
                complete = False
        elif phase in ("green", "blue", "cyan") and result[0] != phase[0].upper():
            result += "-strip"
            complete = False
        samples[scene, phase] = result
        print(f"visual={scene}/{phase} result={result} ms={elapsed}", flush=True)
    complete = complete and seen == expected and ended
    print("visual_status=" + ("sampled" if complete else "INCOMPLETE"))
    if complete:
        differences = [f"{phase}:{samples['local', phase]}/{samples['remote', phase]}"
                       for phase in PHASES[mode].split()
                       if samples["local", phase] != samples["remote", phase]]
        print("visual_local_remote_diffs=" + (",".join(differences) or "none"))
    return complete


if __name__ == "__main__":
    sys.exit(0 if observe(sys.stdin, sys.argv[1]) else 2)
