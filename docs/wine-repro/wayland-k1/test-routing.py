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

    # Exercise both pinned N3 variants without network, Wine or desktop access.
    for name in ("n3.py", "run-n3.sh"):
        shutil.copy(here / name, root)
    with zipfile.ZipFile(cache / "k1-n3.zip", "w") as archive:
        for arch in ("i686", "x86_64"):
            for name in ("move", "frame"):
                archive.writestr(f"k1-{name}-{arch}.exe", b"")
        archive.writestr("SHA256SUMS", hashlib.sha256(b"").hexdigest() + "  k1-move-i686.exe\n")
    script.write_text(launcher.replace("242e78d2990473d0801f8435b1c4f5048854d9db2c733cb906146aa6d55793a7",
                                       digest(cache / "k1-n3.zip")))
    (root / "gh").write_text("""#!/bin/bash
case "$*" in
    *artifacts/*/zip*) id=${2%/zip}; cat "$FIX/${id##*/}" ;;
    *artifacts*) if [[ "$*" == *k1-a09-a19* ]]; then id=2; else id=1; fi
        printf '%s\\tsha256:%s\\n' "$id" "$(sha256sum "$FIX/$id" | cut -d' ' -f1)" ;;
    *head_sha*) echo '.github/workflows/test-k1-n3.yml 29240992e1c35cfd2a63b8ba9b23217881761680 success' ;;
    *) echo success ;;
esac
""")
    (root / "gh").chmod(0o755)
    env["FIX"] = str(root)
    (root / "capture.py").write_text("""import sys
for line in sys.stdin:
    print(line.strip())
print('visual_status=sampled')
""")
    info.write_text(info.read_text().replace("33c2cca", "2924099") +
                    "2ed6dc81af7fc053  win32u-remote-frame-handoff.patch\n3a06503a2a896bb9  k1-n3-trace.patch\n")
    for number in (1, 2):
        if number == 2:
            info.write_text(info.read_text() + "3a27777d3a3a4fdf  win32u-presenter.patch\n")
        with (binaries / "wine").open("a") as out:
            if number == 2:
                out.write("echo 'swapchain presenter window 123' >&2\n")
            else:
                for event in ("queue", "sample green", "step 2", "sample quiet", "step 3", "sample late",
                              "step 4", "queue", "sample blue"):
                    if event == "queue":
                        out.write("echo ':d3dkmt:d3dkmt_swapchain_queue_present local' >&2\n")
                        out.write("echo ':d3dkmt:d3dkmt_swapchain_release_image local' >&2\n")
                    else:
                        out.write(f"echo 'K1N3 {event}' >&2\n")
        with tarfile.open(tar, "w:xz") as archive:
            archive.add(package, arcname=package.name)
        with zipfile.ZipFile(root / str(number), "w") as archive:
            archive.write(tar, tar.name)
            archive.writestr(tar.name + ".sha256", digest(tar) + "  " + tar.name + "\n")
    result = subprocess.run(["bash", root / "run-n3.sh", root], env=env,
                            stdout=subprocess.PIPE, text=True, check=True)
    combined = Path(result.stdout.split("combined_summary=")[1].strip()).read_text()
    assert combined.count("trace_complete=1") == 8 and combined.count("run_failed=0") == 2

    # The N4 wrapper must launch every case in each fresh runtime prefix
    # without invoking the capture path. The observer has its own live fixture.
    shutil.copy(here / "run-n4.sh", root)
    (root / "n4.py").write_text("""import sys
print("fixture=" + sys.argv[1] + "/" + sys.argv[2])
""")
    with zipfile.ZipFile(cache / "k1-n4.zip", "w") as archive:
        for arch in ("i686", "x86_64"):
            archive.writestr(f"k1-n4-{arch}.exe", b"")
        archive.writestr("SHA256SUMS", hashlib.sha256(b"").hexdigest() + "  k1-n4-i686.exe\n")
    script.write_text(launcher.replace("c0506302df72b4914c21e503a277a71708873a558ff9030fb8739d043a1526c7",
                                       digest(cache / "k1-n4.zip")))
    result = subprocess.run(["bash", root / "run-n4.sh", root], env=env,
                            stdout=subprocess.PIPE, text=True, check=True)
    combined = Path(result.stdout.split("combined_summary=")[1].strip()).read_text()
    assert combined.count("observer_failed=0") == 2 and "visual_status" not in combined
    for variant in ("a09", "a09-a19"):
        for mode in ("resume", "async", "ancestor", "sync", "destroy", "loss"):
            assert combined.splitlines().count(f"fixture={mode}/{variant}") == 2

    shutil.copy(cache / "k1-n4.zip", cache / "k1-n4a-witness.zip")
    script.write_text(launcher.replace("25b4d151b30f3d27772b861972513f0419b4f9ee183e2fe76a642fa13c3521ad",
                                       digest(cache / "k1-n4a-witness.zip")))
    result = subprocess.run(["bash", script, root, "--a09-a19", "--n4a"], env=env,
                            stdout=subprocess.PIPE, text=True, check=True)
    assert [s for s in result.stdout.splitlines() if s.startswith("fixture=")] == [
        "fixture=present-resume/a09-a19", "fixture=present-loss/a09-a19"] * 2
    assert subprocess.run(["bash", script, root, "--a09", "--n4a"], env=env).returncode == 2

    info.write_text(info.read_text().replace("2924099", "0fd88eb") +
                    "382f17094b7b22fa  win32u-swapchain-host-exit.patch\n")
    with tarfile.open(tar, "w:xz") as archive:
        archive.add(package, arcname=package.name)
    with zipfile.ZipFile(root / "3", "w") as archive:
        archive.write(tar, tar.name)
        archive.writestr(tar.name + ".sha256", digest(tar) + "  " + tar.name + "\n")
    gh = root / "gh"
    gh.write_text(gh.read_text().replace("id=2", "id=3").replace("k1-a09-a19", "k1-host-exit")
                  .replace("test-k1-n3.yml 29240992e1c35cfd2a63b8ba9b23217881761680",
                           "test-k1-host-exit.yml 0fd88eb5a22044c3ca2911eb6f48f6c1dbc9cfb5"))
    result = subprocess.run(["bash", script, root, "--host-exit", "--n4a"], env=env,
                            stdout=subprocess.PIPE, text=True, check=True)
    assert result.stdout.count("fixture=present-resume/host-exit") == 2
    assert result.stdout.count("fixture=present-loss/host-exit") == 2

    shutil.copy(cache / "k1-n4.zip", cache / "k1-n4a-lock.zip")
    script.write_text(launcher.replace("031744b64a1acd3302524e2efb5ee8bb2b045d77f8faa5c9b4cb8ad9b36b871c",
                                       digest(cache / "k1-n4a-lock.zip")))
    result = subprocess.run(["bash", script, root, "--host-exit", "--n4a-lock"], env=env,
                            stdout=subprocess.PIPE, text=True, check=True)
    assert [s for s in result.stdout.splitlines() if s.startswith("fixture=")] == [
        "fixture=lock-resume/host-exit", "fixture=lock-before/host-exit", "fixture=lock-after/host-exit"] * 2
    assert subprocess.run(["bash", script, root, "--a09", "--n4a-lock"], env=env).returncode == 2

    info.write_text(info.read_text().replace("0fd88eb", "88fab6e").replace(
        "382f17094b7b22fa  win32u-swapchain-host-exit.patch",
        "070cfb93511b4e90  server-keyed-mutex-handle-owner.patch\nbb2031efdb98608c  win32u-swapchain-host-exit.patch"))
    with tarfile.open(tar, "w:xz") as archive:
        archive.add(package, arcname=package.name)
    with zipfile.ZipFile(root / "3", "w") as archive:
        archive.write(tar, tar.name)
        archive.writestr(tar.name + ".sha256", digest(tar) + "  " + tar.name + "\n")
    gh.write_text(gh.read_text().replace("k1-host-exit", "k1-host-exit-v2").replace(
        "test-k1-host-exit-v2.yml 0fd88eb5a22044c3ca2911eb6f48f6c1dbc9cfb5",
        "test-k1-host-exit-v2.yml 88fab6e0fefa48eca96301148d085c6b838d48b0"))
    shutil.copy(here / "run-host-exit-v2.sh", root)
    script.write_text(script.read_text().replace(
        "25b4d151b30f3d27772b861972513f0419b4f9ee183e2fe76a642fa13c3521ad", digest(cache / "k1-n4a-witness.zip")))
    result = subprocess.run(["bash", root / "run-host-exit-v2.sh", root], env=env,
                            stdout=subprocess.PIPE, text=True, check=True)
    combined = Path(result.stdout.split("combined_summary=")[1].strip()).read_text()
    for mode in ("present-resume", "present-loss", "lock-resume", "lock-before", "lock-after"):
        assert combined.splitlines().count(f"fixture={mode}/host-exit-v2") == 2

    # v3 and later have their own runtime, another probe and two more scenarios.
    v2_gh, v2_script, v2_info, v2_zip = gh.read_text(), script.read_text(), info.read_text(), (root / "3").read_bytes()
    for version, commit, server in (("v3", "a2d91a26df001e74f3b2f44cf1097ef99d0f7461", "2d035f92b32cf930"),
                                    ("v4", "8c32d62982eeab4aeaeb39e17da6b81ff7acf2d2", "f19e335b3e838da3"),
                                    ("v5", "5292e27bc3896b7108e919a1abb78ad6d6948f1b", "c453de070d9b5b04"),
                                    ("v6", "c072780aa8288a020a122955e33aa01df37de246", "c453de070d9b5b04"),
                                    ("v7", "7f7cc8febde737aece04f153d80a16cd58b02596", "c453de070d9b5b04"),
                                    ("v8", "b338b3afb7083f4213f382069500c17a7e4350b1", "c453de070d9b5b04")):
        new, last = version in ("v6", "v7", "v8"), version in ("v7", "v8")
        exit_patch = "81110ee84a91ff1a"
        if new:
            exit_patch = "d29818a5e58f5bfa  win32u-swapchain-host-exit.patch\nda1b426233386ce2  win32u-swapchain-orphans.patch\n#"
        if last:
            exit_patch = ("d103369f4778374a  win32u-swapchain-host-exit.patch\nb67c96621b990997  win32u-swapchain-orphans.patch\n"
                          "2e4bb7ac84fa64fb  win32u-remote-gl-hidden-swap.patch\n#")
        if version == "v8":
            exit_patch = exit_patch.replace("b67c96621b990997", "8bbe00e55d5fa0cb  server-d3dkmt-fence-waiters.patch\nfdbf9ce9cc5593bd")
        info.write_text(v2_info.replace("88fab6e", commit[:7]).replace(
            "070cfb93511b4e90  server-keyed-mutex-handle-owner.patch",
            server + "  server-keyed-mutex-handle-owner.patch\n208ef9b7688b3b37  server-keyed-mutex-64bit-key.patch")
            .replace("bb2031efdb98608c", exit_patch))
        with tarfile.open(tar, "w:xz") as archive:
            archive.add(package, arcname=package.name)
        with zipfile.ZipFile(root / "3", "w") as archive:
            archive.write(tar, tar.name)
            archive.writestr(tar.name + ".sha256", digest(tar) + "  " + tar.name + "\n")
        gh.write_text(v2_gh.replace("k1-host-exit-v2", "k1-host-exit-" + version).replace(
            f"test-k1-host-exit-{version}.yml 88fab6e0fefa48eca96301148d085c6b838d48b0",
            f"test-k1-host-exit-{version}.yml {commit}"))
        shutil.copy(cache / "k1-n4.zip", cache / "k1-n4a-reparent.zip")
        script.write_text(v2_script.replace("15affc65953375454c5d768554b48976100c19a90fc3ac2ebc4863c006337176",
                                            digest(cache / "k1-n4a-reparent.zip")))
        if new:
            with zipfile.ZipFile(cache / "k1-n4-cycles-3.zip", "w") as archive:
                for arch in ("i686", "x86_64"):
                    archive.writestr(f"k1-n4-{arch}.exe", b"")
                    archive.writestr(f"k1-cycles-{arch}.exe", b"")
                archive.writestr("SHA256SUMS", hashlib.sha256(b"").hexdigest() + "  k1-cycles-i686.exe\n")
            script.write_text(script.read_text().replace(
                "1270ac6860ef4fb430d6188ea47eebe11ce282bf6c32107e1e7cf54abcd9fdc3", digest(cache / "k1-n4-cycles-3.zip")))
            # One failed set of cycles must not hide the others, but must fail the batch.
            (root / "cycles.py").write_text("import sys\nprint('fixture=cycles-' + sys.argv[1])\n"
                                            "sys.exit(sys.argv[1] == 'kill')\n")
        shutil.copy(here / f"run-host-exit-{version}.sh", root)
        result = subprocess.run(["bash", root / f"run-host-exit-{version}.sh", root], env=env,
                                stdout=subprocess.PIPE, text=True)
        assert result.returncode == int(new)
        combined = Path(result.stdout.split("combined_summary=")[1].strip()).read_text()
        for mode in ("present-resume", "present-loss", "present-reparent",
                     "lock-resume", "lock-before", "lock-after", "lock-owned") + (
                         ("exit-slow", "presenter-loss") if new else ()) + (("lock-presenter",) if last else ()):
            assert combined.splitlines().count(f"fixture={mode}/host-exit-{version}") == 2
        for end in ("quit", "kill", "locked", "slow"):
            assert combined.splitlines().count(f"fixture=cycles-{end}") == 2 * new
        for end in ("busy", "foreign", "vanish", "late", "reuse", "allowed", "denied"):
            assert combined.splitlines().count(f"fixture=cycles-{end}") == 2 * last
        assert combined.count("/kill observer_exit=1") == 2 * new
    gh.write_text(v2_gh)
    script.write_text(v2_script)
    info.write_text(v2_info)
    (root / "3").write_bytes(v2_zip)

    # A failed scenario must fail the batch, not only its own line.
    (root / "n4.py").write_text("""import sys
print("fixture=" + sys.argv[1] + "/" + sys.argv[2])
sys.exit(2 if sys.argv[1] == "lock-after" else 0)
""")
    result = subprocess.run(["bash", root / "run-host-exit-v2.sh", root], env=env, stdout=subprocess.PIPE, text=True)
    assert result.returncode == 1
    combined = Path(result.stdout.split("combined_summary=")[1].strip()).read_text()
    assert combined.count("observer_failed=1") == 1 and combined.count("/lock-after observer_exit=2") == 2
