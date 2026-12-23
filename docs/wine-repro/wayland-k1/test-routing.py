"""Offline smoke test with small fixture archives and a recording Wine stub."""
import hashlib
import os
from pathlib import Path
import shutil
import subprocess
import tarfile
import tempfile
import zipfile


def digest(path):
    return hashlib.sha256(path.read_bytes()).hexdigest()


here = Path(__file__).resolve().parent
with tempfile.TemporaryDirectory() as work:
    root = Path(work)
    cache = root / "cache"
    cache.mkdir()
    for script in ("trace.py", "restack.py", "order.py", "visibility.py", "capture.py"):
        shutil.copy(here / script, root)
    launcher = (here / "run.sh").read_text()
    with zipfile.ZipFile(cache / "measure.zip", "w") as archive:
        for arch in ("i686", "x86_64"):
            archive.writestr(f"k1-{arch}.exe", b"")
        archive.writestr("SHA256SUMS", hashlib.sha256(b"").hexdigest() + "  k1-i686.exe\n")
    launcher = launcher.replace("3165b51740058d1e47531198311086d65c23544c3086441c32222574d8b410b6",
                                digest(cache / "measure.zip"))
    with zipfile.ZipFile(cache / "k1-hide.zip", "w") as archive:
        for arch in ("i686", "x86_64"):
            archive.writestr(f"k1-hide-{arch}.exe", b"")
        archive.writestr("SHA256SUMS", hashlib.sha256(b"").hexdigest() + "  k1-hide-i686.exe\n")
    launcher = launcher.replace("87b2f3a29a92dea170a54fea596ae3f25211686d0dd892a8c2c5e446c5ca3889", digest(cache / "k1-hide.zip"))
    with zipfile.ZipFile(cache / "k1-repaint.zip", "w") as archive:
        for arch in ("i686", "x86_64"):
            archive.writestr(f"k1-repaint-{arch}.exe", b"")
        archive.writestr("SHA256SUMS", hashlib.sha256(b"").hexdigest() + "  k1-repaint-i686.exe\n")
    launcher = launcher.replace("c84db5b66738e12ebc903bf0560287467be8db71615186936d4bc8c013787a21", digest(cache / "k1-repaint.zip"))
    with zipfile.ZipFile(cache / "k1-auto.zip", "w") as archive:
        for arch in ("i686", "x86_64"):
            for name in ("k1", "k1-hide", "k1-repaint"):
                archive.writestr(f"{name}-{arch}.exe", b"")
        archive.writestr("SHA256SUMS", hashlib.sha256(b"").hexdigest() + "  k1-i686.exe\n")
    launcher = launcher.replace("3bdfca86939ba7c1fd30fa5b63699a146185f2f9207e202fb1a9e2e25714fa85", digest(cache / "k1-auto.zip"))
    package = root / "winum-11.23-2-x86_64"
    binaries = package / "bin"
    binaries.mkdir(parents=True)
    (binaries / "wineserver").write_text("#!/bin/sh\nexit 0\n")
    (binaries / "wine").write_text("""#!/bin/sh
mkdir -p "$WINEPREFIX/drive_c"
echo "$*" >> "$RECORD"
if [ "$1" = reg ]; then exit 0; fi
echo 'winewayland.drv Created external swapchain' >&2
echo 'trace:wgl:get_window_unused_drawable Window 0 toplevel belongs to another process, presenting remotely' >&2
""")
    for binary in binaries.iterdir():
        binary.chmod(0o755)
    info = package / "BUILDINFO"
    info.write_text("""trial-base:  b70da6799a6f115b0f900c2ad6c8a446880e4e9a
commit:      33c2cca
bce5c1d726400bd0  win32u-rgb10-framebuffer.patch
0b699fc19e911caf  winewayland-gl-other-process.patch
""")
    record = root / "calls"
    env = dict(os.environ, RECORD=str(record), K1_CACHE=str(cache), WAYLAND_DISPLAY="fixture")
    for variant, pin in [
        ("--b01", "d1130a32f9276e6d3f8cc3eab2e092dc6ff8ba49c50ce76e36383dda7230e623"),
        ("--a01-b01", "6c5e4c5853974783eadcfc873b76b7d59ca7b8e1928218ffcfe281fa9cc03d41"),
    ]:
        if variant == "--a01-b01":
            info.write_text(info.read_text() + "f167465fb7688b04  winewayland-remote-child-zorder.patch\n")
        tar = root / (package.name + ".tar.xz")
        with tarfile.open(tar, "w:xz") as archive:
            archive.add(package, arcname=package.name)
        with zipfile.ZipFile(cache / "runtime.zip", "w") as archive:
            archive.write(tar, tar.name)
            archive.writestr(tar.name + ".sha256", digest(tar) + "  " + tar.name + "\n")
        script = root / "run.sh"
        script.write_text(launcher.replace(pin, digest(cache / "runtime.zip")))
        for options in ([], ["--default-routing"], ["--hide"], ["--repaint"]):
            record.write_text("")
            subprocess.run(["bash", script, root, variant, *options], env=env,
                           stdout=subprocess.DEVNULL, check=True)
            calls = record.read_text()
            assert calls.count("EmulateModeset") == (0 if options else 1)
            assert calls.count("--alpha-helper") == (0 if options in (["--hide"], ["--repaint"]) else 2)
            assert calls.count("--separate-helper") == (0 if options == ["--default-routing"] else 2)
    # Missing phase output must prevent a successful auto run.
    (root / "spectacle").write_text("#!/bin/sh\nexit 1\n")
    (root / "spectacle").chmod(0o755)
    env["PATH"] = str(root) + ":" + env["PATH"]
    result = subprocess.run(["bash", script, root, variant, "--auto"], env=env,
                            stdout=subprocess.PIPE, stderr=subprocess.PIPE, text=True)
    assert result.returncode == 1
    assert result.stdout.count("visual_status=INCOMPLETE") == 6
    report = Path(result.stdout.split("colors=")[-1].splitlines()[0])
    assert report.read_text().count("visual_status=INCOMPLETE") == 6
    assert "run_failed=1" in report.read_text()
    subprocess.run(["bash", script, root, "--download-only", "--auto"], env=env,
                   stdout=subprocess.DEVNULL, check=True)
