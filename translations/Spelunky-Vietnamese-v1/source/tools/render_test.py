import sys, re, struct, numpy as np
from PIL import Image
import texture2ddecoder as t2d
D = sys.argv[1]
TEXTS = ['Tiếng Việt: Ặ Ế Ơ Ư Đ đ',
         'ạ ả ấ ầ ẩ ẫ ậ ắ ằ ẳ ẵ ặ ẹ ẻ ẽ ế ề ể ễ ệ ỉ ị ĩ',
         'ọ ỏ ố ồ ổ ỗ ộ ớ ờ ở ỡ ợ ụ ủ ứ ừ ử ữ ự ỳ ỵ ỷ ỹ',
         'Ạ Ả Ấ Ầ Ẩ Ẫ Ậ Ắ Ằ Ẳ Ẵ Ặ Ẹ Ẻ Ẽ Ế Ề Ể Ễ Ệ Ỉ Ị Ĩ',
         'Ọ Ỏ Ố Ồ Ổ Ỗ Ộ Ớ Ờ Ở Ỡ Ợ Ụ Ủ Ứ Ừ Ử Ữ Ự Ỳ Ỵ Ỷ Ỹ',
         'Bắt đầu chơi. Cửa hàng của Ahkmed: Bom và dây thừng']
rows = []
for n in ['fontmain', 'fonthud', 'fontkid']:
    raw = open(rf'{D}\{n}.fnt', 'rb').read().decode('latin-1').split('\r\n')
    ch = {}
    H = None; lh = 48
    for l in raw:
        if l.startswith('char id'):
            d = {k: int(v) for k, v in re.findall(r'(\w+)=(-?\d+)', l)}; ch[d['id']] = d
        if l.startswith('common'):
            H = int(re.search(r'scaleH=(\d+)', l).group(1)); lh = int(re.search(r'lineHeight=(\d+)', l).group(1)); base = int(re.search(r'base=(\d+)', l).group(1))
    dds = open(rf'{D}\{n}_0.dds', 'rb').read()
    h, w = struct.unpack('<II', dds[12:20])
    assert h == H, (h, H)
    dec = t2d.decode_bc1(dds[128:], w, h)
    sheet = np.array(Image.frombytes('RGBA', (w, h), dec, 'raw', 'BGRA').convert('L'))
    for t in TEXTS:
        W = 1500
        canvas = np.zeros((lh + 60, W), np.uint8)
        x = 10
        for c in t:
            g = ch.get(ord(c))
            if not g: x += 14; continue
            spr = sheet[g['y']:g['y'] + g['height'], g['x']:g['x'] + g['width']]
            yy = 30 + g['yoffset']; xx = x + g['xoffset']
            if yy < 0: print('neg', c); continue
            region = canvas[yy:yy + spr.shape[0], xx:xx + spr.shape[1]]
            canvas[yy:yy + spr.shape[0], xx:xx + spr.shape[1]] = np.maximum(region, spr)
            x += g['xadvance']
        rows.append(canvas[:, :min(W, x + 20)] if False else canvas[:, :1100])
Image.fromarray(np.vstack(rows)).save(rf'{D}\render.png')
print(np.vstack(rows).shape)

