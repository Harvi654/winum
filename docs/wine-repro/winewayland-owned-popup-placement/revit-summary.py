"""Summarize local Revit trial logs without emitting paths or free text.
AI-assisted (Codex), LGPL-2.1-or-later.
"""
import re
import sys
from collections import Counter
from pathlib import Path

root = Path(sys.argv[1])
if (root / "launcher.txt").is_file():
    run = root
else:
    logs = list(root.glob("revit.??????/launcher.txt"))
    if not logs:
        sys.exit("No Revit launcher logs found")
    run = max(logs, key=lambda p: p.stat().st_mtime).parent
print("run=" + run.name)
launcher = (run / "launcher.txt").read_text(errors="replace")
codes = re.findall(r"Revit exited \(code (\d+)\)", launcher, re.I)
print("revit_exit=" + (codes[-1] if codes else "unknown"))
events = re.compile(r"\b(?:warp|class linkage|CreateClassLinkage|D3D11CreateDevice|"
                    r"D3D12CreateDevice|Unhandled exception|unhandled page fault|"
                    r"VK_ERROR_[A-Z_]+|DXGI_ERROR_[A-Z_]+|c0000135|c0000005|"
                    r"0x[8c][a-f0-9]{7}|err:[a-z0-9_]+|fatal error|"
                    r"failed to create|not supported|exception code)\b", re.I)
modules = re.compile(r'\\([a-z0-9_.-]+\.(?:dll|drv|exe))" .*?\b(native|builtin)\b', re.I)
for p in sorted(run.glob("*.log")):
    name = p.name.lower()
    if name.startswith("revit-"):
        kind = "wine"
    elif name.startswith("revit_") and name.endswith(("_dxgi.log","_d3d11.log","_d3d9.log")):
        kind = "dxvk"
    elif name == "vkd3d.log":
        kind = "vkd3d_session"
    else:
        continue
    hits = Counter()
    seen = {}
    diagnostics = Counter()
    with p.open(errors="replace") as f:
        for line in f:
            diag = re.search(r"err:winediag:([a-zA-Z0-9_]+)", line)
            if diag:
                diagnostics[diag[1]] += 1
            if "no driver could be loaded" in line.lower():
                diagnostics["no_driver"] += 1
            if "explorer process failed" in line.lower():
                diagnostics["explorer_failed"] += 1
            if "loaddll" in line:
                m = modules.search(line.lower())
                if m and m[1] in ("revit.exe","winewayland.drv","winex11.drv","dxgi.dll",
                                  "d3d11.dll","d3d12.dll","d3d12core.dll","d3dcompiler_47.dll",
                                  "coreclr.dll","revitdb.dll","revitcore.dll","concrt140.dll"):
                    seen[m[1]] = m[2]
            else:
                hits.update(v.lower() for v in events.findall(line))
    print(kind, "bytes=" + str(p.stat().st_size), *[f"{k}={v}" for k,v in seen.items()])
    if diagnostics:
        print("winediag", *[f"{k}={v}" for k,v in diagnostics.items()])
    print("signals", *[f"{k}={v}" for k,v in hits.most_common(16)])
