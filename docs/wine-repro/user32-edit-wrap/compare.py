"""Compare the same synthetic v6 workload on two disposable Wine prefixes."""
# AI-assisted (Codex), original code. LGPL-2.1-or-later.
from pathlib import Path
import re
import subprocess

def parse(output):
    rows = {}
    arch = None
    for line in output.splitlines():
        if line in ('x86_64 exit=0', 'i686 exit=0'):
            arch = line.split()[0]
        m = re.match(r'^phase=(\w+) (format=\d+ lines=\d+ first=\d+ units=\d+) set_us_p50/p95/max=(\d+)/', line)
        if m:
            key = arch, m[1]
            if key in rows:
                raise ValueError('duplicate phase')
            rows[key] = (m[2], int(m[3]))
    if set(rows) != {(a,p) for a in ('x86_64','i686') for p in ('ascii','soh','us','del','mixed','again')}:
        raise ValueError('incomplete edit-control run')
    return rows

def run(name):
    script = Path(__file__).resolve().parents[1] / 'winewayland-owned-popup-placement/baseline.sh'
    result = subprocess.run(['bash', script, name, 'edit-control'], stdout=subprocess.PIPE, text=True)
    print(result.stdout, flush=True)
    result.check_returncode()
    return parse(result.stdout)

if __name__ == '__main__':
    before = run('clean')
    after = run('fallback')
    changes = 0
    for key, (metrics, us) in before.items():
        new, now = after[key]
        changes += metrics != new
        print(*key, f'layout_match={int(metrics == new)} median_us={us}/{now}')
    if changes:
        raise SystemExit('Layout changed. Check results before running AutoCAD.')
