"""Look for literal Delete bindings in local AutoCAD CUIX copies, read only."""
# AI-assisted (Codex), original code. LGPL-2.1-or-later.
from pathlib import Path
import re
import sys
import xml.etree.ElementTree as ET
import zipfile


def fields(node):
    return [v.strip().lower() for n in node.iter() for v in [n.text or '', *n.attrib.values()] if v.strip()]


def scan(path):
    bindings = []
    skipped = members = accelerators = 0
    budget = 32 << 20
    with zipfile.ZipFile(path) as archive:
        for entry in archive.infolist():
            if not entry.filename.lower().endswith(('.cui','.xml')):
                continue
            if entry.file_size > min(budget, 8 << 20):
                skipped += 1
                continue
            budget -= entry.file_size
            data = archive.read(entry)
            try:
                if b'<!DOCTYPE' in data.replace(b'\x00',b''):
                    skipped += 1
                    continue
                root = ET.fromstring(data)
            except (ET.ParseError,LookupError,ValueError):
                skipped += 1
                continue
            members += 1
            for node in root.iter():
                tag = node.tag.split('}')[-1].lower()
                if tag not in ('accelerator','shortcutkey','keyboardshortcut'):
                    continue
                accelerators += 1
                values = fields(node)
                if any(v in ('delete','del','vk_delete','[delete]','[del]') for v in values):
                    bindings.append(any(re.search(r'(^|[^a-z])erase([^a-z]|$)',v) for v in values))
    return f'xml={members} skipped={skipped} accelerators={accelerators} literal_delete={len(bindings)} erase_hint={sum(bindings)}'


def main(drive):
    for category, base, pattern in (
        ('profile',drive/'users','*/AppData/Roaming/Autodesk/AutoCAD 2027*/**/*'),
        ('factory',drive/'Program Files'/'Autodesk','AutoCAD 2027*/UserDataCache/**/*'),
    ):
        paths = sorted(p for p in base.glob(pattern) if p.name.lower()=='acad.cuix' and
                       p.is_file() and p.resolve().is_relative_to(drive.resolve()))
        print(f'{category}_copies={len(paths)}')
        for i,path in enumerate(paths[:10],1):
            try:
                result = scan(path)
            except (zipfile.BadZipFile,RuntimeError,OSError):
                result = 'unreadable=1'
            print(f'{category}={i} {result}')


if __name__ == '__main__':
    main(Path(sys.argv[1]))
