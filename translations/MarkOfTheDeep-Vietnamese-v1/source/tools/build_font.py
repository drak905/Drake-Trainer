"""Add the missing Vietnamese precomposed letters to Cardo (runtime TTF in a .ufont wrapper).
.ufont = i32 size + ttf + i32 0.  Glyphs are composites: base glyph + combining mark glyphs already in Cardo."""
import io, struct, sys, unicodedata
from fontTools.ttLib import TTFont
from fontTools.pens.ttGlyphPen import TTGlyphPen
from fontTools.pens.boundsPen import BoundsPen

SRC = r"E:\002.Github\043.ReverseEngine\artifacts\motd\vi\ex_font\MarkOfTheDeep\Content\__Project\Art\Widgets\HUD\Textures\_FONT\%s.ufont"
OUT = r"E:\002.Github\043.ReverseEngine\artifacts\motd\vi\pak\MarkOfTheDeep\Content\__Project\Art\Widgets\HUD\Textures\_FONT\%s.ufont"

VI = "ĂÂÊÔƠƯĐăâêôơưđÀÁẢÃẠàáảãạẰẮẲẴẶằắẳẵặẦẤẨẪẬầấẩẫậÈÉẺẼẸèéẻẽẹỀẾỂỄỆềếểễệÌÍỈĨỊìíỉĩịÒÓỎÕỌòóỏõọỒỐỔỖỘồốổỗộỜỚỞỠỢờớởỡợÙÚỦŨỤùúủũụỪỨỬỮỰừứửữựỲÝỶỸỴỳýỷỹỵ"
TONES = {0x300, 0x301, 0x303, 0x309, 0x323}
LOWX = 943  # x-height of Cardo (glyph 'a' top), the height the marks were designed for


def bounds(gs, name):
    bp = BoundsPen(gs)
    gs[name].draw(bp)
    return bp.bounds


def build(face, extra_chars=""):
    t = TTFont(io.BytesIO(open(SRC % face, "rb").read()[4:]))
    cm = t.getBestCmap()
    gs = t.getGlyphSet()
    glyf, hmtx, order = t["glyf"], t["hmtx"], t.getGlyphOrder()
    added = []

    def glyph_for(ch):
        """name of a glyph for ch, composing it when missing"""
        cp = ord(ch)
        if cp in cm:
            return cm[cp]
        d = unicodedata.normalize("NFD", ch)
        base_ch, marks = d[0], d[1:]
        # peel the last mark; the rest is the base (may itself be composed, e.g. o + horn)
        mark = marks[-1]
        rest = unicodedata.normalize("NFC", base_ch + marks[:-1])
        if len(rest) != 1 and len(marks) > 1:
            raise SystemExit("cannot split %r" % ch)
        base = glyph_for(rest)
        mname = cm[ord(mark)]
        bb = bounds(gs, base)
        mb = bounds(gs, mname)
        if bb is None:
            raise SystemExit("empty base for %r" % ch)
        top = bb[3]
        stacked = top > 1100  # base already carries a circumflex/breve/horn-top accent
        if ord(mark) == 0x31B:  # horn: attach at the top right of the letter
            dx = bb[2] - mb[2] - 20
            dy = top - 1000 if top > 1000 else (top - 943 + 40)
        elif ord(mark) == 0x323:  # dot below
            dx = (bb[0] + bb[2]) // 2 - (mb[0] + mb[2]) // 2
            dy = 0
        else:
            cx = (bb[0] + bb[2]) // 2 - (mb[0] + mb[2]) // 2
            dy = max(0, top - LOWX)
            dx = cx
            if stacked and ord(mark) in (0x300, 0x301):
                dy = max(0, top - LOWX - 330)
                dx = cx + (230 if ord(mark) == 0x301 else -230)
            elif stacked:
                dy = max(0, top - LOWX - 80)
            if top < 1100 and ord(mark) in (0x309, 0x303) and base.startswith("uni01"):
                pass
        pen = TTGlyphPen(gs)
        pen.addComponent(base, (1, 0, 0, 1, 0, 0))
        pen.addComponent(mname, (1, 0, 0, 1, dx, dy))
        name = "uni%04X" % cp
        glyf[name] = pen.glyph()
        hmtx[name] = (hmtx[base][0], 0)
        cm[cp] = name
        for sub in t["cmap"].tables:
            if sub.isUnicode():
                sub.cmap[cp] = name
        added.append(ch)
        gs_refresh()
        return name

    def gs_refresh():
        nonlocal gs
        t.setGlyphOrder(order)
        gs = t.getGlyphSet()

    for ch in VI + extra_chars:
        glyph_for(ch)
    t.setGlyphOrder(order)
    for k in ("DSIG", "FFTM"):
        if k in t:
            del t[k]
    for rec in t["name"].names:  # renamed copy (OFL reserved-name safety)
        if rec.nameID in (1, 4, 16):
            rec.string = str(rec).replace("Cardo", "Cardo VI")
        elif rec.nameID in (3, 6):
            rec.string = str(rec).replace("Cardo", "CardoVI")
    t["maxp"].numGlyphs = len(order)
    buf = io.BytesIO()
    t.save(buf)
    return buf.getvalue(), added


if __name__ == "__main__":
    import os
    extra = open(sys.argv[1], encoding="utf-8").read() if len(sys.argv) > 1 else ""
    for face in ("Cardo-Bold", "Cardo-Regular"):
        data, added = build(face, extra)
        os.makedirs(os.path.dirname(OUT % face), exist_ok=True)
        open(OUT % face, "wb").write(struct.pack("<i", len(data)) + data + b"\0\0\0\0")
        open(os.path.join(os.path.dirname(OUT % face), face + ".ttf.test"), "wb").write(data)
        print(face, "added", len(added), "".join(added), len(data))
