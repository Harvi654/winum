"""Attribute WM_SETTEXT spans to anonymous controls on the mouse dispatch thread."""
# AI-assisted (Codex), original code. LGPL-2.1-or-later.
from collections import Counter, defaultdict
from pathlib import Path
import re
import sys

from dim import Dispatch, stats
from panel import prefix, handle
from roles import position

marker = re.compile(r' key=42 scan=\w+ state=(?:0x)?1\b')
msg = re.compile(r'\s*\(' + handle + r'\) .*\[([a-f0-9]{4})\] ')
creation = re.compile(r'(?:L?"([^"]*)"|#\d+) ex=[a-f0-9]+ style=([a-f0-9]+) -?\d+,-?\d+ (-?\d+x-?\d+) parent=(\S+) menu=')


def kind(name):
    name = (name or '').lower()
    for family in ('richedit', 'edit', 'static', 'afx', 'hwndwrapper'):
        if name.startswith(family):
            return family
    return 'other'


class Reads:
    """Summarize line readbacks after a completed set, keeping no text."""
    def __init__(self):
        self.lengths = []
        self.indices = set()

    def add(self, fn, data):
        if fn == 'spy_enter_message':
            if p := re.search(r' wp=([0-9a-f]+) ', data):
                self.indices.add(int(p[1], 16))
        elif p := re.search(r' returned ([0-9a-f]+)\s*$', data):
            n = int(p[1], 16)
            if n <= 0x7fffffff:
                self.lengths.append(n)


def read_report(rows, times, c):
    print(f'    setrect={c["00b3"]+c["00b4"]} setfont={c["0030"]} '
          f'setmargins={c["00d3"]} wordbreak={c["00d0"]} getlinecount={c["00ba"]}')
    for slow in (False, True):
        group = [r for r,t in zip(rows,times) if (t >= 16) == slow]
        if not group:
            continue
        totals = [sum(r.lengths) for r in group if r.lengths]
        print(f'    set_ms={"ge16" if slow else "lt16"} n={len(group)} '
              f'with_returns={len(totals)} reads_p50/p95/max={stats([len(r.lengths) for r in group])} '
              f'distinct_indices={stats([len(r.indices) for r in group])} '
              f'read_units={stats(totals)} first_read={stats([r.lengths[0] for r in group if r.lengths])}')

        if slow:
            seven = [r for r in group if len(r.lengths) == 7 and len(r.indices) == 7]
            shapes = Counter(tuple(r.lengths) for r in seven)
            print(f'    seven_reads_and_indices={len(seven)}/{len(group)} '
                  f'units557={totals.count(557)} units622={totals.count(622)}')
            for lengths, count in shapes.most_common(3):
                print(f'    line_units={",".join(map(str,lengths))} occurrences={count}')


class Text:
    def __init__(self):
        self.mouse = Dispatch()
        self.reads = defaultdict(list)
        self.pending = defaultdict(list)
        self.durations = defaultdict(list)
        self.counts = defaultdict(Counter)
        self.line_next = set()
        self.sizes = defaultdict(Counter)

    def add(self, line, tid, fn, data, p):
        self.mouse.record(line, tid, fn, data)
        if not p or p[2] not in ('000c', '00c4', '00b3', '00b4', '0030', '00d3', '00d0', '00ba'):
            return
        h, code = p.groups()
        key = tid, h
        now = round(float(line.split(':', 1)[0])*1000)
        counts = self.counts[key]
        if code not in ('000c', '00c4'):
            if fn == 'spy_enter_message':
                counts[code] += 1
            return
        if code == '00c4':
            if not self.pending.get(key) and self.reads.get(key):
                self.reads[key][-1].add(fn, data)
            if fn == 'spy_enter_message':
                counts['line'] += 1
                if key in self.line_next:
                    counts['follow'] += 1
                    self.line_next.remove(key)
            return
        if fn == 'spy_enter_message':
            self.line_next.discard(key)
            self.pending[key].append(now)
            counts['self'] += ' sent from self ' in data
        elif self.pending[key]:
            elapsed = now-self.pending[key].pop()
            if elapsed >= 0:
                self.durations[key].append(elapsed)
                self.reads[key].append(Reads())
                self.line_next.add(key)
        else:
            counts['orphan'] += 1

    def report(self, number, meta, ids, sizes_before):
        if not self.mouse.calls:
            print(f'pair={number} no_mouse_dispatch=1')
            return False
        tid, _ = max(self.mouse.calls, key=lambda k: len(self.mouse.calls[k]))
        keys = [k for k in self.durations if k[0] == tid]
        keys.sort(key=lambda k: sum(self.durations[k]), reverse=True)
        other = sum(len(v) for k,v in self.durations.items() if k[0] != tid)
        unmatched = sum(len(v) for v in self.pending.values()) + sum(c['orphan'] for c in self.counts.values())
        print(f'pair={number} targets={len(keys)} other_thread_calls={other} unmatched={unmatched}')
        for key in keys[:6]:
            h = key[1]
            times, c = self.durations[key], self.counts[key]
            family, style, parent, initial = meta.get(h, ('?', 0, None, '-'))
            multi = int(bool(style & 4)) if family in ('edit', 'richedit') else '-'
            parent_kind = meta.get(parent, ('?',))[0]
            sizes = self.sizes[h].most_common(1)
            size = sizes[0][0] if sizes else '-'
            print(f'  T{ids.setdefault(h,len(ids)+1)} kind={family} parent={parent_kind} multiline={multi} '
                  f'created={initial} last_client={sizes_before.get(h, "-")} '
                  f'auto_hscroll={int(bool(style & 128)) if family == "edit" else "-"} '
                  f'size={size} calls={len(times)} self={c["self"]} sum_ms={sum(times)} '
                  f'p50/p95/max_ms={stats(times)} ge16={sum(t>=16 for t in times)} '
                  f'getline={c["line"]} followed_by_getline={c["follow"]}')
            if c["line"]:
                read_report(self.reads[key], times, c)
        return True


def summarize(lines):
    marks, pair, valid = 0, None, True
    creating, ids, meta = {}, defaultdict(dict), defaultdict(dict)
    clients, sizing = defaultdict(dict), {}
    for line in lines:
        if not (m := prefix.match(line)):
            continue
        pid, tid, channel, fn, data = m.groups()
        if channel == 'key' and fn == 'keyboard_handle_key' and marker.search(data):
            marks += 1
            if pair is None:
                pair, owner = Text(), pid
            elif owner != pid:
                return False
            else:
                valid = pair.report(marks//2, meta[pid], ids[pid], clients[pid]) and valid
                pair = None
        elif fn == 'SPY_DumpStructure' and (pid,tid) in creating:
            h = creating.pop((pid,tid))
            if p := creation.search(data):
                meta[pid][h] = kind(p[1]), int(p[2],16), p[4], p[3]
        elif fn == 'SPY_DumpStructure' and (pid,tid) in sizing:
            h = sizing.pop((pid,tid))
            if p := re.search(r'cx=(\d+) cy=(\d+)', data):
                clients[pid][h] = f'{p[1]}x{p[2]}'
        elif fn in ('spy_enter_message','spy_exit_message') and 'DefWindowProc:' not in data:
            p = msg.match(data)
            if fn == 'spy_enter_message':
                creating.pop((pid,tid), None)
                sizing.pop((pid,tid), None)
                if p and p[2] == '0005':
                    sizing[pid,tid] = p[1]
                if p and p[2] == '0081':
                    clients[pid].pop(p[1], None)
                    meta[pid].pop(p[1], None)
                if p and p[2] in ('0081','0001'):
                    creating[pid,tid] = p[1]
            if pair and pid == owner:
                pair.add(line, tid, fn, data, p)
        elif pair and pid == owner and fn == 'WAYLAND_WindowPosChanged' and (p := position.match(data)):
            x,y,r,b = map(int,p.groups()[1:])
            pair.sizes[p[1]][f'{r-x}x{b-y}'] += 1
    return valid and marks == 4


if __name__ == '__main__':
    log, = Path(sys.argv[1]).glob('autocad-*.log')
    with log.open(errors='replace') as lines:
        if not summarize(lines):
            sys.exit('Expected four markers with dispatched mouse moves.')
