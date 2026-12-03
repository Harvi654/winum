#!/usr/bin/env python3
# SPDX-License-Identifier: MIT
"""Compile, validate and embed the original SM 6.0 shaders."""

import argparse
from pathlib import Path
import re
import subprocess


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--dxc", required=True, type=Path)
    parser.add_argument("--verify", required=True, type=Path)
    parser.add_argument("--out", required=True, type=Path)
    args = parser.parse_args()
    args.out.mkdir(parents=True, exist_ok=True)
    source = Path(__file__).with_name("transforms.hlsl").resolve()
    entries = {}
    files = []

    def compile_shader(name, profile, entry, source_kind=0, layout=0, base=0):
        binary = args.out / f"{name}.dxil"
        listing = binary.with_suffix(".asm")
        subprocess.run(
            [str(args.dxc.resolve()), "-T", profile, "-E", entry,
             "-D", f"SOURCE={source_kind}", "-D", f"LAYOUT={layout}",
             "-D", f"USE_BASE={base}", "-Ges", "-WX", "-O3",
             "-Fo", str(binary), "-Fc", str(listing), str(source)],
            check=True,
        )
        if source_kind == 1:
            stride = (16, 64, 48, 48, 64)[layout]
            text = listing.read_text()
            if not re.search(r"\}\s+\$Element;\s+; Offset:\s+0 Size:\s+" + str(stride) + r"\b", text):
                raise ValueError(f"{name}: structured record stride is not {stride} in DXIL")
        if source_kind == 5:
            signature = listing.read_text().split("; Output signature:", 1)[0]
            actual = {int(index) for index in re.findall(r"^;\s+TEXCOORD\s+(\d+)\s+", signature, re.MULTILINE)}
            expected = set() if layout else set(range(12, 16))
            if actual != expected:
                raise ValueError(f"{name}: unexpected VS TEXCOORD signature {actual}")
        files.append(str(binary))
        entries[name] = binary.read_bytes()

    compile_shader("pixel", "ps_6_0", "PSMain")
    compile_shader("vs_control", "vs_6_0", "VSMain")
    for kind in (1, 2, 3, 4):
        layouts = {1: range(5), 2: range(5), 3: range(1, 6), 4: range(1)}[kind]
        for layout in layouts:
            for base in (0, 1):
                compile_shader(f"vs_{kind}_{layout}_{base}", "vs_6_0", "VSMain", kind, layout, base)

    for layout in (0, 1):
        compile_shader(f"vs_5_{layout}_0", "vs_6_0", "VSMain", 5, layout)

    subprocess.run([str(args.verify.resolve()), *files], check=True)

    # Check that the verifier rejects a container with a modified signature.
    corrupt = args.out / "bad-signature.dxil"
    data = bytearray(entries["pixel"])
    data[4] ^= 1
    corrupt.write_bytes(data)
    if subprocess.run([str(args.verify.resolve()), str(corrupt)]).returncode != 1:
        raise ValueError("the verifier did not reject the changed signature")

    with (args.out / "shaders.h").open("w") as header:
        for name, data in entries.items():
            header.write(f"static const unsigned char {name}[] = {{\n")
            for offset in range(0, len(data), 16):
                row = data[offset:offset + 16]
                header.write("    " + ", ".join(f"0x{value:02x}" for value in row) + ",\n")
            header.write("};\n")
        header.write("\nstatic const D3D12_SHADER_BYTECODE vertex[6][6][2] = {\n")
        for kind in range(6):
            header.write("    {\n")
            for layout in range(6):
                names = ["vs_control", None] if kind == layout == 0 else [
                    f"vs_{kind}_{0 if kind == 4 else layout}_{base}" for base in range(2)
                ]
                slots = [f"{{{name}, sizeof({name})}}" if name in entries else "{}" for name in names]
                header.write("        {" + ", ".join(slots) + "},\n")
            header.write("    },\n")
        header.write("};\n")


if __name__ == "__main__":
    main()
