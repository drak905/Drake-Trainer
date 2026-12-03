# Cris Tales — Vietnamese Localization Guide

## 1. Core Principles
- Preserve **all** rich-text tags (`<i>...</i>`, `<b>...</b>`, `<color=...>...</color>`, `<size=...>`, `<sprite ...>`) **verbatim** — same tags, same nesting.
- Preserve **all** format placeholders (`{0}`, `{1}`, etc.) and Articy runtime variables (`[StolenItemName]`, `[StolenQuantity]`, `[ItemName]`, etc.) **verbatim** — never translate or rename inside `[...]` or `{...}`.
- Preserve leading/trailing whitespace and intentional `\n` line breaks unless natural Vietnamese phrasing requires minor line wrapping balance.
- Never invent or alter keys; keep each `id` exact.

## 2. Proper Nouns & Character Voices
Keep character and main city proper names in original form (consistent across all dialogue, items, skills, quests, and subtitles):
- **Protagonists & Allies**: Crisbell, Matias (chú ếch đồng hành, giọng lanh lợi, hài hước), Cristopher (hiệp sĩ khiên, lịch thiệp, chính trực), Willhelm (Pháp sư Thời gian trẻ nhưng từng trải, xưng hô điềm đạm), Zas, JKR-721 (robot), Kari Hudo, Adri, Wilhelm / Ardo / Nasar / Paulina / Enzo / Rhallus / Time Empress (Nữ Hoàng Thời Gian / Time Empress — dịch danh xưng *Nữ Hoàng Thời Gian* khi là chức danh/câu thoại, giữ tên riêng khi là speaker tag hoặc viết hoa tên riêng nếu ngữ cảnh là tên nhân vật).
- **Regions & Locations**:
  - Narim -> Narim
  - St. Clarity -> St. Clarity
  - Neva Tulira -> Neva Tulira
  - Cinder -> Cinder
  - Crystallis -> Crystallis
  - Rena / Ceniza Ruins / Mt. Thysia / Rainbow Lake / Salt Mines / Evergreen Forest -> giữ tên địa danh hoặc Việt hóa mô tả tự nhiên (*Hồ Cầu Vồng*, *Mỏ Muối*, *Rừng Thường Xanh*, *Tàn Tích Ceniza*, *Núi Thysia*, *Nhà Thờ Pha Lê / Đại Thánh Đường*).
- **Pronoun Consistency**:
  - Crisbell: *cháu / con* với người lớn, *tôi / mình / tớ* với bạn đồng hành, *tôi / ngươi* với kẻ thù.
  - Matias: *tôi / tớ / anh bạn*, xưng hô tinh nghịch, dí dỏm với Crisbell & đồng đội.
  - Cristopher: *tôi / anh*, trang trọng với Crisbell, quyết đoán trong chiến đấu.
  - Willhelm: điềm tĩnh, hơi cổ điển (*ta / tôi / cô bé*).
  - JKR-721: mạch lạc, hơi máy móc (*Tôi / Đơn vị / Đã xác nhận*).

## 3. Core RPG & Mechanics Glossary
| English | Vietnamese |
| :--- | :--- |
| Time Mage | Pháp Sư Thời Gian |
| Time Crystal | Pha Lê Thời Gian |
| Past / Present / Future | Quá Khứ / Hiện Tại / Tương Lai |
| Time Hop | Bước Nhảy Thời Gian |
| Regress / Time Regression | Đảo Ngược Thời Gian |
| Syncro / Synchro | Đồng Bộ (Syncro) |
| Attack / Defend / Parry | Tấn Công / Phòng Thủ / Đỡ Đòn |
| Skill / Spell / Item | Kỹ Năng / Phép Thuật / Vật Phẩm |
| Flee / Escape | Bỏ Chạy |
| Scan / Analyze | Quét / Phân Tích |
| Critical / Excellent / Good | Chí Mạng / Hoàn Hảo / Tốt |
| HP / MP / SP / EXP | HP / MP / SP / EXP |
| Marbles (Currency) | Ngọc Bi (Marbles) hoặc Xu/Tiền tùy ngữ cảnh (*Ngọc Bi* / *Marbles*) |
| Keychain / Equipment | Móc Khóa / Trang Bị |
| Poison / Burn / Bleed / Stun / Mute / Charm / Slow / Haste | Trúng Độc / Bỏng / Chảy Máu / Choáng / Câm Lặng / Mê Hoặc / Làm Chậm / Tăng Tốc |
| Weakness / Resistance / Immunity / Absorb | Điểm Yếu / Kháng / Miễn Nhiễm / Hấp Thụ |
| Save / Load / Continue / New Game / Options / Quit | Lưu Game / Tải Game / Tiếp Tục / Chơi Mới / Tùy Chọn / Thoát |
