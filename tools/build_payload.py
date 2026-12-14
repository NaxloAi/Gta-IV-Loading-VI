#!/usr/bin/env python3
"""Build the mod package that the launcher installs (offline) or downloads
(online), plus its SHA-256 checksum.

The archive uses STORED entries so the launcher's small C++ ZIP reader needs no
compression library.  File names are the exact paths inside the VODKA folder.

Bundled prerequisites (from the pinned Kerosene / ViceHook distribution) are
included too.  The launcher installs them ONLY when they are missing and never
removes them, because other mods share the same hook and ASI loader.

    python tools/build_payload.py --asi dist/GtaIVLoadingVI.asi
    python tools/build_payload.py --asi dist/GtaIVLoadingVI.asi --prereq-dir dist/prereq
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
LICENSES = ROOT / "licenses"
VICEHOOK_SDK = ROOT / "sdk" / "vicehook"

VERSION = (ROOT / "VERSION").read_text(encoding="utf-8").strip()
ASSET = "GtaIVLoadingVI-Payload.zip"


def find_prerequisite(folder: Path, name: str, subdirs: tuple[str, ...]) -> Path:
    for candidate in (folder / name, *(folder / sub / name for sub in subdirs)):
        if candidate.is_file():
            return candidate
    raise SystemExit(
        f"missing prerequisite {name} in {folder}\n"
        "Run scripts/Get-Prerequisites.ps1 first (or pass --allow-missing-prereq for tests)."
    )


def notice_text() -> bytes:
    parts = [
        "GTA IV Loading VI - third-party notices",
        "=" * 40,
        "The mod payload bundles ViceHook.dll and xinput1_4.dll from the pinned",
        "Kerosene 0.11.0-alpha larp distribution. See the files below.",
        "",
    ]
    for path in sorted(LICENSES.glob("*")):
        if path.is_file():
            parts += [path.name, "-" * len(path.name),
                      path.read_text(encoding="utf-8", errors="replace"), ""]
    for name in ("LICENSE", "NOTICE.md"):
        path = VICEHOOK_SDK / name
        if path.is_file():
            parts += [f"ViceHook {name}", "-" * (9 + len(name)),
                      path.read_text(encoding="utf-8", errors="replace"), ""]
    return ("\n".join(parts) + "\n").encode("utf-8")


def main() -> None:
    ap = argparse.ArgumentParser()
    ap.add_argument("--asi", type=Path, default=DIST / "GtaIVLoadingVI.asi")
    ap.add_argument("--prereq-dir", type=Path, default=DIST / "prereq",
                    help="folder containing ViceHook.dll and xinput1_4.dll")
    ap.add_argument("--allow-missing-prereq", action="store_true",
                    help="build a payload without prerequisites (development only)")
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

    if not args.allow_missing_prereq:
        vicehook = find_prerequisite(args.prereq_dir, "ViceHook.dll", ("mods",))
        loader = find_prerequisite(args.prereq_dir, "xinput1_4.dll", ("bin",))
        for path in (vicehook, loader):
            if path.read_bytes()[:2] != b"MZ":
                raise SystemExit(f"not a Windows DLL (no MZ header): {path}")
        files += [("mods/ViceHook.dll", vicehook), ("xinput1_4.dll", loader)]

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
        add("mods/GtaIVLoadingVIData/LICENSES.txt", notice_text())

    count = len(files) + 2  # VERSION + LICENSES.txt
    digest = hashlib.sha256(args.out.read_bytes()).hexdigest()
    (args.out.with_suffix(args.out.suffix + ".sha256")).write_text(
        f"{digest}  {args.out.name}\n", encoding="ascii"
    )
    print(f"{args.out.name}: {args.out.stat().st_size} bytes, {count} entries, sha256 {digest}")


if __name__ == "__main__":
    main()
