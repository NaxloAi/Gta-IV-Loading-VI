#!/usr/bin/env python3
"""Composite original artwork foregrounds onto generated noir backgrounds.
Run make_dark_artwork.py --preview first to generate foreground masks.
"""
from pathlib import Path
from PIL import Image, ImageOps, ImageDraw
import json
root = Path(__file__).resolve().parent.parent
specs = json.loads((root/'artwork/dark/artwork.json').read_text())
print(specs)
for i,spec in enumerate(specs,1):
    foreground = Image.open(root/'artwork/source'/spec['source']).convert('RGB')
    mask = Image.open(root/'artwork/preview'/f"loading_{i:02}_mask.png").convert('L')
    if i == 2:
        # Preserve the dark beard, which automatic segmentation can mistake for background.
        ImageDraw.Draw(mask).polygon([(468, 73), (507, 73), (508, 101), (500, 113), (480, 113), (469, 101)], fill=255)
    bg = ImageOps.fit(Image.open(root/'artwork/generated'/f'bg{i:02}.png').convert('RGB'), foreground.size, Image.Resampling.LANCZOS)
    Image.composite(foreground,bg,mask).save(root/'artwork/dark'/spec['file'],optimize=True)
