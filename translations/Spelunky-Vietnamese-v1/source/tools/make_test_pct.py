import sys
from pct import *
recs, _, _ = parse(open(rf'{LOC}\italian.pct', 'rb').read(), 'latin-1')
ov = {
 'IDS_TITLEGUIDE': 'Nhấn @A để bắt đầu. Ặ ế ơ ư đ',
 'IDS_MAINMENU_PLAYGAME': 'Chơi Ặ ế ơ ư',
 'IDS_MAINMENU_ADVENTURE': 'Phiêu lưu',
 'IDS_MAINMENU_DEATHMATCH': 'Đấu sinh tử',
 'IDS_MAINMENU_HELPANDOPTIONS': 'Trợ giúp & Tùy chọn',
 'IDS_SETTINGS_LANGUAGE': 'Ngôn ngữ Tiếng Việt',
 'IDS_INTRO1_1': 'Khi mặt trời cháy rực trên cao, ạ ả ấ ầ ẩ ẫ ậ ắ ằ ẳ ẵ ặ',
 'IDS_INTRO1_2': 'Với sa mạc trải dài sau lưng, ẹ ẻ ẽ ế ề ể ễ ệ ỉ ị ĩ',
}
n = 0
for r in recs:
    if r['key'] in ov: r['text'] = ov[r['key']]; n += 1
print('overrides', n)
open(sys.argv[1], 'wb').write(write(recs, '', 'utf-8'))
