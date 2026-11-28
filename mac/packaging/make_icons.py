#!/usr/bin/env python3
"""Renders the desktop app icons from packaging/app-icon.svg (copy of watchy/brand/app-icon.svg).

  pip install cairosvg pillow && python3 packaging/make_icons.py   (from mac/)

macOS: AppIcon set on Apple's grid (824 px tile in a 1024 canvas, soft shadow).
Windows: windows/runner/resources/app_icon.ico (16-256, the exe, installer and shortcuts).
Linux: packaging/icons/<size>.png full-size tiles for the hicolor theme (+ the SVG as scalable).
"""
import io
from pathlib import Path
import cairosvg
from PIL import Image, ImageFilter

SVG = Path('packaging/app-icon.svg').read_bytes()


def tile(px):
    """The logo tile at px×px, rendered at 4x and scaled down so small sizes stay crisp."""
    big = Image.open(io.BytesIO(cairosvg.svg2png(bytestring=SVG, output_width=px * 4, output_height=px * 4))).convert('RGBA')
    return big.resize((px, px), Image.LANCZOS)


def mac_icon(px):
    canvas = Image.new('RGBA', (px, px), (0, 0, 0, 0))
    t = round(px * 824 / 1024)
    off = (px - t) // 2
    shadow = Image.new('RGBA', (px, px), (0, 0, 0, 0))
    mask = tile(t).getchannel('A')
    shadow.paste(Image.new('RGBA', (t, t), (0, 0, 0, 90)), (off, off + round(px * 10 / 1024)), mask)
    canvas = Image.alpha_composite(canvas, shadow.filter(ImageFilter.GaussianBlur(px * 10 / 1024)))
    canvas.alpha_composite(tile(t), (off, off))
    return canvas


mac = Path('macos/Runner/Assets.xcassets/AppIcon.appiconset')
for s in [16, 32, 64, 128, 256, 512, 1024]:
    mac_icon(s).save(mac / f'app_icon_{s}.png', optimize=True)

sizes = [16, 20, 24, 32, 40, 48, 64, 256]
tile(256).save('windows/runner/resources/app_icon.ico', sizes=[(s, s) for s in sizes])

out = Path('packaging/icons')
out.mkdir(exist_ok=True)
for s in [16, 24, 32, 48, 64, 128, 256, 512]:
    tile(s).save(out / f'{s}.png', optimize=True)
print('done')
