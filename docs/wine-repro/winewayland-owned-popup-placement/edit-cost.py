"""Summarize numeric EDIT measurements without printing any text from the trace."""
# AI-assisted (Codex), original code. LGPL-2.1-or-later.
from collections import defaultdict
from pathlib import Path
import re
import sys

fields = 'len tabs lf spaces high width avg lines calls units total replace layout setup analyse'.split()
pattern = re.compile(r':trace:(editcost|editv6):EDIT_WM_SetText ' + ' '.join(
    name + r'=(-?\d+)' for name in fields) + r'\s*$')


shape_fields = 'len ctrl high run height weight items fallback selected total item check switch shape place'.split()
shape_pattern = re.compile(r':trace:shapeprobe:ScriptStringAnalyse ' + ' '.join(
    name + r'=(-?\d+)' for name in shape_fields) + r'\s*$')


def report_shapes(shapes, malformed):
    print(f'shape_samples={sum(map(len,shapes.values()))} groups={len(shapes)} unmatched={malformed}')
    if not shapes:
        return
    sums = [sum(row[i] for rows in shapes.values() for row in rows) for i in range(6)]
    print('shape_sum_us', *(f'{name}={v}' for name,v in zip(shape_fields[9:],sums)),
          f'other={sums[0]-sum(sums[1:])}')
    for key, rows in sorted(shapes.items(), key=lambda kv: sum(r[0] for r in kv[1]), reverse=True)[:10]:
        print('shape', *(f'{name}={v}' for name,v in zip(shape_fields,key)), f'n={len(rows)}')
        print('  median_us', *(f'{name}={sorted(col)[(len(rows)-1)//2]}'
                              for name,col in zip(shape_fields[9:],zip(*rows))))


def summarize(rows, require_shape=False):
    shapes = defaultdict(list)
    malformed = 0
    groups = defaultdict(list)
    notify = []
    counts = dict(user32=0, comctl32=0, editcost=0, editv6=0, unmatched=0)
    for line in rows:
        if ':trace:shapeprobe:' in line:
            if sm := shape_pattern.search(line):
                values = tuple(map(int, sm.groups()))
                shapes[values[:9]].append(values[9:])
            else:
                malformed += 1
            continue
        if ':loaddll:' in line:
            for name in ('user32', 'comctl32'):
                if name + '.dll' in line.lower():
                    counts[name] += 1
        if not (ch := re.search(r':trace:(editcost|editv6):', line)):
            continue
        counts[ch[1]] += 1
        if line.rstrip().endswith(' active=1'):
            continue
        if n := re.search(r':editv6:EDIT_WM_SetText notify_us=(\d+)\s*$', line):
            notify.append(int(n[1]))
            continue
        if m := pattern.search(line):
            values = tuple(map(int, m.groups()[1:]))
            groups[(m[1], values[:8])].append(values[8:])
        else:
            counts['unmatched'] += 1
    print('trace_counts', *(f'{k}={v}' for k,v in counts.items()))
    if notify:
        notify.sort()
        print(f'notify_n={len(notify)} ge16ms={sum(t>=16000 for t in notify)} '
              f'sum_us={sum(notify)} p95_us={notify[(95*len(notify)-1)//100]} max_us={notify[-1]}')
    print(f'edit_samples={sum(map(len,groups.values()))} groups={len(groups)}')
    for (channel, key), samples in sorted(groups.items(), key=lambda kv: sum(s[2] for s in kv[1]), reverse=True)[:10]:
        print(channel, ' '.join(f'{name}={v}' for name,v in zip(fields,key)),
              f'n={len(samples)} ge16ms={sum(row[2]>=16000 for row in samples)}')
        columns = [sorted(col) for col in zip(*samples)]
        print('  median', ' '.join(f'{name}={col[(len(col)-1)//2]}' for name,col in zip(fields[8:],columns)),
              f'total_p95_us={columns[2][(95*len(samples)-1)//100]}')
    report_shapes(shapes, malformed)
    return bool(groups) and (not require_shape or bool(shapes))


if __name__ == '__main__':
    log = Path(sys.argv[1])
    if log.is_dir():
        log, = log.glob('autocad-*.log')
    with log.open(errors='replace') as rows:
        if not summarize(rows, require_shape=True):
            sys.exit('Missing EDIT or shaping samples. Check trace_counts and shape_samples.')
