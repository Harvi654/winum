#!/usr/bin/env python3
"""Which Wine prefixes have Inventor, and which of them Nastran. AI-assisted (Claude), original code; LGPL-2.1-or-later.

   find-nastran.py [FOLDER...]      default: the home folder, /mnt, /media and /run/media

Only reads. For each prefix: is the program of Nastran there, is its .addin where Inventor looks for it or was it turned off,
does the file that it names exist, and when was the prefix used last. Prints paths of prefixes, no names of documents.
"""
import datetime
import os
import pathlib
import re
import sys

SKIP = {'proc', 'sys', 'dev', '.git', 'node_modules', '.cache', '.snapshots', 'lost+found'}


def prefixes(roots, installers):
    seen = set()
    for root in roots:
        for folder, folders, files in os.walk(root):
            try:
                info = os.stat(folder)
            except OSError:
                folders[:] = []
                continue
            if (info.st_dev, info.st_ino) in seen:      # the same folder by another way
                folders[:] = []
                continue
            seen.add((info.st_dev, info.st_ino))
            installers += [os.path.join(folder, f) for f in files if f.lower().startswith('create_installer_nincad')]
            if 'drive_c' in folders and 'system.reg' in files:
                yield pathlib.Path(folder)
                folders[:] = []
            else:
                folders[:] = [f for f in folders if f not in SKIP]


def inside(prefix, windows):
    """the file that a path on C: means, in any case of letters"""
    path = prefix / 'drive_c'
    for part in re.split(r'[\\/]+', windows[2:].strip('\\/')):
        if part == '..':
            path = path.parent
            continue
        try:
            path = next(p for p in path.iterdir() if p.name.lower() == part.lower())
        except (StopIteration, OSError):
            return None
    return path


def look(prefix):
    c = prefix / 'drive_c'
    inventor = sorted(c.glob('Program Files/Autodesk/Inventor 20[0-9][0-9]/Bin/Inventor.exe'))
    program = [p for p in c.glob('Program Files/Autodesk/*') if 'nastran' in p.name.lower()]
    places = [*c.glob('ProgramData/Autodesk/Inventor*'), *c.glob('Program Files/Autodesk/Inventor 20[0-9][0-9]/Bin/Addins'),
              *c.glob('Program Files/Autodesk/Inventor 20[0-9][0-9]/Addins.disabled'), *c.glob('users/*/AppData/Roaming/Autodesk/Inventor*'),
              *c.glob('users/*/AppData/Roaming/Autodesk/ApplicationPlugins')]
    # other names of the folder of disabled add-ins, wherever the launcher keeps it
    places += [p for p in c.glob('Program Files/Autodesk/Inventor 20[0-9][0-9]/*') if p.name.lower() == 'addins.disabled' and p not in places]
    addins = sorted({a for place in places for a in place.rglob('*') if a.name.lower().endswith('.addin') and 'nastran' in a.name.lower()})
    return inventor, program, addins


def main():
    roots = sys.argv[1:] or [str(pathlib.Path.home()), '/mnt', '/media', '/run/media']
    found, others, installers = [], [], []
    for prefix in prefixes(roots, installers):
        inventor, program, addins = look(prefix)
        if not inventor and not program and not addins:
            continue
        used = max(((prefix / f).stat().st_mtime for f in ('user.reg', 'system.reg') if (prefix / f).exists()), default=0)
        (found if program or addins else others).append((used, prefix, inventor, program, addins))
    for used, prefix, inventor, program, addins in sorted(found, key=lambda x: x[0], reverse=True):
        print(f'NASTRAN  {prefix}')
        print(f'    used last: {datetime.datetime.fromtimestamp(used):%Y-%m-%d %H:%M}   Inventor: {", ".join(p.parent.parent.name for p in inventor) or "no"}')
        libraries = sum(1 for p in program for f in p.rglob('*') if f.suffix.lower() == '.dll')
        print(f'    program: {", ".join(p.name for p in program) or "no"}, {libraries} libraries')
        for addin in addins:
            data = addin.read_bytes()
            text = data.decode('utf-16' if data[:2] in (b'\xff\xfe', b'\xfe\xff') else 'utf-8', 'replace')
            named = re.search(r'<Assembly[^>]*>\s*(.*?)\s*</Assembly>', text, re.S | re.I)
            off = 'disabled' in str(addin).lower()
            if not named:
                state = 'it names no file'
            elif re.match(r'[cC]:', named[1]):
                state = 'its file is there' if inside(prefix, named[1]) else 'ITS FILE IS MISSING'
            else:
                state = 'it names a file WITHOUT a full path' if not (addin.parent / named[1].replace('\\', '/')).exists() else 'its file is there'
            print(f'    add-in: {"TURNED OFF" if off else "on"}, {state}: {addin.relative_to(prefix / "drive_c")}')
        if not addins:
            print('    add-in: MISSING, Inventor does not know about Nastran')
    print(f'prefixes with something of Nastran: {len(found)}')
    print('installers of Nastran: ' + (', '.join(installers) or 'none found'))
    print(f'Inventor without Nastran: {len(others)}')
    for used, prefix, *_ in sorted(others, key=lambda x: x[0], reverse=True):
        print(f'    {datetime.datetime.fromtimestamp(used):%Y-%m-%d %H:%M}  {prefix}')


if __name__ == '__main__':
    main()
