# Next Up Hero - Tiếng Việt (v1) / Vietnamese language pack

Thêm **Tiếng Việt** làm ngôn ngữ thứ 12 của *Next Up Hero* (1.0.5, bản Epic). Không ngôn ngữ nào bị thay thế và không file nào của game bị sửa.
Adds **Vietnamese** as the 12th language of *Next Up Hero* (1.0.5, Epic build). No existing language is replaced and no game file is edited.

## Cài đặt / Install

1. Đóng game. / Close the game.
2. Chạy `Install.bat` (không cần quyền quản trị). / Run `Install.bat` (no admin rights needed).
   Trình cài đặt tự tìm thư mục game (Epic Games); nếu không thấy, kéo thư mục game vào cửa sổ.
   The installer finds the game folder itself; if it cannot, drag the game folder into the window.
3. Mở game như bình thường. Ở màn hình chính: **TÙY CHỌN > NGÔN NGỮ (OPTIONS > LANGUAGE)**, bấm mũi tên trái/phải cho đến khi thấy **TIẾNG VIỆT**, rồi xác nhận.
   Start the game as usual. On the title screen go to OPTIONS > LANGUAGE, press left/right until **TIẾNG VIỆT** shows, then confirm. The order is ... Japanese → Tiếng Việt → English ...
4. Lựa chọn được lưu vào file save của game, lần sau game tự mở bằng tiếng Việt. / The choice is saved by the game and used on the next start.

## Gỡ cài đặt / Uninstall

Chạy `Uninstall.bat`. Nếu ngôn ngữ đang lưu là Tiếng Việt, nó được đặt lại thành English (file save được sao lưu trước vào `NuhVietnamese_backup\<ngày-giờ>` trong thư mục game).
Run `Uninstall.bat`. A saved Vietnamese language is set back to English (the save file is backed up first to `NuhVietnamese_backup\<date-time>` in the game folder).

## Có gì trong gói / What is inside

| Thành phần / Item | Chi tiết / Detail |
|---|---|
| `BepInEx\plugins\NuhVietnamese.dll` | plugin: nạp ngôn ngữ vào I2 Localization, thêm vị trí thứ 12 vào bộ chọn, đổi phông chữ / loads the language into I2, adds the 12th picker slot, swaps the font |
| `BepInEx\plugins\NuhVietnamese\vi_terms.tsv` | 1436/1436 mục dịch (toàn bộ game) / all 1436 game terms translated |
| `NuhExo2-*.ttf`, `tmp_*.bin/.txt` | phông **Exo 2** (SIL Open Font License 1.1, xem `OFL.txt`), dùng cho cả `UI.Text` và TextMeshPro, đủ 134 chữ cái tiếng Việt / one font for both text systems, all 134 Vietnamese letters |
| BepInEx 5.4.23.3 (lõi / core) | chỉ cài khi chưa có; dùng chung với gói Trainer / installed only if missing; shared with the Trainer pack |

Lõi BepInEx được ghi vào `NUH_core_manifest.txt`; gỡ cài đặt chỉ xóa lõi khi không còn plugin nào khác. / `Uninstall.bat` removes the core only when no other plugin dll is left.

## Lưu ý / Notes

- Chỉ chạy với bản game có `NextUpHero.exe` SHA256 `E17D3871...B31F301` và `Assembly-CSharp.dll` SHA256 `E8339FBC...F332DB`; bản khác bị từ chối, không có gì thay đổi. / Other builds are refused and nothing is changed.
- Tên game, tên anh hùng và tên phím giữ nguyên tiếng Anh. / Game and hero names and key names stay in English.
- Bản dịch này là bản dịch không chính thức của người hâm mộ. / Unofficial fan translation.
- Mã nguồn (plugin, công cụ dựng phông) nằm trong `source\`. / Source is in `source\`.
