"""Compare the seven probe rows to either native control set."""
# AI-assisted (Codex), original code. LGPL-2.1-or-later.
import sys

def matches(lines):
    rows = [s.strip() for s in lines if s.startswith(('case=translation ', 'phase='))]
    if len(rows) != 8 or not rows[0].endswith(' foreground=1 modifiers=0'):
        return False
    empty = 'map=0000 len=0 unicode=0000'
    silent = empty + ' posted=0 char=0000'
    return rows[1:7] == [
        'phase=delete ' + silent,
        'phase=shift-delete ' + empty,
        'phase=pad-delete ' + silent,
        'phase=insert ' + silent,
        'phase=back map=0008 len=1 unicode=0008 posted=1 char=0008',
        'phase=ctrl-back map=0008 len=1 unicode=007f',
    ] and rows[7] in {
        f'phase=decimal map={c} len=1 unicode={c} posted=1 char={c}'
        for c in ('002c','002e')
    }

if __name__ == '__main__':
    with open(sys.argv[1], errors='replace') as lines:
        ok = matches(lines)
    print(f'delete_controls_match={int(ok)}')
    sys.exit(0 if ok else 1)
