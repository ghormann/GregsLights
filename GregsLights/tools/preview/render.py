#!/usr/bin/env python3
"""Turn preview frames (<out>.raw + <out>.txt) into <out>.gif at real speed.

Needs Pillow and numpy. Usage: render.py OUT [--scale N] [--sheet COLS]
--sheet also writes <out>_sheet.png with every frame numbered, for
checking a move frame by frame.
"""
import argparse
import numpy as np
from PIL import Image, ImageDraw

# Matches preview.cpp: yard width and height in inches
W = 47 * 2 + 24 * 4 + 96 * 2
H = 48 * 2 + 16  # Splash grids (96") are an inch taller than the snowmen


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("out")
    ap.add_argument("--scale", type=int, default=3)
    ap.add_argument("--sheet", type=int, default=0, metavar="COLS")
    args = ap.parse_args()

    frames = np.fromfile(args.out + ".raw", dtype=np.uint8).reshape(-1, H, W, 3)
    waits = [int(line.split()[0]) for line in open(args.out + ".txt")]
    size = (W * args.scale, H * args.scale)
    images = [Image.fromarray(f).resize(size, Image.NEAREST) for f in frames]

    # GIF frames can't be shorter than 20ms; shorter ones play a bit slow
    durations = [max(20, us // 1000) for us in waits]
    images[0].save(args.out + ".gif", save_all=True, append_images=images[1:],
                   duration=durations, loop=0)
    print(f"{args.out}.gif: {len(images)} frames, {sum(waits) / 1e6:.1f}s")

    if args.sheet:
        cols = args.sheet
        rows = (len(images) + cols - 1) // cols
        sheet = Image.new("RGB", (cols * (size[0] + 4), rows * (size[1] + 4)), (90, 90, 90))
        for i, im in enumerate(images):
            tile = im.copy()
            ImageDraw.Draw(tile).text((3, 2), str(i), fill=(255, 255, 0))
            sheet.paste(tile, ((i % cols) * (size[0] + 4), (i // cols) * (size[1] + 4)))
        sheet.save(args.out + "_sheet.png")
        print(f"{args.out}_sheet.png")


if __name__ == "__main__":
    main()
