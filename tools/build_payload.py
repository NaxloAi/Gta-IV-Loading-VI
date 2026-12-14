#!/usr/bin/env python3
"""Build the mod package that the launcher installs (offline) or downloads
(online), plus its SHA-256 checksum.

The archive uses STORED entries so the launcher's small C++ ZIP reader needs no
compression library.  File names are the exact paths inside the VODKA folder.

    python tools/build_payload.py --asi dist/GtaIVLoadingVI.asi
    python tools/build_payload.py --asi dist/GtaIVLoadingVI.asi --music path/to/music.mp3
"""

from __future__ import annotations

import argparse
import hashlib
import zipfile
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
DIST = ROOT / "dist"
DATA = ROOT / "mod" / "data"
ART = ROOT / "artwork" / "dark"

VERSION = (ROOT / "VERSION").read_text(encoding="utf-8").strip()
ASSET = "GtaIVLoadingVI-Payload.zip"


def main() -> None:
    ap = argparse.ArgumentParser()
    ap.add_argument("--asi", type=Path, default=DIST / "GtaIVLoadingVI.asi")
    ap.add_argument("--music", type=Path, default=None)
    ap.add_argument("--out", type=Path, default=DIST / ASSET)
    args = ap.parse_args()

    if not args.asi.is_file():
        raise SystemExit(f"missing built plugin: {args.asi} (build mod/build.cmd first)")

    files: list[tuple[str, Path]] = [
        ("mods/GtaIVLoadingVI.asi", args.asi),
        ("mods/GtaIVLoadingVIData/GtaIVLoadingVI.ini", DATA / "GtaIVLoadingVI.ini"),
        ("mods/GtaIVLoadingVIData/README.txt", DATA / "README.txt"),
    ]
    art = sorted(p for p in ART.glob("*") if p.suffix.lower() in (".png", ".jpg", ".jpeg"))
    if not art:
        raise SystemExit(f"no dark artwork in {ART}")
    files += [(f"mods/GtaIVLoadingVIData/artwork/{p.name}", p) for p in art]
    if args.music:
        if not args.music.is_file():
            raise SystemExit(f"missing music: {args.music}")
        files.append(("mods/GtaIVLoadingVIData/music.mp3", args.music))

    for name, path in files:
        if not path.is_file():
            raise SystemExit(f"missing input file: {path}")

    DIST.mkdir(exist_ok=True)
    zi_date = (2026, 1, 1, 0, 0, 0)
    with zipfile.ZipFile(args.out, "w", compression=zipfile.ZIP_STORED) as z:
        def add(name: str, data: bytes) -> None:
            info = zipfile.ZipInfo(name, zi_date)
            info.compress_type = zipfile.ZIP_STORED
            info.external_attr = 0o644 << 16
            z.writestr(info, data)

        add("VERSION", (VERSION + "\n").encode("ascii"))
        for name, path in files:
            add(name, path.read_bytes())

    digest = hashlib.sha256(args.out.read_bytes()).hexdigest()
    (args.out.with_suffix(args.out.suffix + ".sha256")).write_text(
        f"{digest}  {args.out.name}\n", encoding="ascii"
    )
    print(f"{args.out.name}: {args.out.stat().st_size} bytes, {len(files) + 1} entries, sha256 {digest}")


if __name__ == "__main__":
    main()
