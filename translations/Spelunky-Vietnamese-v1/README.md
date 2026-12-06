# Spelunky HD (GOG) - Vietnamese pack v1 / Gói tiếng Việt cho Spelunky HD (GOG)

## English

Adds a Vietnamese translation to **Spelunky HD, GOG build gog-9** (Spelunky.exe SHA-256 `F2C2D430…BE29`).
All 1,259 game texts are translated (the 26 shopkeeper names stay as they are). Pictures that contain English words (logo, some menu art) stay English.

### How it works
- Vietnamese **replaces the Italian slot** (language number 3 in the Settings row). Italian is gone while the pack is installed; the uninstaller brings it back.
- In Settings > Language the third flag (the old Italian flag) is now a **red flag with a yellow star**. Pick it to play in Vietnamese.
- The game reads its text as single bytes. The pack changes **48 bytes of Spelunky.exe** so that only the Italian/Vietnamese file is read as UTF-8 (French, German, Spanish and English are read exactly as before).
- 102 new letters (all Vietnamese letters with marks) were added to the game's three bitmap fonts. The sheets get more rows at the bottom; the old letters are unchanged.
- The pack also changes: `Data\Localization\italian.pct`, `Data\Textures\alltex.wad` (4 pictures are appended at the end, the old data is not touched), `alltex.wad.wix` (4 lines), `fontmain.fnt`, `fonthud.fnt`, `fontkid.fnt`, all backed up as `*.VANILLA`.

### Install
1. Close the game.
2. Run **Install.bat**. It finds the GOG folder by itself. If it cannot, drag the game folder onto Install.bat.
3. Start the game, open **Settings**, move to the **Language** row and choose the third flag (red, yellow star). Or set `Language:` to `2` in `Data\config.txt` (a new game creates this file).

The installer checks that your files are the GOG originals and refuses anything else. It will not run while Spelunky is open.

### Uninstall
Run **Uninstall.bat**. Italian, the exe, the fonts and the picture file are restored byte for byte.
GOG Galaxy "Verify / Repair" also removes the pack: run Install.bat again afterwards.

### Works with the Spelunky trainer pack
The pack only touches the files listed above. It never touches `dinput8.dll` or `SpelunkyTrainer.*`. Install and uninstall work in either order with the trainer pack (the trainer accepts both the original and the Vietnamese-patched `Spelunky.exe`).

### Tested / not tested
See the end of this file. Short version: tested on a scratch copy and one real-folder run (see `source\vi-report.md` in the project); not every screen was opened.

## Tiếng Việt

Gói này thêm **tiếng Việt** cho **Spelunky HD bản GOG (gog-9)**. Toàn bộ 1.259 dòng chữ trong game đã được dịch (tên 26 chủ tiệm giữ nguyên). Chữ nằm trong hình ảnh (logo, một số hình menu) vẫn là tiếng Anh.

### Cách hoạt động
- Tiếng Việt **thay chỗ tiếng Ý** (ô ngôn ngữ thứ 3 trong phần Cài đặt). Khi gỡ gói, tiếng Ý trở lại.
- Trong **Cài đặt > Ngôn ngữ**, lá cờ thứ ba (trước đây là cờ Ý) nay là **cờ đỏ sao vàng**. Chọn lá cờ này để chơi bằng tiếng Việt.
- Game đọc chữ theo từng byte. Gói sửa **48 byte của Spelunky.exe** để chỉ tệp Ý/Việt được đọc theo UTF-8 (tiếng Anh, Pháp, Đức, Tây Ban Nha đọc như cũ).
- Thêm 102 chữ cái tiếng Việt có dấu vào ba phông chữ của game. Các chữ cũ không đổi.
- Gói đổi các tệp: `Data\Localization\italian.pct`, `Data\Textures\alltex.wad` (chỉ nối thêm 4 hình ở cuối), `alltex.wad.wix`, `fontmain.fnt`, `fonthud.fnt`, `fontkid.fnt`, `Spelunky.exe`. Tất cả có bản sao lưu `*.VANILLA`.

### Cài đặt
1. Đóng game.
2. Chạy **Install.bat**. Nếu không tìm thấy thư mục game, kéo thư mục game thả lên Install.bat.
3. Vào game, mở **Cài đặt** (Settings), chọn dòng **Ngôn ngữ** và chọn lá cờ thứ ba (đỏ, sao vàng).

Trình cài đặt chỉ chạy với tệp GOG gốc và không chạy khi game đang mở.

### Gỡ cài đặt
Chạy **Uninstall.bat**. Mọi tệp trở về đúng như bản gốc. "Verify / Repair" của GOG Galaxy cũng sẽ gỡ gói này: chạy lại Install.bat sau đó.

### Dùng cùng gói Trainer
Gói này không đụng vào `dinput8.dll` và `SpelunkyTrainer.*`. Cài hoặc gỡ theo thứ tự nào cũng được.

---
## Tested / not tested - Đã thử / chưa thử

### Seen working / Đã thấy chạy tốt
- Install, reinstall, uninstall, wrong exe, wrong folder, game running, interrupted install: 22 automatic checks, all passed. Also with the trainer pack, both orders.
- Game on a scratch copy: title, main menu, Settings, character select, pickup message, journal pages, tutorial HUD title. Marks on letters draw correctly in the three fonts.
- Italian, French, German, Spanish and English files are the same bytes as before.
- One install on the real GOG folder, then one start with Vietnamese on: intro story and main menu show correct Vietnamese.

### Not seen / Chưa thấy
- Pause menu, shops, death screen, later journal pages, kid-font text, worlds after the tutorial, multiplayer screens. The text is translated and passed the script checks, but nobody looked at it on screen.
- Gamepad menus.
- Other game builds. The installer only accepts the GOG gog-9 `Spelunky.exe`.

Details, hashes and counts: `source\vi-report.md`.
