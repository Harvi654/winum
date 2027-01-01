#!/usr/bin/env python3
# AI-assisted (Claude), original code; LGPL-2.1-or-later.
"""How a program ended, from a log of l4.sh with L4_TRACE=exit: exit-report.py LOG PROGRAM

Linux gets only the last 8 bits of an exit code from Wine, so 96 can be any number that ends with 60 in hex. The calls have all 32.
"""
import re
import sys

LINE = re.compile(r'\s*(\d+\.\d+):([0-9a-f]+):([0-9a-f]+):(.*)')
CALL = re.compile(r'Call (\S+?)\.(ExitProcess|TerminateProcess|RtlExitUserProcess|NtTerminateProcess)\(([^)]*)\) ret=([0-9a-f]+)', re.I)
LOADED = re.compile(r'trace:loaddll:\S+ Loaded (.*) at ([0-9A-Fa-f]+): ')


def main():
    if len(sys.argv) != 3:
        sys.exit(__doc__)
    program = sys.argv[2].lower()
    names, modules, last, calls = {}, {}, {}, []
    with open(sys.argv[1], errors='replace') as log:
        for line in log:
            if not (match := LINE.match(line)):
                continue
            time, pid, rest = float(match[1]), match[2], match[4]
            last[pid] = time
            if loaded := LOADED.search(rest):
                name = re.split(r'[\\/]+', loaded[1].strip('L"'))[-1].lower()
                modules.setdefault(pid, []).append((int(loaded[2], 16), name))
                if name.endswith('.exe'):
                    names.setdefault(pid, name)
            elif call := CALL.match(rest):
                arguments = call[3].split(',')
                address = int(call[4], 16)
                below = [m for m in modules.get(pid, []) if m[0] <= address]
                calls.append((time, pid, call[2], arguments[0] if len(arguments) > 1 else '', int(arguments[-1], 16),
                              max(below)[1] if below else '?'))
    pids = [pid for pid, name in names.items() if name == program]
    print(f'processes of {program}: {len(pids)}')
    for number, pid in enumerate(pids, 1):
        own = [call for call in calls if call[1] == pid]
        if not own:
            print(f'  {number}: no call that ends a process. Another program or the end of the last thread ended it, or the log is cut')
        for time, _, function, handle, code, module in own:
            target = '' if not handle else ', itself' if set(handle) == {'f'} else ', itself, first step' if not int(handle, 16) else ', another process'
            print(f'  {number}: {function} code=0x{code:08x} ({code & 0xff} for Linux){target}, near {module}, {last[pid] - time:.1f} s before its last line')


if __name__ == '__main__':
    main()
