"""Reconstruct the pinned source comparisons. Run at the Winum root."""
import hashlib
from pathlib import Path
import re
import subprocess
import sys
import tempfile

WINE = '6a4bd25bb98dd0a840bef4a5ee8e8f4e07f3a987'
RELEASE = 'b70da6799a6f115b0f900c2ad6c8a446880e4e9a'
PR = 'eac71115ef7f4fd8d334d70876a4a6a5e5d4d629'
ACAD = '9b6b87c29c1a283162895fe6fc2f6cd854b1b633'
# PR #14 description order, with archived v1 last for individual checks.
PR_NAMES = """
winewayland-gl-other-process winewayland-hide-obscured-client
winewayland-current-client-surface winewayland-unmanaged-owned-popup-v2
winewayland-foreign-cursor winewayland-scale-event-deadlock
winewayland-keep-compositor-fullscreen winewayland-captioned-not-fullscreen
win32u-ulw-keep-layered-surface winewayland-maximized-work-area
win32u-remote-swapchain-finish win32u-swapchain-presenter-thread
winewayland-initial-toplevel-scale winewayland-unmanaged-owned-popup
""".split()


def git(*args):
    return subprocess.check_output(['git', *args])


def require(ok, message):
    if not ok:
        raise ValueError(message)


def read(rev, path):
    return git('show', rev + ':' + path)


def candidate(rev, name):
    paths = git('ls-tree', '-r', '--name-only', rev, 'patches').decode().splitlines()
    path, = [p for p in paths if p.endswith('/' + name + '.patch')]
    data = read(rev, path)
    digest = hashlib.sha256(data).hexdigest()
    print('input', name, rev, path, digest, ','.join(sorted(files(data))))
    return data


def series(rev):
    names = read(rev, 'patches/series').decode().splitlines()
    return {n: read(rev, 'patches/' + n) for n in names if n.endswith('.patch')}


def files(data):
    paths = set(re.findall(rb'^(?:\+\+\+ b/|--- a/)(\S+)', data, re.M))
    require(paths, 'missing diff paths')
    return {p.decode() for p in paths}


def trials():
    manifest = read(ACAD, 'patches/candidates/wayland-presenter-clean/manifest')
    patches = []
    # Historical inputs imported by scripts/popup-trial.sh.
    refs = {1: 'e01445dba19beef300b97699b41e6d1d093ef2c9', 2: 'ac9f5f3298cd68f5f8e56b655ba0af50d40c4458', 3: 'ac9f5f3298cd68f5f8e56b655ba0af50d40c4458', 5: '264edcae8b1dc658c918a710104faaa57b9fa38e'}
    for i, line in enumerate(manifest.decode().splitlines()):
        digest, name = line.split()
        if i in (0, 4):
            data = read(RELEASE, 'patches/' + name)
        else:
            data = candidate(refs.get(i, ACAD), name[:-6])
        require(hashlib.sha256(data).hexdigest().startswith(digest), name)
        patches.append(data)
    for rev, name in [(ACAD, 'gdi32-empty-fallback'), ('5c982e67ee3c226ac01c6ed702ad92ed823f9cc6', 'comctl32-edit-forced-wrap'),
                      ('8190ece9aa67a2203880033ad024c7da2cf2466b', 'comctl32-edit-rect')]:
        patches.append(candidate(rev, name))
    require(len(patches) == 24, 'unexpected manifest length')
    return patches


def apply(root, data, dry=False):
    args = ['patch', '-d', root, '--batch', '--forward', '--fuzz=0',
            '--no-backup-if-mismatch', '-p1']
    result = subprocess.run(args + (['--dry-run'] if dry else []),
                            input=data, capture_output=True)
    if result.returncode and not (dry and result.returncode == 1):
        raise RuntimeError((result.stdout + result.stderr).decode(errors='replace'))
    return result.returncode == 0


def main(wine):
    old, release = series(PR), series(RELEASE)
    require(git('-C', wine, 'rev-parse', 'wine-11.23^{}').decode().strip() == WINE, 'Wine tag')
    require(len(old) == 86 and len(release) == 90, 'series length')
    require(list(old.items()) == list(release.items())[:86], 'different base')
    require(list(old.items()) == list(series('winum-11.23-1').items()), 'PR series')
    require(list(release.items()) == list(series(ACAD).items()), 'trial series')
    require(list(release.items()) == list(series('8190ece9aa67a2203880033ad024c7da2cf2466b').items()), 'rect series')
    a = trials()
    require(a[0] == list(release.values())[-2] and
            a[4] == list(release.values())[-1], 'release tail')
    b = [candidate(PR, name) for name in PR_NAMES]
    for rev, count in [('5c982e67ee3c226ac01c6ed702ad92ed823f9cc6', 1), ('8190ece9aa67a2203880033ad024c7da2cf2466b', 2)]:
        for i, name in enumerate(['comctl32-edit-forced-wrap', 'comctl32-edit-rect'][:count]):
            require(read(rev, f'patches/candidates/{name}/{name}.patch') == a[22+i], name)
        require(not git('diff', '--name-only', ACAD, rev, '--', 'patches',
                        ':!patches/candidates/comctl32-edit-*/**', ':!**/README.md'), rev)
    shared = [name for name, data in zip(PR_NAMES, b) if data in a]
    require(shared == [PR_NAMES[0], PR_NAMES[10]], 'unexpected duplicate set')
    print('shared', shared)
    paths = set.union(*(files(data) for data in a + b))
    while True:
        before = len(paths)
        for data in release.values():
            if paths & files(data):
                paths.update(files(data))
        if before == len(paths):
            break
    upstream = set(git('-C', wine, 'ls-tree', '-r', '--name-only', WINE).decode().splitlines())
    print('paths', len(paths))
    with tempfile.TemporaryDirectory() as tmp:
        root = Path(tmp)
        for path in sorted(paths):
            require(not Path(path).is_absolute() and '..' not in Path(path).parts, path)
            dest = root / path
            dest.parent.mkdir(parents=True, exist_ok=True)
            if path in upstream:
                dest.write_bytes(git('-C', wine, 'show', WINE + ':' + path))
        for data in old.values():
            if paths & files(data):
                apply(root, data)
        snapshot = {p: (root / p).read_bytes() for p in paths if (root / p).exists()}
        for data in b[:-1]:
            apply(root, data)
        print('PR order applied')
        for path, data in snapshot.items():
            (root / path).write_bytes(data)
        require(all(p in snapshot or not (root / p).exists() for p in paths), 'new PR files')
        for data in list(release.values())[86:-2]:
            if paths & files(data):
                apply(root, data)
        pre_v3 = {p: (root / p).read_bytes() for p in paths if (root / p).exists()}
        for data in (a[0], a[4]):
            apply(root, data)
        check(root, 'release', b)
        # K1 source controls. Both variants start with the release.
        baseline = {p: (root / p).read_bytes() for p in paths if (root / p).exists()}
        for number in (1, 11, 12):
            apply(root, b[number - 1])
        print('release + B01 B11 B12 applied')
        for path, data in baseline.items():
            (root / path).write_bytes(data)
        for data in (a[1], b[0]):
            apply(root, data)
        print('release + A01 B01 applied')
        # Rebuild from the pre-v3 snapshot with the four additions in trial order.
        for path, data in pre_v3.items():
            (root / path).write_bytes(data)
        require(all(p in pre_v3 or not (root / p).exists() for p in paths), 'new release files')
        for index, data in enumerate(a):
            apply(root, data)
            if index == 21:
                check(root, 'fallback', b)
        print('rect order applied')
        for number in (13, 9, 7, 8):
            apply(root, b[number - 1])
        print('rect + B13 B09 B07 B08 applied')
        check(root, 'extended', b)


def check(root, label, patches):
    for i, data in enumerate(patches, 1):
        print(label, f'B{i:02}', 'clean' if apply(root, data, True) else 'blocked')


if __name__ == '__main__':
    if len(sys.argv) != 2:
        sys.exit('Usage: replay.py /path/to/wine')
    main(sys.argv[1])
