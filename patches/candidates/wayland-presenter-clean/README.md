# Wayland presenter performance trial

Use the assembly in .github/workflows/test-max-frame.yml on this commit.
The manifest pins the full trial tail after the release base. The local
series lists only the three replacements supplied here. Keep this trial
outside the release series. The primary-work and metric-client patches
from frame-metrics implement the work area and client geometry.

Compare against presenter 67c1800 with the same ANGLE GL, remote frame
finish, work area, Delete behavior and presenter adaptation of krokosik
PR 14. Omit open-flash, vk-bounds, reply-phase, completion-wait,
port-source, pipe-peer and slot-wait. Omit the frame, IME and presenter
probe statements too. The launcher disables Wine logging and runs no
watcher. Check dimension preview near endpoints and while moving through
empty space. Check Start, Delete, resize, drawing switches and exit.
Real desktop validation, cross-driver tests and independent review remain open.
