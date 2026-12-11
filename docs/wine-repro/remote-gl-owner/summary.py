"""Reduce remote GL traces without printing application strings or raw log lines."""
import re
import sys
from collections import Counter, defaultdict
from pathlib import Path

trace = re.compile(r'([0-9a-f]+):([0-9a-f]+):trace:remote_gl:\w+ (\w+) (.*)')
exe = re.compile(r'([0-9a-f]+):[0-9a-f]+:trace:loaddll:\w+ .*?\\(msedgewebview2|acad)\.exe"', re.I)
pair = re.compile(r'(\w+)=(\S+)')
path = Path(sys.argv[1])


def events():
    with path.open(errors='replace') as lines:
        for line in lines:
            m = trace.search(line)
            if m:
                pid, tid, event, fields = m.groups()
                d = dict(pair.findall(fields))
                for k in ('hwnd', 'root', 'after', 'wl', 'below'):
                    if k in d:
                        d[k] = format(int(d[k], 16), 'x') if d[k] != '(nil)' else '0'
                yield (pid, tid), event, d


names, targets = {}, defaultdict(set)
drivers = Counter()
with path.open(errors='replace') as lines:
    for line in lines:
        if m := exe.search(line):
            names[m[1]] = m[2].lower()
        if m := re.search(r'([0-9a-f]+):[0-9a-f]+:trace:loaddll:\w+ .*?\\(winewayland|winex11)\.drv"', line, re.I):
            drivers[m[1], m[2].lower()] += 1

for (pid, _), e, d in events():
    if e == 'create_receive' and names.get(pid, 'acad') == 'acad':
        targets[pid, d['root']].add(d['hwnd'])

counts, visibility = Counter(), Counter()
pending, scans, epoch = {}, {}, Counter()
frames = defaultdict(list)
post_inflight, presenting = {}, {}
retired = set()
active = Counter()
chain_target = {}
slot_errors = Counter()
latest = {}
# Match the receive to the oldest slot submission. PostMessage may return after
# PRESENT or even RELEASE. Keep producer and receiver boundaries independently.
for thread, e, d in events():
    pid, tid = thread
    root, hwnd = d.get('root'), d.get('hwnd')
    g, slot = d.get('g'), d.get('slot')
    if e == 'create_return' and g != '0':
        epoch[g] += 1
    chain = (g, epoch[g])
    key = (*chain, slot)
    target = (pid, root, hwnd)
    if e == 'create_receive':
        active[target] += 1
    elif e == 'create_return':
        if g == '0':
            active[target] -= 1
        else:
            chain_target[chain] = target
    elif e == 'destroy' and chain in chain_target:
        active[chain_target[chain]] -= 1
    detail = ' '.join(f'{k}={d[k]}' for k in ('status', 'ok', 'result', 'reason') if k in d)
    if e not in ('row', 'position', 'position_commit', 'visibility', 'attach', 'detach', 'scan', 'stack_commit'):
        counts[pid, e, detail] += 1
    if g and slot is not None:
        status = d.get('status', '0')
        failed = (status != ('8cd5' if e == 'read_fbo' else '0')
                  or d.get('ok') == '0' or e == 'present_missing')
        if failed:
            slot_errors[key, e, detail] += 1
    if e in ('create_send', 'create_receive'):
        pending[thread, e, root, hwnd] = e
    elif e in ('create_return', 'create_done'):
        start = 'create_send' if e == 'create_done' else 'create_receive'
        pending.pop((thread, start, root, hwnd), None)
        if g == '0':
            counts[pid, e, 'global_zero'] += 1
    elif e in ('acquire', 'acquire_lock', 'acquire_locked', 'fence_wait', 'fence_done'):
        pending[thread, 'acquire', *chain] = e
    elif e in ('acquire_error', 'acquired'):
        pending.pop((thread, 'acquire', *chain), None)
    if e == 'destroy':
        retired.add(chain)
    if e == 'acquired':
        frames[key].append({'last': e, 'posted': None, 'received': False})
    elif e == 'queue':
        frame = next((f for f in frames[key] if f['last'] == 'acquired'), None)
        if frame is not None:
            frame['last'] = e
            post_inflight[thread, key] = frame
    elif e == 'queued':
        frame = post_inflight.pop((thread, key), None)
        if frame is not None:
            frame['posted'] = d['ok']
            if frame['last'] == 'queue':
                frame['last'] = 'queued' if d['ok'] == '1' else 'post_failed'
    elif e == 'present':
        frame = next((f for f in frames[key] if f['last'] in ('queue', 'queued') and not f['received']), None)
        if frame is None:
            frame = {'posted': 'unknown'}
            frames[key].append(frame)
        frame.update(received=True, last=e)
        presenting[thread, key] = frame
    elif e in ('read_fbo', 'swap', 'swapped', 'release_lock', 'release_locked', 'signal',
               'signalled', 'released', 'present_missing'):
        frame = presenting.get((thread, key))
        if frame is not None:
            frame['last'] = e
            if e in ('released', 'present_missing'):
                presenting.pop((thread, key))
                if e == 'released' and d['status'] == '0':
                    frames[key].remove(frame)
                elif e == 'released':
                    frame['last'] = 'release_error'

    watch = targets.get((pid, root))
    if e == 'scan' and watch:
        live = {h for h in watch if active[pid, root, h] > 0}
        scans[thread] = (root, int(d['n']), [], {}, live)
    elif e == 'row' and thread in scans:
        r, expected, placed, seen, live = scans[thread]
        if root == r:
            scans[thread] = (r, expected - 1, placed, seen, live)
            if hwnd in live:
                seen[hwnd] = (d['data'], d['client'], d['placed'], d['rank'])
            if d['placed'] == '1':
                placed.append((hwnd, d['wl'], d['below']))
    elif e == 'stack_commit' and thread in scans:
        r, remaining, placed, seen, live = scans.pop(thread)
        if r == root and remaining == 0:
            for child in live:
                row = seen.get(child)
                result = 'absent'
                if row:
                    result = 'listed data=%s client=%s placed=%s rank=%s' % row
                    if row[2] == '1':
                        neighbors = {wl: h for h, wl, _ in placed}
                        below = next(b for h, _, b in placed if h == child)
                        result += ' above=' + neighbors.get(below, 'parent')
                visibility[pid, root, child, 'v3_commit ' + result] += 1
                latest[pid, root, child] = result
        elif live:
            counts[pid, 'partial_order_scan', ''] += 1
    elif e in ('attach', 'detach', 'visibility', 'position_commit', 'position'):
        # A hide can arrive in the HWND process. Correlate by root/HWND,
        # retaining the emitting PID and owner PID separately.
        for (owner, owner_root), children in targets.items():
            if hwnd in children and (root == owner_root or root == '0') and (pid == owner or e == 'position'):
                desc = ' '.join(f'{k}={d[k]}' for k in ('visible', 'cause', 'hide', 'show', 'reorder', 'after') if k in d)
                visibility[owner, owner_root, hwnd, f'{e} emitter={pid} {desc}'.strip()] += 1

def owner_info(g, generation):
    target = chain_target.get((g, generation))
    return ' owner=%s root=%s hwnd=%s' % target if target else ''


for ((g, generation, slot), e, detail), n in sorted(slot_errors.items()):
    print(f'g={g}/{generation} slot={slot}{owner_info(g, generation)} {e} {detail} count={n}')
for (pid, driver), n in sorted(drivers.items()):
    if pid in names:
        print(f'pid={pid} {names[pid]} driver={driver} count={n}')
for (pid, e, detail), n in sorted(counts.items()):
    print(f'pid={pid} {names.get(pid, "?")} {e} {detail} count={n}')
for (thread, op, a, b), last in sorted(pending.items()):
    print(f'unmatched pid:tid={":".join(thread)} {op} ' +
          (f'g={a}/{b}{owner_info(a, b)}' if op == 'acquire' else f'root={a} hwnd={b}') + f' last={last}')
for (thread, (g, generation, slot)), _ in post_inflight.items():
    print(f'unmatched pid:tid={":".join(thread)} g={g}/{generation} slot={slot} last=queue_return_missing{owner_info(g, generation)}')
for (g, generation, slot), group in sorted(frames.items()):
    if group:
        print(f'unmatched g={g}/{generation} slot={slot} count={len(group)} last={group[-1]["last"]}'
              f' destroyed={int((g, generation) in retired)}{owner_info(g, generation)}')
for (pid, root, hwnd, result), n in sorted(visibility.items()):
    print(f'owner={pid} root={root} hwnd={hwnd} {result} count={n}')
for (pid, root), children in sorted(targets.items()):
    for child in sorted(children):
        print(f'owner={pid} root={root} hwnd={child} last_order={latest.get((pid, root, child), "unobserved")}')
print('unmatched_slot_count=' + str(sum(bool(group) for group in frames.values())))
if not counts:
    sys.exit('No remote GL lifecycle events in the AutoCAD log.')
