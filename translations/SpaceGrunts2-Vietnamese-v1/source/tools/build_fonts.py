#!/usr/bin/env python3
"""Build the four Vietnamese-capable TTFs for the pack from Tiny5 (SIL OFL 1.1, Google Fonts).
Each output keeps the game's file name; only unitsPerEm and the line metrics differ so that one design pixel of Tiny5 is
exactly one screen pixel at the size the game asks for (FreeType size == pixels per em).
  cyrillic.ttf          game sizes 10 and 20  -> 1 px / 2 px per design pixel, line step 12 / 24
  GravityRegular5.ttf   game size 5           -> 1 px per design pixel, line step 7
  GravityBold8.ttf      game sizes 8 and 16   -> 1 px / 2 px per design pixel (bold instance), line step 9 / 18
  piXelize.ttf          not loaded by the game (credits only): same as Gravity regular scale, shipped for completeness
usage: build_fonts.py <Tiny5-var.ttf> <outdir> [wght_bold]"""
import sys, os
from fontTools.ttLib import TTFont
from fontTools.varLib import instancer
from fontTools import subset

src, outdir = sys.argv[1], sys.argv[2]
bold_w = int(sys.argv[3]) if len(sys.argv) > 3 else 700
os.makedirs(outdir, exist_ok=True)

def unicodes():
    u = set(range(0x20, 0x250)) | set(range(0x1E00, 0x1F00))
    u |= {0x2013, 0x2014, 0x2018, 0x2019, 0x201C, 0x201D, 0x2022, 0x2026, 0x00A0}
    return sorted(u)

def instance(wght):
    f = TTFont(src)
    f = instancer.instantiateVariableFont(f, {'wght': wght, 'wdth': 100, 'ROND': 0, 'BLED': 0, 'JITT': 0}, inplace=False)
    opts = subset.Options()
    opts.layout_features = ['*']
    opts.notdef_outline = True
    opts.name_IDs = ['*']
    opts.hinting = False
    sub = subset.Subsetter(opts)
    sub.populate(unicodes=unicodes())
    sub.subset(f)
    return f

def finish(f, upem_px, asc_px, desc_px, gap_px, name):
    px = 128  # design pixel in font units
    f['head'].unitsPerEm = px * upem_px
    hh = f['hhea']
    hh.ascent, hh.descent, hh.lineGap = asc_px * px, -desc_px * px, gap_px * px
    os2 = f['OS/2']
    os2.sTypoAscender, os2.sTypoDescender, os2.sTypoLineGap = hh.ascent, hh.descent, hh.lineGap
    os2.usWinAscent, os2.usWinDescent = hh.ascent, -hh.descent
    os2.fsSelection |= (1 << 7)  # USE_TYPO_METRICS
    # keep the advance widths and outlines exactly as designed (pixel grid)
    path = os.path.join(outdir, name)
    f.save(path)
    print('wrote', path, os.path.getsize(path), 'upem', f['head'].unitsPerEm, 'lines', asc_px + desc_px + gap_px)

reg = instance(400)
finish(reg, 10, 9, 2, 1, 'cyrillic.ttf')
reg5 = instance(400)
finish(reg5, 5, 6, 1, 0, 'GravityRegular5.ttf')
bold = instance(bold_w)
finish(bold, 8, 7, 2, 0, 'GravityBold8.ttf')
px = instance(400)
finish(px, 8, 7, 2, 0, 'piXelize.ttf')
