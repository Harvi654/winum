"""Read Step 0 logs locally. Emit only GL operations, numerical results and counts."""
import re
import sys
from collections import Counter
from pathlib import Path

prefix = re.compile(r'([0-9a-f]+):([0-9a-f]+):(?:err|trace):wgl:(\w+) (.*)', re.I)
transfer = re.compile(r'remote_gl (owner_export|producer_import|owner_import) result=([01]) slot=(\d+) size=(\d+x\d+)')
fbo = re.compile(r'glCheckFramebufferStatus returned (0x[\da-f]+)', re.I)
color = re.compile(r'\*\*\* (?:hwnd|child) [\da-fx]+ .*?-> (0x[\da-f]+|0)\b', re.I)
assertion = re.compile(r'opengl\.c:(\d+): Test failed:')
screen = re.compile(r'^screen phase=([12]) expected=(green|blue) (unavailable|rgb=\d+,\d+,\d+ size=\d+x\d+)$')
files = [Path(p) for p in sys.argv[1:] if Path(p).is_file()]
if not files:
    sys.exit('No Step 0 logs matched.')
for path in files:
    counts, last, recent_transfer = Counter(), {}, {}
    formats, attachments, contexts = {}, {}, set()
    with path.open(errors='replace') as lines:
        for line in lines:
            m = prefix.search(line)
            if m:
                pid, tid, func, msg = m.groups()
                drawable = re.search(r'/(?:0x)?([0-9a-f]+) \(format (\d+)\)', msg, re.I)
                if drawable:
                    formats[pid, int(drawable[1], 16)] = drawable[2]
                if func == 'init_framebuffer_attachment':
                    m = re.search(r'drawable (?:0x)?([0-9a-f]+)/(\d+) resized (?:color|depth) .* to \((-?\d+),\s*(-?\d+)\)', msg, re.I)
                    if m:
                        attachments[pid, tid] = (int(m[1], 16), m[3] + 'x' + m[4])
                if root := re.search(r'Initialized framebuffer .* with root context (?:0x)?([a-f0-9]+)', msg, re.I):
                    contexts.add((pid, int(root[1], 16)))
                t = transfer.search(msg)
                if t:
                    role, result, slot, size = t.groups()
                    counts[f'pid={pid} {role} result={result} size={size}'] += 1
                    recent_transfer[pid, tid] = (role, size)
                bad = fbo.search(msg)
                if bad:
                    # Only blit_framebuffer_surface checks the just-imported producer texture.
                    transfer_info = recent_transfer.get((pid, tid))
                    size = transfer_info[1] if (func == 'blit_framebuffer_surface' and transfer_info
                                                and transfer_info[0] == 'producer_import') else 'unknown'
                    extra = ''
                    if func in ('create_framebuffer', 'resize_framebuffer'):
                        obj, attach_size = attachments.pop((pid, tid), (None, 'unknown'))
                        extra = f' attach_size={attach_size} pixel_format={formats.get((pid, obj), "unknown")}'
                    counts[f'pid={pid} fbo={func} status={bad[1]} import_size={size}{extra}'] += 1
            if 'Timed out waiting for the child process' in line:
                counts['winetest_child_wait_timeout'] += 1
            if wait := re.search(r'MsgWaitForMultipleObjects returned (0x[0-9a-f]+|0)\b', line, re.I):
                counts['winetest_message_wait_return=' + wait[1]] += 1
            assertion_hit = assertion.search(line)
            if assertion_hit and 5577 <= int(assertion_hit[1]) < 6226:
                counts[f'foreign_assertion_line={assertion_hit[1]}'] += 1
            pixel = color.search(line)
            if pixel:
                counts['upstream_readback=' + pixel[1]] += 1
            loc = re.search(r'opengl\.c:(\d+):', line)
            if loc and 5577 <= int(loc[1]) < 6226:
                # The last instrumented line is a boundary, not a thread stack.
                last['foreign_test_line'] = loc[1]
            sample = screen.fullmatch(line.strip())
            if sample:
                counts['screen ' + ' '.join(sample.groups())] += 1
            complete = re.fullmatch(r'measurement=(complete|incomplete) samples=(\d+)', line.strip())
            if complete:
                counts['measurement=%s samples=%s' % complete.groups()] += 1
    for pid, _ in contexts:
        counts[f'pid={pid} distinct_initialized_root_context'] += 1
    print(path.parent.name, path.name)
    for k, n in sorted(counts.items()):
        print(f'{k} count={n}')
    for k, v in last.items():
        print(f'last_{k}={v}')
