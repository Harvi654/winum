#!/usr/bin/env python3
"""What the browser processes of Inventor's Home page did in a run of l4.sh. AI-assisted (Claude), LGPL-2.1-or-later.

   home-report.py LOG_DIRECTORY...

Prints counts, module names and graphics errors only: no page addresses, no paths, no command lines.
With L4_TRACE=home in the environment, l4.sh writes the lines this needs for a complete answer.
"""
import collections
import pathlib
import re
import sys

LINE = re.compile(r'^(?:\d+\.\d+:)?([0-9a-f]{4,8}):([0-9a-f]{4,8}):(\w+):(\w+):(\S+)\s?(.*)$')
MODULES = ('libglesv2', 'opengl32', 'd3d11', 'wined3d', 'vk_swiftshader', 'vulkan-1', 'dcomp', 'winewayland', 'winex11')
BROWSER = ('msedgewebview2.exe', 'chrome.exe')
GRAPHICS = re.compile(r'\b(ui|gpu|components|third_party)[\\/](gl|ipc|command_buffer|viz|angle|config)\b')


def clean(text):
    text = re.sub(r'(0x)?[0-9A-Fa-f]{6,16}\b', 'X', text)
    text = re.sub(r'\S+://\S+|[A-Za-z]:\\\S+|/home/\S+', '(removed)', text)
    return text[:170]


def report(directory):
    logs = sorted(pathlib.Path(directory).glob('inventor-*.log')) or sorted(pathlib.Path(directory).glob('log'))
    print(f'== {pathlib.Path(directory).name}')
    if not logs:
        print('no log')
        return
    modules = collections.defaultdict(set)
    counts = collections.defaultdict(collections.Counter)
    errors = collections.defaultdict(collections.Counter)
    started = collections.Counter()
    browser, remote = set(), collections.Counter()
    with open(logs[-1], errors='replace') as log:
        for line in log:
            if not (match := LINE.match(line.rstrip('\n'))):
                continue
            pid, _, level, channel, function, text = match.groups()
            if channel == 'loaddll':
                if loaded := re.search(r'Loaded L"(?:.*\\\\)?([^"\\]+)" .*: (\w+)', text):
                    name = loaded[1].lower()
                    if name in BROWSER:
                        browser.add(pid)
                    if name.rsplit('.', 1)[0] in MODULES:
                        modules[pid].add(f'{name.rsplit(".", 1)[0]}:{loaded[2]}')
            elif channel == 'process' and any(name in text.lower() for name in BROWSER):
                # not every process passes its line through the same function, so a start can count twice
                kind = re.search(r'--type=([a-z-]+)', text)
                if kind and kind[1] == 'gpu-process':
                    switches = re.findall(r'--(use-angle|use-gl|disable-gpu|gpu-preferences)(?:=([a-z0-9-]+))?(?=[\s"])', text)
                    started[' '.join(f'{k}={v}' if v else k for k, v in switches if k != 'gpu-preferences') or 'no switch'] += 1
            elif channel == 'd3dkmt' and 'swapchain' in function:
                remote[f'{"browser" if pid in browser else "other"} {level} {function} {clean(text) if level != "trace" else text.split(" ")[0]}'] += 1
            elif channel == 'wgl' and level == 'trace':
                if function == 'win32u_context_create' and text.startswith('created'):
                    counts[pid]['contexts'] += 1
                elif 'presenting remotely' in text:
                    counts[pid]['remote windows'] += 1
                elif function in ('framebuffer_surface_swap', 'wayland_drawable_swap', 'win32u_wglSwapBuffers'):
                    counts[pid][function] += 1
                elif function == 'win32u_wglSetPixelFormat':
                    counts[pid]['SetPixelFormat'] += 1
            if level in ('err', 'warn') and channel in ('wgl', 'd3d', 'd3d11', 'dxgi', 'waylanddrv', 'opengl', 'vulkan') \
                    and 'extension' not in text.lower() and 'not found' not in text and "doesn't support" not in text:
                errors[pid][f'{level}:{channel}:{function} {clean(text)}'] += 1
    print(f'browser processes={len(browser)} gpu process starts={dict(started) or "not traced"}')
    for pid in sorted(browser):
        found = {m for m in modules[pid] if not m.startswith('wine')}
        if found or counts[pid] or errors[pid]:
            print(f'  browser {pid} loaded={" ".join(sorted(modules[pid]))} {dict(counts[pid]) or ""}')
    for text, n in remote.most_common(12):
        print(f'  {n:5} {text}')
    for who, pids in (('browser', browser), ('other', set(errors) - browser)):
        for text, n in sum((errors[p] for p in pids), collections.Counter()).most_common(8):
            print(f'  {n:5} {who} {text}')
    page = collections.Counter()
    for chromium in list(pathlib.Path(directory).glob('webview*.log')) + ([logs[-1]] if logs[-1].name == 'log' else []):
        for line in open(chromium, errors='replace'):
            if (m := re.search(r':(ERROR|FATAL|WARNING):(.*)', line)) and GRAPHICS.search(m[2]):
                page[clean(m[2])] += 1
    for text, n in page.most_common(12):
        print(f'  {n:5} page {text}')


if len(sys.argv) < 2:
    sys.exit(__doc__)
for path in sys.argv[1:]:
    report(path)
