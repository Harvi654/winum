#!/usr/bin/env python3
"""The patches of an assembled series, one line for each, to freeze it for a review. AI-assisted (Claude), original code; LGPL-2.1-or-later.

  consolidated.sh OUT; series-list.py OUT/patches > patches/candidates/consolidated/LIST.tsv

"after" are the numbers of the earlier patches whose lines are next to or in the lines that this one changes: it can't be applied without them
as it is. Found by applying the series to numbered lines, so it says nothing about a dependency in meaning."""
import hashlib, os, re, sys

here = os.path.dirname(os.path.abspath(__file__))
patches = sys.argv[1]
origin = {}
for line in open(os.path.join(here, '../../patches/candidates/consolidated/series')):
    word = line.split()
    if word and word[0] == 'pr14': origin[word[1] + '.patch'] = 'pull request 14'
    if word and word[0] == 'candidate': origin[os.path.basename(word[1])] = 'candidates/' + word[1].split('/')[0]

areas = (('server/', 'server'), ('dlls/winewayland.drv/', 'winewayland'), ('dlls/win32u/', 'win32u'), ('dlls/winex11.drv/', 'winex11'),
         ('dlls/opengl32/', 'opengl'), ('dlls/winevulkan/', 'vulkan'), ('dlls/user32/', 'user32'), ('dlls/msi', 'msi'), ('dlls/', None))

def area(files):
    count = {}
    for name in files:
        if '/tests/' in name or name.startswith('include/'): continue
        for start, what in areas:
            if name.startswith(start): count[what or name.split('/')[1]] = count.get(what or name.split('/')[1], 0) + 1; break
        else: count[name.split('/')[0]] = count.get(name.split('/')[0], 0) + 1
    return max(count, key=count.get) if count else 'other'

owners = {}     # file: list of (line of the original or None, number of the patch), only what earlier patches have made or left a gap at
def track(name, hunks, number):
    """owners[name] is a sorted list of [position, length, patch] in the numbering of the file as it is now"""
    spans, found = owners.setdefault(name, []), set()
    shift = 0
    for old, old_len, new, changes in hunks:
        at = new
        for s in spans:
            if s[0] <= at + old_len - 1 and s[0] + max(s[1], 1) - 1 >= at: found.add(s[2])
        position = at
        for kind, length in changes:
            if kind == ' ': position += length
            elif kind == '-':
                kept = []
                for s in spans:
                    end = s[0] + s[1]
                    if end <= position: kept.append(s)
                    elif s[0] >= position + length: kept.append([s[0] - length, s[1], s[2]])
                    else:
                        left = max(0, position - s[0]); right = max(0, end - position - length)
                        if left: kept.append([s[0], left, s[2]])
                        if right: kept.append([position, right, s[2]])
                kept.append([position, 0, number]); spans[:] = kept
            else:
                moved = []
                for s in spans:
                    if s[0] >= position and not (s[0] == position and s[1] == 0): moved.append([s[0] + length, s[1], s[2]])
                    elif s[0] < position < s[0] + s[1]:
                        moved.append([s[0], position - s[0], s[2]]); moved.append([position + length, s[0] + s[1] - position, s[2]])
                    else: moved.append(s)
                moved.append([position, length, number]); spans[:] = moved
                position += length
    return found

def parse(text):
    files, name, hunks = {}, None, None
    lines, i = text.split('\n'), 0
    while i < len(lines):
        line = lines[i]
        if line.startswith('--- ') and i + 1 < len(lines) and lines[i + 1].startswith('+++ '):
            old, new = line[4:].split('\t')[0].strip(), lines[i + 1][4:].split('\t')[0].strip()
            name = re.sub(r'^[ab]/', '', old if new == '/dev/null' else new); hunks = files.setdefault(name, []); i += 2; continue
        m = re.match(r'@@ -(\d+)(?:,(\d+))? \+(\d+)(?:,(\d+))? @@', line)
        if m and name:
            old_len, new_len = int(m[2] or 1), int(m[4] or 1); a, b = old_len, new_len; changes = []; i += 1
            while a > 0 or b > 0:
                kind = lines[i][:1] or ' '; i += 1
                if kind == '\\': continue
                if kind in ' -': a -= 1
                if kind in ' +': b -= 1
                if changes and changes[-1][0] == kind: changes[-1][1] += 1
                else: changes.append([kind, 1])
            hunks.append((int(m[1]), old_len, int(m[3]) or 1, changes)); continue
        i += 1
    return files

print('\t'.join(('nr', 'patch', 'origin', 'author line', 'area', 'after', 'files', 'sha256')))
names = [l.split('#')[0].strip() for l in open(os.path.join(patches, 'series'))]
for number, name in enumerate([n for n in names if n], 1):
    data = open(os.path.join(patches, name), 'rb').read(); text = data.decode('utf-8', 'replace')
    author = re.search(r'(?m)^From: (.*?)\s*<', text); files = parse(text); after = set()
    for f in files: after |= track(f, files[f], number)
    credit = sorted(set(re.findall(r'(?i)\b(krokosik|lukas10999|neutron)\b', text[:text.find('\n--- ')].lower())))
    print('\t'.join((str(number), name, origin.get(name, 'released'), (author[1] if author else 'NONE') + (' (names ' + ', '.join(credit) + ')' if credit else ''),
                     area(files), ' '.join(map(str, sorted(after - {number}))) or '-', str(len(files)), hashlib.sha256(data).hexdigest())))
