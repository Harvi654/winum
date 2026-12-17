"""Compare compositor samples and Win32 hit targets to the offline VM."""
# AI-assisted (Codex), original code. LGPL-2.1-or-later.
from pathlib import Path
import sys

reference = Path(__file__).with_name("windows-reference.txt").read_text().splitlines()
if len(reference) != 8:
    raise SystemExit("Incomplete Windows reference")
rows = Path(sys.argv[1]).read_text().splitlines()
failed = False
for arch in ("x86_64", "i686"):
    samples = [line.split()[1:] for line in rows if line.startswith(arch + " ")]
    if len(samples) != len(reference):
        raise SystemExit(f"{arch}: incomplete measurement")
    for expected, sample in zip(reference, samples):
        phase, swaps, hits, colors = expected.split()
        observed = dict(field.split("=", 1) for field in sample)
        for key, value in zip(("phase", "swaps", "hits", "compositor"), (phase, swaps, hits, colors)):
            if observed[key] != value:
                print(arch, phase, key, "expected", value, "got", observed[key])
                failed = True
sys.exit(int(failed))
