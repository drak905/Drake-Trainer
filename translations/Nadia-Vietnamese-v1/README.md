# Treasure of Nadia - Vietnamese pack v1 / Bản Việt hóa v1

Machine-assisted translation (AI wrote the Vietnamese, a script checked codes and names, a person did not proofread every line). Expect rough lines. 18+ adult game.

Bản dịch có máy hỗ trợ (AI dịch, script kiểm tra mã và tên riêng, chưa có người đọc soát từng dòng). Có thể còn câu gượng. Trò chơi 18+.

---

## English

### What it does
- Adds the plugin `DrakeVI.js` and a text table. At run time the plugin swaps English text for Vietnamese. **No game data file is edited**, so saves are not changed.
- Points the game font `GameFont` to `mplus-1m-regular.ttf`, which already ships with the game and has all Vietnamese letters. The old font had none.
- Adds one line to `www\js\plugins.js` (the plugin list). The Trainer pack uses the same file; both packs share `plugins-merge.ps1`, so you can install them in any order.

### Install
1. Close the game.
2. Double-click `Install.bat`. It finds the GOG copy by itself. If it does not, drag the game folder (the one with `Game.exe`) onto `Install.bat`.
3. Start the game as usual. The title menu reads "Trò chơi mới".

### Uninstall
Double-click `Uninstall.bat` (game closed). It removes the plugin, the table and its plugin line, and puts `gamefont.css` back byte for byte. English returns.

GOG Galaxy "Verify / Repair" restores `plugins.js` and `gamefont.css`. Run `Install.bat` again after a repair.

### What is translated
Menus, options, system terms, item names, hints, answer choices, message boxes and plugin text: 8,025 English words in 1,332 lines (`payload\...\vi_stage1.tsv`).

Everything else stays English: story dialogue, a few menu and shop titles, text inside pictures, voices and videos. A line that has no translation shows in English. Character names stay English.

### Seen and not seen (tested on 2026-12-06, Windows 11, GOG build 25067903)
Seen (in the real game folder, Vietnamese on screen):
- Title menu (new game, continue, options, supporter, credits).
- Options screen, every row (always dash, volume, fullscreen, low quality video, ON/OFF).
- The first question with a message box and Yes/No choices.

Not seen:
- Phone, hints, item screens, shops, crafting, the map screen, the credits, saving and loading.
- Letters and diaries that switch fonts (the plugin swaps those fonts to the game font, untested on screen).
- Long lines that may run past four rows (the box should open a second page, not checked).

### Files
`Install.bat`, `Uninstall.bat`, `install.ps1`, `uninstall.ps1`, `plugins-merge.ps1`, `FONT_LICENSE_NOTES.txt`, `SHA256SUMS.txt`, `payload\` (plugin and table).

---

## Tiếng Việt

### Gói này làm gì
- Thêm plugin `DrakeVI.js` cùng một bảng chữ. Khi chơi, plugin thay chữ Anh bằng chữ Việt. **Không sửa file dữ liệu nào của game**, nên file save không đổi.
- Đổi phông `GameFont` sang `mplus-1m-regular.ttf` (đã có sẵn trong game, đủ dấu tiếng Việt). Phông cũ không có dấu.
- Thêm một dòng vào `www\js\plugins.js`. Gói Trainer dùng chung file này, cài gói nào trước cũng được.

### Cài đặt
1. Tắt game.
2. Bấm đúp `Install.bat`. Nếu không tự tìm thấy game, kéo thư mục game (có `Game.exe`) thả lên `Install.bat`.
3. Mở game như thường. Menu đầu sẽ hiện "Trò chơi mới".

### Gỡ cài đặt
Tắt game, bấm đúp `Uninstall.bat`. Plugin, bảng chữ và dòng trong `plugins.js` bị xóa, `gamefont.css` trở về y như cũ. Game quay lại tiếng Anh.

Nếu dùng "Verify / Repair" của GOG Galaxy, hãy chạy lại `Install.bat`.

### Đã dịch phần nào
Menu, tùy chọn, thuật ngữ hệ thống, tên vật phẩm, gợi ý, lựa chọn trả lời, hộp thoại và chữ của plugin: 8,025 từ Anh trong 1,332 dòng.

Các phần còn lại giữ tiếng Anh: lời thoại cốt truyện, vài tên mục menu và cửa hàng, chữ trong ảnh, giọng nói, video. Dòng nào chưa có bản dịch sẽ hiện tiếng Anh. Tên nhân vật giữ nguyên.

### Đã thấy và chưa thấy (thử ngày 06/12/2026)
Đã thấy trên màn hình (trong thư mục game thật): menu đầu; màn Tùy chọn đủ các dòng; hộp thoại đầu tiên với lựa chọn Có/Không.

Chưa thấy: điện thoại, gợi ý, màn vật phẩm, cửa hàng, chế tạo, bản đồ, lưu/tải game; thư và nhật ký đổi phông; dòng quá dài vượt bốn hàng.

### Giấy phép phông
Xem `FONT_LICENSE_NOTES.txt`.
