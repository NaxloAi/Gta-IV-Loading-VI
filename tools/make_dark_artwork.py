#!/usr/bin/env python3
"""Turn GTA VI loading-screen artwork into GTA IV-style dark cards.

The subject (character + anything they hold) is kept pixel-for-pixel; everything
else becomes solid black.  A hand-drawn silhouette per image seeds OpenCV's
GrabCut, which then finds the exact edge.  Run with --preview to also write
mask/polygon debug images.

Usage:
    python tools/make_dark_artwork.py                 # process the registered images
    python tools/make_dark_artwork.py --preview       # + debug overlays in artwork/preview
    python tools/make_dark_artwork.py --auto FILE...  # rough centre-subject fallback for new batches

New artwork: add an entry to ARTWORK below (source name, output name, polygon,
optional strokes), or use --auto for a first pass and then trace a polygon.
"""

from __future__ import annotations

import argparse
import json
from pathlib import Path

import cv2
import numpy as np
from PIL import Image

ROOT = Path(__file__).resolve().parent.parent
SOURCE = ROOT / "artwork" / "source"
DARK = ROOT / "artwork" / "dark"
PREVIEW = ROOT / "artwork" / "preview"

# Letterbox bars of the official artwork (top / bottom), in source pixels.
TOP_BAR = 36
BOTTOM_BAR = 370

# Each polygon is a generous outline of the character and the props they hold.
# Coordinates are in the source 736x414 image.  Outside the polygon is definite
# background; the eroded polygon is definite foreground; GrabCut decides the
# strip in between.  "fg_lines" re-adds thin props that GrabCut tends to drop.
ARTWORK = [
    {
        "source": "1140255199444783871.jpg",
        "output": "loading_01.png",
        "title": "Car wash",
        "polygon": [
            (412, 12), (440, 8), (463, 14), (472, 34), (470, 62), (458, 80),
            (448, 88), (472, 96), (496, 104), (514, 128), (526, 158), (530, 202),
            (526, 244), (518, 268), (532, 274), (536, 302), (528, 316), (508, 312),
            (498, 292), (492, 268), (482, 310), (476, 370), (362, 370), (360, 312),
            (346, 300), (346, 248), (348, 212), (344, 192), (352, 168), (368, 150),
            (372, 128), (372, 100), (390, 88), (398, 66), (400, 36),
        ],
        "fg_polygons": [
            # the yellow glove on the lowered right hand
            [(500, 268), (520, 266), (533, 278), (534, 298), (526, 312), (506, 310), (498, 294)],
        ],
        "bg_polygons": [
            [(398, 30), (410, 30), (410, 105), (398, 105)],   # pink banner beside the head
            [(344, 230), (360, 230), (360, 305), (344, 305)],  # lit car bonnet beside the leg
            [(360, 228), (375, 228), (375, 312), (360, 312)],
        ],
        "fg_lines": [
            # the blue pressure-washer hose hanging in front of the legs
            [(394, 300), (392, 340), (400, 358), (420, 366), (450, 366), (480, 356), (496, 336), (500, 310)],
            [(526, 306), (526, 340), (524, 370)],
        ],
        "line_width": 5,
    },
    {
        "source": "1120129738633507069.jpg",
        "output": "loading_02.png",
        "title": "Boat charters",
        "polygon": [
            (462, 14), (496, 8), (516, 20), (516, 40), (500, 46), (478, 48),
            (466, 62), (452, 82), (446, 104), (410, 96), (388, 52), (396, 44),
            (410, 62), (438, 86), (462, 100), (488, 106), (530, 104), (566, 96),
            (596, 90), (616, 96), (622, 116), (616, 142), (604, 152), (590, 142),
            (596, 168), (606, 186), (600, 202), (580, 206), (556, 196), (540, 174),
            (552, 220), (556, 278), (548, 300), (532, 300), (524, 288), (522, 340),
            (534, 370), (408, 370), (404, 322), (396, 300), (382, 336), (350, 328),
            (346, 300), (354, 230), (364, 170), (376, 128), (396, 108),
        ],
        "dark_fg_polygons": [
            {"polygon": [(386, 44), (396, 42), (452, 94), (442, 104)], "max_brightness": 145},
        ],
        "fg_lines": [
            # shotgun barrels behind the shoulder
            [(390, 52), (412, 76), (442, 96)],
            [(548, 106), (580, 112), (606, 104)],
        ],
        "line_width": 10,
    },
    {
        "source": "773211829822552253.jpg",
        "output": "loading_03.png",
        "title": "Starlet motel",
        "polygon": [
            (300, 22), (322, 10), (356, 8), (374, 20), (374, 44), (362, 62),
            (358, 92), (348, 112), (336, 122), (382, 118), (402, 128), (416, 144),
            (440, 142), (466, 144), (470, 166), (456, 184), (432, 200), (404, 214),
            (410, 250), (416, 276), (424, 312), (438, 348), (448, 370), (352, 370),
            (342, 336), (336, 326), (292, 328), (278, 320), (270, 290), (272, 250),
            (266, 216), (264, 180), (270, 146), (282, 124), (292, 104), (288, 62),
        ],
        "fg_polygons": [],
        "bg_polygons": [
            [(392, 262), (403, 260), (416, 334), (405, 340), (396, 310)],  # sunlit pool deck
            [(268, 302), (282, 302), (282, 322), (268, 322)],                # sliver beside the shorts
            [(399, 278), (418, 278), (418, 334), (399, 334)],                # purple float beside the leg
            [(412, 292), (430, 292), (430, 330), (412, 330)],                # tail of the same float
        ],
        "fg_lines": [],
        "line_width": 4,
    },
    {
        "source": "All of the Grand Theft Auto VI Loading Screen Artworks that we know of so far_.jpg",
        "output": "loading_04.png",
        "title": "Gate",
        "polygon": [
            (412, 12), (440, 4), (470, 8), (486, 24), (484, 52), (494, 68),
            (506, 78), (512, 104), (506, 128), (490, 134), (476, 116), (472, 100),
            (500, 112), (524, 128), (542, 152), (552, 182), (546, 210), (532, 228),
            (514, 238), (508, 276), (508, 340), (512, 370), (362, 370), (364, 310),
            (368, 274), (356, 256), (352, 216), (354, 182), (362, 148), (378, 122),
            (398, 106), (404, 78), (400, 40),
        ],
        "fg_lines": [],
        "line_width": 4,
    },
]


def build_seed(image: np.ndarray, spec: dict) -> np.ndarray:
    h, w = image.shape[:2]
    mask = np.full((h, w), cv2.GC_BGD, np.uint8)

    poly = np.array(spec["polygon"], np.int32)
    cv2.fillPoly(mask, [poly], cv2.GC_PR_FGD)

    # A shrunk copy of the silhouette is guaranteed foreground: this anchors
    # GrabCut's colour model while leaving the outline (and any interior
    # background patches) for it to classify.
    centroid = poly.mean(axis=0)
    core = np.round(centroid + (poly - centroid) * 0.72).astype(np.int32)
    cv2.fillPoly(mask, [core], cv2.GC_FGD)

    # Extremities are far from the centroid, so mark them explicitly: hats,
    # faces, hands and props must survive even when their colour resembles the
    # pastel background.
    for region in spec.get("fg_polygons", []):
        cv2.fillPoly(mask, [np.array(region, np.int32)], cv2.GC_FGD)

    # Known slivers of pastel scenery that sit inside the outline (a banner
    # beside a head, a lit pool deck beside a leg) are forced back out.
    for region in spec.get("bg_polygons", []):
        cv2.fillPoly(mask, [np.array(region, np.int32)], cv2.GC_BGD)

    # Thin props (hoses, gun barrels) are easy for GrabCut to lose.
    for line in spec.get("fg_lines", []):
        cv2.polylines(mask, [np.array(line, np.int32)], False,
                      cv2.GC_FGD, spec.get("line_width", 4))

    # The artwork's bottom bar is never subject.  The top bar is NOT forced:
    # several characters (hat, dreadlocks) deliberately break out of the frame
    # into that strip, and the polygon already marks its background as such.
    mask[BOTTOM_BAR:, :] = cv2.GC_BGD
    return mask


def refine_mask(result: np.ndarray, seed: np.ndarray) -> np.ndarray:
    fg = np.isin(result, (cv2.GC_FGD, cv2.GC_PR_FGD)).astype(np.uint8)

    # Keep every component that touches the definite-foreground core; drop
    # stray islands that only share a colour with the character.
    core = (seed == cv2.GC_FGD).astype(np.uint8)
    count, labels, _, _ = cv2.connectedComponentsWithStats(fg, 8)
    keep = np.zeros(count, bool)
    for label in range(1, count):
        if np.any(core[labels == label]):
            keep[label] = True
    fg = keep[labels].astype(np.uint8)

    # Close pinholes, then fill small enclosed background holes (arm pits,
    # gaps between fingers) while leaving real gaps to the background open.
    fg = cv2.morphologyEx(fg, cv2.MORPH_CLOSE, np.ones((3, 3), np.uint8))
    inv = (1 - fg).astype(np.uint8)
    count, holes, stats, _ = cv2.connectedComponentsWithStats(inv, 8)
    h, w = fg.shape
    for label in range(1, count):
        x, y, bw, bh, area = stats[label]
        touches_border = x == 0 or y == 0 or x + bw == w or y + bh == h
        if not touches_border and area < 1200:
            fg[holes == label] = 1
    return fg


def alpha_from_mask(fg: np.ndarray) -> np.ndarray:
    # Feather by ~1 px so the illustrated outline keeps its anti-aliasing
    # instead of getting a hard pastel fringe against pure black.
    soft = cv2.GaussianBlur(fg.astype(np.float32), (0, 0), 0.8)
    return np.clip(soft * 1.06, 0.0, 1.0)[..., None]


def process(spec: dict, preview: bool) -> None:
    path = SOURCE / spec["source"]
    if not path.is_file():
        raise SystemExit(f"missing source image: {path}")
    rgb = np.asarray(Image.open(path).convert("RGB"))
    bgr = cv2.cvtColor(rgb, cv2.COLOR_RGB2BGR)

    seed = build_seed(bgr, spec)
    mask = seed.copy()
    bgd = np.zeros((1, 65), np.float64)
    fgd = np.zeros((1, 65), np.float64)
    cv2.grabCut(bgr, mask, None, bgd, fgd, 8, cv2.GC_INIT_WITH_MASK)

    fg = refine_mask(mask, seed)

    # A few props are dark on a bright background (a green shotgun barrel on a
    # pastel sky).  GrabCut's colour model prefers the bright strip, so inside
    # these bands keep the dark pixels and drop the light ones explicitly.
    for region in spec.get("dark_fg_polygons", []):
        band = np.zeros_like(fg)
        cv2.fillPoly(band, [np.array(region["polygon"], np.int32)], 1)
        light = cv2.cvtColor(rgb, cv2.COLOR_RGB2GRAY)
        keep = (band == 1) & (light < region.get("max_brightness", 140))
        drop = (band == 1) & ~keep
        fg[keep] = 1
        fg[drop] = 0

    alpha = alpha_from_mask(fg)

    # The official art cuts the figure at the bottom frame line.  A short
    # dissolve into black makes that edge look intentional instead of chopped.
    h = alpha.shape[0]
    y = np.arange(h, dtype=np.float32)[:, None, None]
    t = np.clip((y - 338) / float(BOTTOM_BAR - 338), 0.0, 1.0)
    alpha = alpha * (1.0 - 0.88 * t * t)

    dark = (rgb.astype(np.float32) * alpha).astype(np.uint8)

    DARK.mkdir(parents=True, exist_ok=True)
    Image.fromarray(dark).save(DARK / spec["output"], optimize=True)

    if preview:
        PREVIEW.mkdir(parents=True, exist_ok=True)
        stem = Path(spec["output"]).stem
        poly_img = rgb.copy()
        cv2.polylines(poly_img, [np.array(spec["polygon"], np.int32)], True, (0, 255, 0), 1)
        Image.fromarray(poly_img).save(PREVIEW / f"{stem}_polygon.png")
        Image.fromarray((alpha[..., 0] * 255).astype(np.uint8)).save(PREVIEW / f"{stem}_mask.png")
    print(f"{spec['output']}: {spec['title']}  subject={int(fg.sum())} px")


def auto_spec(path: Path, index: int) -> dict:
    im = Image.open(path)
    w, h = im.size
    return {
        "source": path.name,
        "output": f"loading_auto_{index:02d}.png",
        "title": path.stem,
        "polygon": [
            (int(w * 0.38), TOP_BAR), (int(w * 0.62), TOP_BAR),
            (int(w * 0.74), int(h * 0.35)), (int(w * 0.72), BOTTOM_BAR),
            (int(w * 0.30), BOTTOM_BAR), (int(w * 0.27), int(h * 0.35)),
        ],
        "fg_lines": [],
        "line_width": 4,
    }


def main() -> None:
    ap = argparse.ArgumentParser()
    ap.add_argument("--preview", action="store_true")
    ap.add_argument("--auto", nargs="+", type=Path, metavar="FILE")
    args = ap.parse_args()

    specs = ARTWORK
    if args.auto:
        specs = [auto_spec(p, i + 1) for i, p in enumerate(args.auto)]
        for p in args.auto:
            if p.is_file() and not (SOURCE / p.name).exists():
                (SOURCE / p.name).write_bytes(p.read_bytes())
    for spec in specs:
        process(spec, args.preview)

    (DARK / "artwork.json").write_text(
        json.dumps(
            [{"file": s["output"], "title": s["title"], "source": s["source"]} for s in specs],
            indent=2, ensure_ascii=False,
        ) + "\n", encoding="utf-8",
    )


if __name__ == "__main__":
    main()
