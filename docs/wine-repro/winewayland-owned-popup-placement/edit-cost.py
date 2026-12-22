"""Summarize numeric EDIT measurements without printing any text from the trace."""
# AI-assisted (Codex), original code. LGPL-2.1-or-later.
from collections import defaultdict
from pathlib import Path
import re
import sys

fields = 'len tabs lf spaces high width avg lines calls units total replace layout setup analyse'.split()
pattern = re.compile(r':trace:(editcost|editv6):EDIT_WM_SetText ' + ' '.join(
    name + r'=(-?\d+)' for name in fields) + r'\s*$')


def summarize(rows):
    groups = defaultdict(list)
    notify = []
    counts = dict(user32=0, comctl32=0, editcost=0, editv6=0, unmatched=0)
    for line in rows:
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
    return bool(groups)


if __name__ == '__main__':
    log = Path(sys.argv[1])
    if log.is_dir():
        log, = log.glob('autocad-*.log')
    with log.open(errors='replace') as rows:
        if not summarize(rows):
            sys.exit('No qualifying multiline EDIT sets recorded.')
