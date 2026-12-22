"""Summarize numeric EDIT measurements without printing any text from the trace."""
# AI-assisted (Codex), original code. LGPL-2.1-or-later.
from collections import defaultdict
from pathlib import Path
import re
import sys

fields = 'len tabs lf spaces high width avg lines calls units total replace layout setup analyse'.split()
pattern = re.compile(r':trace:editcost:EDIT_WM_SetText ' + ' '.join(
    name + r'=(-?\d+)' for name in fields) + r'\s*$')


def summarize(rows):
    groups = defaultdict(list)
    for line in rows:
        if m := pattern.search(line):
            values = tuple(map(int, m.groups()))
            groups[values[:8]].append(values[8:])
    print(f'edit_samples={sum(map(len,groups.values()))} groups={len(groups)}')
    for key, samples in sorted(groups.items(), key=lambda kv: sum(s[2] for s in kv[1]), reverse=True)[:10]:
        print(' '.join(f'{name}={v}' for name,v in zip(fields,key)),
              f'n={len(samples)} ge16ms={sum(row[2]>=16000 for row in samples)}')
        columns = [sorted(col) for col in zip(*samples)]
        print('  median', ' '.join(f'{name}={col[(len(col)-1)//2]}' for name,col in zip(fields[8:],columns)),
              f'total_p95_us={columns[2][(95*len(samples)-1)//100]}')
    return bool(groups)


if __name__ == '__main__':
    log, = Path(sys.argv[1]).glob('autocad-*.log')
    with log.open(errors='replace') as rows:
        if not summarize(rows):
            sys.exit('No qualifying multiline EDIT sets recorded.')
