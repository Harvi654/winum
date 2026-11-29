"""Count completed exception repetitions and the targeted YMM failures."""

from pathlib import Path
import re
import sys

SUMMARY = re.compile(r"^[0-9a-f]+:exception: .* (\d+) failures?\)", re.M)
PROBE = re.compile(r"XSTATE_PROBE bits=(32|64) EnabledFeatures=(\S+) GetEnabledXStateFeatures=(\S+)")
YMM = re.compile(r"Test failed: xstate-extended-context: Got unexpected data (?:0x)?0, i [04]\.")
EXIT = re.compile(r"^exit=(\d+)$", re.M)

root = Path(sys.argv[1])
print("# Same-runner Wine 11.23 XState comparison\n")
print("```")
print((root / "cpu.txt").read_text().rstrip())
print("```\n")
print("| Variant | Arch | Complete | Runs with YMM failures | YMM assertions | Runs with any failures | XState probe |")
print("| --- | --- | --- | --- | --- | --- | --- |")
counts = {}
incomplete = False
for variant in ("vanilla", "series"):
    for arch, bits in (("i386", "32"), ("x86_64", "64")):
        completed = targeted = assertions = failed = 0
        masks = set()
        for attempt in range(1, 11):
            file = root / variant / "logs" / f"{arch}-{attempt:02}.txt"
            if not file.is_file():
                continue
            log = file.read_text(errors="replace")
            tests = SUMMARY.findall(log)
            exit_status = EXIT.search(log)
            probes = PROBE.findall(log)
            if not tests or not exit_status or not probes or exit_status[1] in ("124", "137"):
                continue
            for actual_bits, shared, api in probes:
                if actual_bits != bits:
                    raise RuntimeError(f"unexpected architecture in {file}")
                masks.add(f"shared={shared}, API={api}")
            completed += 1
            n = len(YMM.findall(log))
            targeted += bool(n)
            assertions += n
            failed += int(tests[-1]) != 0 or exit_status[1] != "0"
        counts[variant, arch] = targeted
        incomplete |= completed != 10
        print(f"| {variant} | {arch} | {completed}/10 | {targeted} | {assertions} | {failed} | {'; '.join(sorted(masks))} |")

if incomplete:
    sys.exit("Incomplete repetitions or missing XState probe")
if any(counts["series", arch] and not counts["vanilla", arch] for arch in ("i386", "x86_64")):
    sys.exit("YMM failure seen with the series only on this runner")
