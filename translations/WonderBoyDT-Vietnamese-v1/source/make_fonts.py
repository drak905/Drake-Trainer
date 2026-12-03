"""Build static Vietnamese-capable fonts from the OFL Josefin Sans variable font.
Output names avoid the Reserved Font Name 'Josefin Sans' (OFL clause 3): family 'Dragon Viet Sans'."""
import sys
from fontTools.ttLib import TTFont
from fontTools.varLib.instancer import instantiateVariableFont

here = r'E:\002.Github\043.ReverseEngine\artifacts\wbdt\vi\fonts'
game = r'E:\002.Github\043.ReverseEngine\artifacts\wbdt\run-B\bin_pc\font'

VI = ("ÀÁẠẢÃÂẦẤẬẨẪĂẰẮẶẲẴÈÉẸẺẼÊỀẾỆỂỄÌÍỊỈĨÒÓỌỎÕÔỒỐỘỔỖƠỜỚỢỞỠÙÚỤỦŨƯỪỨỰỬỮỲÝỴỶỸĐ")
VI += VI.lower()

def missing(path):
    f = TTFont(path); cm = f.getBestCmap()
    return [c for c in VI if ord(c) not in cm]

def build(wght, style, out, sx=1.0):
    vf = TTFont(here + r'\JosefinSans-VF.ttf')
    f = instantiateVariableFont(vf, {"wght": wght}, inplace=False, updateFontNames=False)
    glyf = f['glyf']; hmtx = f['hmtx']
    for gn in f.getGlyphOrder():
        g = glyf[gn]
        if g.isComposite():
            for c in g.components: c.x = round(c.x * sx)
        elif g.numberOfContours > 0:
            g.coordinates.scale((sx, 1.0))
            g.coordinates.toInt()
        adv, lsb = hmtx[gn]
        hmtx[gn] = (round(adv * sx), round(lsb * sx))
    for gn in f.getGlyphOrder():
        g = glyf[gn]
        if g.numberOfContours != 0: g.recalcBounds(glyf)
    for t in ('hdmx', 'LTSH', 'VDMX', 'HVAR', 'MVAR', 'STAT'):
        if t in f: del f[t]
    name = f['name']
    for rec in list(name.names):
        if rec.nameID in (1, 16): rec.string = 'Dragon Viet Sans'
        elif rec.nameID in (2, 17): rec.string = style
        elif rec.nameID == 4: rec.string = 'Dragon Viet Sans ' + style
        elif rec.nameID == 6: rec.string = 'DragonVietSans-' + style
        elif rec.nameID == 3: rec.string = 'DragonVietSans-' + style + ';modified from Josefin Sans (OFL)'
    f.save(out)
    return out

if __name__ == '__main__':
    for nm in ('Regular', 'SemiBold'):
        print('game JosefinSans-%s missing VI letters: %d' % (nm, len(missing(game + r'\JosefinSans-%s.ttf' % nm))))
    r = build(350, 'Regular', here + r'\DragonVietSans-Regular.ttf', 0.888)
    s = build(450, 'SemiBold', here + r'\DragonVietSans-SemiBold.ttf', 0.878)
    for p in (r, s):
        f = TTFont(p)
        print(p, 'missing', len(missing(p)), 'upem', f['head'].unitsPerEm, 'asc', f['hhea'].ascent, 'desc', f['hhea'].descent, 'gap', f['hhea'].lineGap)
    for nm in ('Regular', 'SemiBold'):
        f = TTFont(game + r'\JosefinSans-%s.ttf' % nm)
        print('orig', nm, 'upem', f['head'].unitsPerEm, 'asc', f['hhea'].ascent, 'desc', f['hhea'].descent, 'gap', f['hhea'].lineGap, 'wght', f['OS/2'].usWeightClass)
