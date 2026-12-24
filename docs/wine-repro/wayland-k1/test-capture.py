from contextlib import redirect_stdout
from io import StringIO
from unittest.mock import patch
from PIL import Image
from capture import observe, read_scene, capture, PHASES

outer = (408,274,4,30)
frame = Image.new("RGB",(408,274),"white")
frame.paste("black",(4,30,404,270))
frame.paste("red",(164,70,364,230))
frame.paste("lime",(44,70,284,230))
assert read_scene(frame, outer) == "GGR"
assert read_scene(frame.crop((4,30,404,270)), outer) == "GGR"
assert read_scene(frame, (409,274,4,30)) == "size"
damaged = frame.copy()
damaged.putpixel((150,90), (255,0,0))
assert read_scene(damaged, outer) == "mixed"
damaged.putpixel((20,60), (255,0,0))
assert read_scene(damaged, outer) == "margins"
with patch("capture.subprocess.run") as run:
    run.return_value.returncode = 0
    assert capture(outer) == "capture"
    run.return_value.returncode = 1
    assert capture(outer) == "capture"


def check(lines, colors, ok):
    stream = StringIO()
    seq = iter(colors)
    with redirect_stdout(stream):
        assert observe(lines, "repaint", lambda geometry: next(seq)) == ok
    return stream.getvalue()


lines = [f"sample={scene}/{phase} foreground=1 outer=408x274 origin=4,30 colors=???"
         for scene in ("local","remote") for phase in PHASES["repaint"].split()]
lines.append("measurement=complete")
colors = ["GGR","KGR","KYY","KYY","BBY"] * 2
assert check(lines, colors, True).count("result=KYY") == 4
assert "INCOMPLETE" in check(lines[1:],colors[1:],False)
assert "INCOMPLETE" in check(lines[:-1],colors,False)
assert "focus" in check([lines[0].replace("foreground=1","foreground=0")] + lines[1:], colors[1:],False)
assert "control" in check(lines,["GGK"]+colors[1:],False)
assert "strip" in check(lines,["KGR"]+colors[1:],False)

# Invoke the real capture path with a stand-in for Spectacle, including
# nonzero status after writing an otherwise valid image.
import os
import tempfile
from pathlib import Path

with tempfile.TemporaryDirectory() as work:
    stub = Path(work) / "spectacle"
    frame.save(Path(work) / "scene.png")
    stub.write_text("""#!/bin/sh
test "$1 $2 $3 $4" = "-b -n -a -o" || exit 3
cp "$SCENE" "$5"
echo "$5" >> "$HISTORY"
exit "$CAPTURE_RC"
""")
    stub.chmod(0o755)
    history = Path(work) / "history"
    with patch.dict(os.environ, PATH=work+":"+os.environ["PATH"], HISTORY=str(history),
                    SCENE=str(Path(work) / "scene.png"), CAPTURE_RC="0"):
        assert capture(outer) == "GGR"
        os.environ["CAPTURE_RC"] = "1"
        assert capture(outer) == "capture"
    paths = history.read_text().splitlines()
    assert len(set(paths)) == 2 and all(not Path(name).exists() for name in paths)

assert "visual_local_remote_diffs=none" in check(lines, colors, True)
changed = colors.copy()
changed[7:9] = ["GGY", "GGY"]
assert "visual_local_remote_diffs=hidden-yellow:KYY/GGY,shown:KYY/GGY" in check(lines, changed, True)
assert "visual_local_remote_diffs=" not in check(lines[:-1], colors, False)

assert read_scene(frame, outer, True) == "GGGRR"
moved = frame.copy()
moved.paste("black", (44,70,84,230))
moved.paste("lime", (84,70,324,230))
assert read_scene(moved, outer, True) == "KGGGR"
for mode in ("move", "frame"):
    lines = [f"sample={scene}/{phase} foreground=1 outer=408x274 origin=4,30 colors=???"
             for scene in ("local","remote") for phase in PHASES[mode].split()]
    lines.append("measurement=complete")
    for start, ok in [("GGGRR",True), ("KKRRR",False), ("GGR",False)]:
        seq = iter([start,"KGGGR","KGGGR","KBBBR","GGGRR","KKRRR","KKRRR","KBBBR"])
        with redirect_stdout(StringIO()) as out:
            assert observe(lines, mode, lambda geometry: next(seq)) == ok
        if ok:
            assert "visual_local_remote_diffs=quiet:KGGGR/KKRRR,late:KGGGR/KKRRR" in out.getvalue()
