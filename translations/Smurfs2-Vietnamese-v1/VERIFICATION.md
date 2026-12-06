# Verification Report - Smurfs2-Vietnamese-v1

- **Target build**: GOG `1.03.01` (`buildId=56997659418857909`, UE `4.27.2`)
- **Override pak**: `pakchunk99-WindowsNoEditor_P.pak` (287,255 bytes, V11 Zlib, mount `../../../`, 3 entries)
  - `SM2/Content/Localization/Game/en/Game.locres`
  - `SM2/Content/SM2/Art/UI/Fonts/SMURFS-CHEWY.ufont`
  - `SM2/Content/SM2/Placeholders/UI/Font/FredokaOne-Regular.ufont`

## 1. Automated Text & Font Checks
- `check_chunk.py` across all 14 chunks (`c00`–`c13`): `2,397 / 2,397` unique strings checked, `0` parity/placeholder/markup/control errors.
- `assemble.py` round-trip verification: `2,764 / 2,764` `.locres` keys matched source CityHash64 key/namespace hashes identically; `Langs/EN` mapped to `"Tiếng Việt"`.
- `fontTools` coverage test on `BeVietnamPro-Bold.ttf` (raw TTF at offset 0 for UE 4.27): `527` glyphs, `0` missing characters across all ASCII and Vietnamese precomposed characters.

## 2. Live Runtime Coexistence Screenshots (`PrintWindow`)
Verified running inside `E:\GOGGalaxy\The Smurfs 2 - The Prisoner of the Green Stone` alongside `SM2_Trainer v1.0.0`:
- `vi_title.png`: Start screen (`"Nhấn [Space] để Xì Trum!"`, build `1.03.01`).
- `vi_main_menu.png`: Main Menu (`"Chơi Mới"`, `"Tải"`, `"Options"`, `"Đội Ngũ Thực Hiện"`, `"Thoát"`).
- `vi_options.png`: Save slot picker (`"Chọn Tệp Lưu"`, `"Ô lưu 1"`, `"Ô Trống"`).
- `vi_options_menu.png` & `vi_lang_menu.png`: Settings (`"Trợ Năng"`, `"Ngôn Ngữ"`, `"Điều Khiển"`, `"Hình Ảnh"`, `"Mặc Định"`, `"Đặt lại"`, `"Ngôn ngữ lồng tiếng"`, `"Phụ đề"`).
- `live_gameplay_coexist.png`: Loading card (`"Trái Tim Khu Rừng"`, lore paragraph in full Vietnamese).
- `live_3d_coexist.png` & `live_3d_coexist_fixed.png`: Playable 3D forest map (`L_01_Forest_Master`) with `"Nhiệm Vụ"`, `"Có nâng cấp mới"`, and cutscene dialogue `"Tí Khéo Tay: Alô, Tí Bão Tố à? Cậu nghe thấy bọn tớ nói không?"` rendering sharp Vietnamese diacritics.
- **Unlocalized items seen**: Blueprint labels `"Options"` and `"Return"` are not loaded from `Game.locres` and stayed in English. Upgrade shops, Codex screens, and later chapters were not opened live.

## 3. Portable Installer & Sandbox Matrix
Verified in clean sandbox coexistence test across both install orders (`0` leftover files, vanilla hashes unchanged).
