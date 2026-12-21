"""Compare one edge-hit log against the common Win10 and Win11 observations."""
# AI-assisted (Codex), original code. LGPL-2.1-or-later.
from pathlib import Path
import sys


def reference():
    yield 'case=right offsets=1,2,4,5,8,9,16 frame=8 padded=0'
    for phase in ('standard', 'full', 'root-edge', 'pass', 'standard-again'):
        standard = phase.startswith('standard')
        if standard:
            cells = ['0/11/1'] * 5 + ['3/1/8'] * 2
        elif phase == 'pass':
            cells = ['0/11/f'] * 5 + ['0/1/f'] * 2
        elif phase == 'root-edge':
            cells = ['3/11/8'] * 5 + ['3/1/8'] * 2
        else:
            cells = ['3/1/8'] * 7
        yield f'phase={phase} inset={8 if standard else 0} target/root_hit/visits=' + ','.join(cells)
    yield 'measurement=complete samples=5'


def matches(rows):
    return [s.rstrip() for s in rows if s.startswith(('case=', 'phase=', 'measurement='))] == list(reference())


if __name__ == '__main__':
    with Path(sys.argv[1]).open(errors='replace') as log:
        ok = matches(log)
    print(f'win10_win11_match={int(ok)}')
    sys.exit(not ok)
