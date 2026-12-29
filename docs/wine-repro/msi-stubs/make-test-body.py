#!/usr/bin/env python3
"""Copy the tests of the msi-* candidates out of a patched Wine tree, unchanged,
so that l1.c can run them on Windows.

usage: make-test-body.py <wine source> > test-body.h

Original, AI-assisted (Claude). LGPL-2.1-or-later."""
import sys
from pathlib import Path

BLOCKS = (  # file, first line of the block, what follows it
    ("db.c", "static UINT where_query(", "START_TEST(db)"),
    ("source.c", "#define CHANGE_PRODUCT ", "START_TEST(source)"),
    ("package.c", "static MSIHANDLE create_states_package(", "START_TEST(package)"),
    ("msi.c", "#define USE_MACHINE ", "START_TEST(msi)"),
)

tests = Path(sys.argv[1]) / "dlls/msi/tests"
for name, first, end in BLOCKS:
    text = (tests / name).read_text()
    if text.count(first) != 1 or text.count(end) != 1:
        sys.exit(f"{name}: the block was not found")
    start = text.index(first)
    print(f"/* from dlls/msi/tests/{name} */")
    print(text[start:text.index(end, start)], end="")
