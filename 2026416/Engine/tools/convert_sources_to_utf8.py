#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""
Batch-convert C/C++ sources to UTF-8 (for MSVC /utf-8, code page 65001).

Fixes C4819 when files were saved as GBK but compiled as UTF-8.

Usage (PowerShell):
  # Preview (no files modified):
  python Engine/tools/convert_sources_to_utf8.py --root Engine
  python Engine/tools/convert_sources_to_utf8.py --root Engine --write
  python Engine/tools/convert_sources_to_utf8.py --root Engine --write --bom

Recommended: add /utf-8 to all C++ targets (Project Properties -> C/C++ -> Command Line).

Requires Python 3.7+.
"""

from __future__ import annotations

import argparse
import sys
from pathlib import Path

DEFAULT_EXTS = frozenset({".c", ".cc", ".cpp", ".cxx", ".h", ".hh", ".hpp", ".hxx", ".inl", ".inc"})

SKIP_DIR_NAMES = frozenset({
    ".git", ".vs", "out", "build", "bin", "obj", "x64", "Debug", "Release",
    "node_modules", "vcpkg_installed", ".cursor",
})


def try_decode(data: bytes) -> tuple[str, str]:
    if data.startswith(b"\xef\xbb\xbf"):
        return data.decode("utf-8-sig"), "utf-8-sig"
    try:
        return data.decode("utf-8"), "utf-8"
    except UnicodeDecodeError:
        pass
    for enc in ("gbk", "gb2312", "cp936"):
        try:
            return data.decode(enc), enc
        except (UnicodeDecodeError, LookupError):
            continue
    return data.decode("latin-1"), "latin-1"


def main() -> int:
    ap = argparse.ArgumentParser()
    ap.add_argument(
        "--root",
        type=Path,
        default=None,
        help="Root folder to scan (default: parent of tools/, i.e. Engine)",
    )
    ap.add_argument("--write", action="store_true", help="Write files (default: dry-run only)")
    ap.add_argument("--bom", action="store_true", help="Emit UTF-8 with BOM")
    ap.add_argument("--ext", action="append", default=[], help="Extra extension, e.g. .cu")
    args = ap.parse_args()

    script_dir = Path(__file__).resolve().parent
    root = (args.root or script_dir.parent).resolve()
    if not root.is_dir():
        print(f"ERROR: not a directory: {root}", file=sys.stderr)
        return 2

    exts = set(DEFAULT_EXTS)
    for e in args.ext:
        exts.add(e if str(e).startswith(".") else f".{e}")

    scanned = 0
    updated = 0

    for path in root.rglob("*"):
        if not path.is_file():
            continue
        if any(part in SKIP_DIR_NAMES for part in path.parts):
            continue
        if path.suffix.lower() not in exts:
            continue

        scanned += 1
        raw = path.read_bytes()
        if not raw:
            continue

        text, enc_label = try_decode(raw)
        out_encoding = "utf-8-sig" if args.bom else "utf-8"
        new_raw = text.encode(out_encoding)

        if new_raw == raw:
            continue

        action = f"{enc_label} -> {out_encoding}"
        print(f"{action}: {path.relative_to(root)}")
        updated += 1
        if args.write:
            path.write_bytes(new_raw)

    mode = "WRITE" if args.write else "DRY-RUN"
    print(f"[{mode}] scanned={scanned}, changed={updated}" + (" (files on disk updated)" if args.write else " (re-run with --write to apply)"))
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
