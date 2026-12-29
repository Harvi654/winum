#!/usr/bin/env python3
"""What the threads of a program wait for when it hangs. AI-assisted (Claude), original code; LGPL-2.1-or-later.

  sudo python3 hang-report.py REPORT [PROGRAM]      PROGRAM is Inventor.exe if not given, acad.exe for AutoCAD

The program is stopped for some seconds and goes on afterwards. Needs gdb and nm.
Prints for every thread the names of functions of Unix libraries whose addresses are on its stack, for Wine and its libraries only. Some of
them are left from earlier calls. Windows modules, those of Microsoft and of the program, are neither read nor named.
"""
import bisect
import os
import re
import struct
import subprocess
import sys
import time


def command(*arguments):
    return subprocess.run(arguments, capture_output=True, text=True, errors="replace").stdout


def find(program):
    best = None
    for pid in filter(str.isdigit, os.listdir("/proc")):
        try:
            if open(f"/proc/{pid}/comm").read().strip() == program[:15]:
                best = max(best or (0, ""), (len(os.listdir(f"/proc/{pid}/task")), pid))
        except OSError:
            pass
    return best and best[1]


def threads(pid):
    result = {}
    for tid in os.listdir(f"/proc/{pid}/task"):
        try:
            stat = open(f"/proc/{pid}/task/{tid}/stat").read()
            fields = stat[stat.rindex(")") + 2:].split()
            result[int(tid)] = (stat[stat.index("(") + 1:stat.rindex(")")], fields[0], int(fields[11]) + int(fields[12]))
        except OSError:
            pass
    return result


class Libraries:
    def __init__(self, pid):
        self.maps, self.tables = [], {}
        for line in open(f"/proc/{pid}/maps"):
            f = line.split(None, 5)
            if len(f) == 6 and re.search(r"\.so(\.|$)", f[5].strip()):
                start, end = (int(x, 16) for x in f[0].split("-"))
                self.maps.append((start, end, int(f[2], 16), f[5].strip(), "x" in f[1]))

    def table(self, path):
        if path not in self.tables:
            names = {}
            for option in ("-D", "-a"):
                for line in command("nm", option, "--defined-only", path).splitlines():
                    f = line.split()
                    if len(f) == 3 and f[1] in "tTwWi":
                        names[int(f[0], 16)] = f[2].split("@")[0]
            self.tables[path] = sorted(names.items())
        return self.tables[path]

    def base(self, path):
        return min(start - offset for start, _, offset, p, _ in self.maps if p == path)

    def name(self, address):
        for start, end, _, path, code in self.maps:
            if code and start <= address < end:
                offset, table = address - self.base(path), self.table(path)
                i = bisect.bisect_right(table, (offset, "~")) - 1
                symbol = f"{table[i][1]}+{offset - table[i][0]:#x}" if i >= 0 else "?"
                return f"{os.path.basename(path)}:{symbol} @{offset:#x}"
        return None


def mutexes(pid, libraries):
    lines = []
    with open(f"/proc/{pid}/mem", "rb") as memory:
        for path in sorted({m[3] for m in libraries.maps if os.path.basename(m[3]) in ("win32u.so", "winewayland.so", "ntdll.so")}):
            symbols = [f for f in (line.split() for line in command("nm", path).splitlines()) if len(f) == 3 and f[1] in "bBdD"]
            if not symbols:
                lines.append(f"{os.path.basename(path)} has no symbols, its locks can't be read")
            for address, _, symbol in symbols:
                if not re.search("mutex|lock", symbol) or "interface" in symbol:
                    continue
                try:
                    memory.seek(libraries.base(path) + int(address, 16))
                    lock, count, owner = struct.unpack("iIi", memory.read(12))
                except (OSError, struct.error):
                    continue
                if lock in (1, 2) and os.path.exists(f"/proc/{pid}/task/{owner}"):
                    lines.append(f"{os.path.basename(path)}:{symbol} held by thread {owner}, count {count}, {'others wait' if lock == 2 else 'nobody waits'}")
    return lines


CALLS = {0: "read", 1: "write", 7: "poll", 16: "ioctl", 23: "select", 35: "nanosleep", 45: "recvfrom", 47: "recvmsg", 61: "wait4", 202: "futex",
         230: "clock_nanosleep", 232: "epoll_wait", 270: "pselect", 271: "ppoll", 281: "epoll_pwait", 441: "epoll_pwait2", 449: "futex_waitv"}


def waits(pid, tids, libraries):
    """The system call each thread is in, and for a mutex the thread that holds it. Works without symbols."""
    calls, owners = {}, {}
    with open(f"/proc/{pid}/mem", "rb") as memory:
        for tid in tids:
            try:
                f = open(f"/proc/{pid}/task/{tid}/syscall").read().split()
            except OSError:
                continue
            if not f or f[0] in ("running", "-1"):
                calls[tid] = f[0] if f else "?"
                continue
            number, arguments = int(f[0]), [int(x, 16) for x in f[1:7]]
            text = CALLS.get(number, f"system call {number}")
            if number in (0, 1, 16, 45, 47):
                try:
                    text += " " + re.sub(r"[^\w:]+", " ", os.path.basename(os.readlink(f"/proc/{pid}/fd/{arguments[0]}"))).strip()
                except OSError:
                    pass
            if number in (7, 271):
                try:
                    memory.seek(arguments[0])
                    data = memory.read(8 * min(arguments[1], 8))
                    names = [os.path.basename(os.readlink(f"/proc/{pid}/fd/{fd}")) for fd, _ in struct.iter_unpack("ii", data) if fd >= 0]
                    text += " " + " ".join(re.sub(r"[^\w:]+", " ", n).strip() for n in names)
                except (OSError, struct.error):
                    pass
            if number == 202:
                try:
                    memory.seek(arguments[0])
                    lock, count, owner, users, kind = struct.unpack("iIiIi", memory.read(20))
                except (OSError, struct.error):
                    lock = owner = 0
                where = [os.path.basename(m[3]) + f" @{arguments[0] - libraries.base(m[3]):#x}" for m in libraries.maps if m[0] <= arguments[0] < m[1]]
                text += f" {arguments[0]:#x}{' in ' + where[0] if where else ''}"
                # The third argument is the value that the lock had: 2 is a mutex with threads that wait.
                if arguments[2] & 0xffffffff == 2 and lock == 2 and owner in tids:
                    owners[tid] = owner
                    text += f", a mutex held by thread {owner}, count {count}"
            calls[tid] = text
    lines = [f"thread {tid} waits for thread {owner}, which is in: {calls.get(owner, '?')}" for tid, owner in owners.items()]
    for tid in owners:
        chain = [tid]
        while chain[-1] in owners and owners[chain[-1]] not in chain:
            chain.append(owners[chain[-1]])
        if owners.get(chain[-1]) == tid and tid == min(chain):
            lines.append("DEADLOCK: " + " -> ".join(map(str, chain + [tid])))
    return calls, lines


def main():
    if len(sys.argv) < 2:
        sys.exit(__doc__)
    program = sys.argv[2] if len(sys.argv) > 2 else "Inventor.exe"
    if not (pid := find(program)):
        sys.exit(f"INVALID, {program} isn't running")
    first = threads(pid)
    time.sleep(3)
    second = threads(pid)
    libraries = Libraries(pid)
    locks = mutexes(pid, libraries)
    calls, chains = waits(pid, second, libraries)
    out = subprocess.run(["gdb", "-nx", "-iex", "set debuginfod enabled off", "-iex", "set auto-load no", "-p", pid, "-batch",
                          "-ex", "set pagination off", "-ex", "thread apply all x/600gx $rsp"], capture_output=True, text=True, errors="replace")
    stacks, current = {}, None
    for line in out.stdout.splitlines():
        if match := re.match(r"Thread \d+ .*LWP (\d+)", line):
            current = stacks.setdefault(int(match.group(1)), [])
        elif current is not None and ":" in line:
            for word in re.findall(r"0x[0-9a-f]{16}", line.split(":", 1)[1]):
                name = libraries.name(int(word, 16))
                if name and not re.match(r"(libc|ld-linux[^:]*|libpthread)\.so", name) and len(current) < 60:
                    current.append(name)
    report = [f"{program}: {len(second)} threads, {len(stacks)} stacks read", "", "Locks:"] + ["  " + x for x in locks or ["none held"]]
    report += ["", "Threads that wait for a mutex:"] + ["  " + x for x in chains or ["none"]]
    report += ["", f"The first thread, {pid}, is in: {calls.get(int(pid), '?')}"]
    report += ["", "Processor time in 3 seconds:"]
    ticks = os.sysconf("SC_CLK_TCK")
    busy = sorted(((second[t][2] - first[t][2], t) for t in second if t in first), reverse=True)
    report += [f"  thread {t} {second[t][0]} {second[t][1]} {100 * n / ticks / 3:.0f} %" for n, t in busy[:8] if n] or ["  none"]
    if not stacks:
        report += ["", "INVALID, gdb read no stacks: " + " ".join(out.stderr.split()[-40:])]
    short = len(report)
    for tid in sorted(stacks, key=lambda t: (t != int(pid), t)):
        report += ["", f"Thread {tid} {second.get(tid, ('?', '?'))[0]} {second.get(tid, ('?', '?'))[1]}{' (first thread)' if tid == int(pid) else ''}, in: {calls.get(tid, '?')}"]
        report += ["    " + name for name in stacks[tid]]
    with open(sys.argv[1], "w") as file:
        file.write("\n".join(report) + "\n")
    print("\n".join(report[:short]))
    print("The whole report is in", sys.argv[1])


if __name__ == "__main__":
    main()
