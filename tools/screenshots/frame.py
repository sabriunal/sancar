#!/usr/bin/env python3
# Sancar -- a puzzle game about atoms and molecules.
# Copyright (C) 2026 Sabri Ünal
# SPDX-License-Identifier: GPL-2.0-or-later
#
# Gives a screenshot of the window of the GTK application, which is taken
# on Broadway without its frame, the rounded corners and the soft shadow
# of a window of GNOME, 20 pixels around it, for tools/screenshots.sh.
#
# Usage: tools/screenshots/frame.py IN.png OUT.png
import sys
from PIL import Image, ImageDraw, ImageFilter
M, R = 20, 15
def frame(src, dst, alpha=56, blur=6.5, dy=2):
    win = Image.open(src).convert('RGBA')
    w, h = win.size
    W, H = w + 2 * M, h + 2 * M
    sh = Image.new('L', (W, H), 0)
    ImageDraw.Draw(sh).rounded_rectangle((M, M + dy, M + w - 1, M + h - 1 + dy), R, fill=alpha)
    sh = sh.filter(ImageFilter.GaussianBlur(blur))
    out = Image.new('RGBA', (W, H), (0, 0, 0, 0))
    out.putalpha(sh)
    mask = Image.new('L', (w, h), 0)
    ImageDraw.Draw(mask).rounded_rectangle((0, 0, w - 1, h - 1), R, fill=255)
    out.paste(win, (M, M), mask)
    out.save(dst)
    return out
if __name__ == '__main__':
    frame(sys.argv[1], sys.argv[2])
