# Berserk Boy - Vietnamese language pack v1 / Bản dịch tiếng Việt v1

Game: Berserk Boy (GOG, build 1.0.6, `BERSERK BOY.exe`, GameMaker). Tested on that build only.
Game: Berserk Boy (GOG, bản 1.0.6, `BERSERK BOY.exe`, GameMaker). Chỉ thử trên bản này.

---

## English

### What it does
- Adds a full Vietnamese translation (about 1,450 texts: menus, options, shop, tutorials, dialogue, credits).
- Vietnamese **replaces the Simplified Chinese slot**. The game has no free language slot and its language list is built into the exe. While the pack is installed, Simplified Chinese is not available. **Uninstall brings it back.**
- New Vietnamese fonts are baked into the game (all Vietnamese letters and tone marks).
- Voice lines stay as they are. Text that is drawn inside pictures (logo, some signs) stays English.

### Install
1. Close the game (and GOG Galaxy if it is updating the game).
2. Unzip this folder anywhere.
3. Double-click `Install.bat`. It finds the game by itself (GOG registry, or common folders). If it cannot, run it from a command window: `Install.bat -GameDir "D:\Games\Berserk Boy"`.
4. Start the game: **Options > LANGUAGE >** the last entry, **"Tiếng Việt"**. The choice is saved.

The installer checks every file by SHA-256 before it changes anything. It refuses to run when the game is a different build, when a file was changed by another mod, or when the game is running. It changes four files in the game folder and nothing else:

| File | What |
|---|---|
| `data.win` | patched with a small delta (font tables and texture entries only; 1 GB file, needs about 1.3 GB free space while patching) |
| `loc_all.csv` | text table (the Simplified Chinese column now holds Vietnamese) |
| `tg_text_ch_0.yytex`, `tg_text_ch_1.yytex` | the font pictures of that slot |

Originals of the three small files are kept in `VietnamesePatch_backup` inside the game folder. `data.win` is restored with a second delta.

### Uninstall
Double-click `Uninstall.bat`. The four original files come back (hash checked). Simplified Chinese works again. If you deleted `VietnamesePatch_backup`, use GOG Galaxy "Verify / Repair" instead.

### Works with the trainer
This pack and the Berserk Boy trainer touch different files (the trainer only adds a proxy DLL and does not change `data.win`). Install and uninstall them in any order.

### Notes and limits
- GOG Galaxy "Verify / Repair" or a game update restores the original files. Run `Install.bat` again.
- Translation was made by AI agents against a glossary and checked by a program (markup tags, numbers, spaces and letters), with no human proofreading yet. Names such as Kei, Genos, Dizzie, Fiore, Berserk, Flame Drill, Ice Kunai, Soaring Wind stay in English.
- Vietnamese is longer than English. The game cuts the Simplified Chinese slot letter by letter (it can split a word in two), so the pack puts line breaks into the long texts at word edges. Very small boxes (shop, tutorial pop-ups) were not all checked and may still look tight.
- Credits: texts translated for this pack. Fonts (SIL Open Font License 1.1, texts in `licenses`): **Noto Sans** (The Noto Project Authors), **Saira Semi Condensed** (The Saira Project Authors), **Chakra Petch** (The Chakra Petch Project Authors). They are drawn into the game's font pictures.
- This is a fan-made, unofficial pack. It contains no game files except small changes (a delta) to the files above. You need your own copy of the game.

---

## Tiếng Việt

### Gói này làm gì
- Thêm bản dịch tiếng Việt đầy đủ (khoảng 1.450 đoạn: menu, tùy chọn, cửa hàng, hướng dẫn, hội thoại, credit).
- Tiếng Việt **thay vào chỗ của Tiếng Trung giản thể**. Game không có chỗ trống cho ngôn ngữ mới, danh sách ngôn ngữ nằm trong file exe. Khi cài gói này sẽ không còn Tiếng Trung giản thể. **Gỡ cài đặt là có lại.**
- Font tiếng Việt mới được nhúng vào game (đủ chữ cái và dấu).
- Giọng nói giữ nguyên. Chữ nằm trong hình (logo, vài bảng hiệu) vẫn là tiếng Anh.

### Cài đặt
1. Tắt game (và GOG Galaxy nếu nó đang cập nhật game).
2. Giải nén thư mục này ở đâu cũng được.
3. Bấm đúp `Install.bat`. Nó tự tìm thư mục game (registry GOG hoặc các thư mục thường gặp). Nếu không tìm thấy, chạy trong cửa sổ lệnh: `Install.bat -GameDir "D:\Games\Berserk Boy"`.
4. Vào game: **Options > LANGUAGE >** mục cuối cùng, **"Tiếng Việt"**. Lựa chọn được lưu lại.

Trình cài đặt kiểm tra SHA-256 từng file trước khi sửa. Nó từ chối chạy nếu game là bản khác, nếu file đã bị mod khác sửa, hoặc nếu game đang chạy. Nó chỉ sửa bốn file trong thư mục game:

| File | Nội dung |
|---|---|
| `data.win` | vá bằng một delta nhỏ (chỉ bảng font và mục texture; file 1 GB, cần trống khoảng 1,3 GB khi vá) |
| `loc_all.csv` | bảng chữ (cột Tiếng Trung giản thể giờ chứa tiếng Việt) |
| `tg_text_ch_0.yytex`, `tg_text_ch_1.yytex` | ảnh font của ngôn ngữ đó |

Bản gốc của ba file nhỏ được giữ trong `VietnamesePatch_backup` ngay trong thư mục game. `data.win` được khôi phục bằng delta thứ hai.

### Gỡ cài đặt
Bấm đúp `Uninstall.bat`. Bốn file gốc trở lại (có kiểm tra hash). Tiếng Trung giản thể dùng lại được. Nếu bạn đã xóa `VietnamesePatch_backup`, hãy dùng "Verify / Repair" của GOG Galaxy.

### Dùng chung với trainer
Gói này và trainer của Berserk Boy sửa các file khác nhau (trainer chỉ thêm một DLL proxy, không sửa `data.win`). Cài và gỡ theo thứ tự nào cũng được.

### Lưu ý
- "Verify / Repair" của GOG Galaxy hoặc bản cập nhật game sẽ khôi phục file gốc. Chạy lại `Install.bat`.
- Bản dịch do các tác tử AI làm theo bảng thuật ngữ và được chương trình kiểm tra (thẻ định dạng, số, khoảng trắng, chữ cái), chưa có người đọc soát. Tên riêng như Kei, Genos, Dizzie, Fiore, Berserk, Flame Drill, Ice Kunai, Soaring Wind giữ nguyên.
- Tiếng Việt dài hơn tiếng Anh. Game ngắt chữ của ô Tiếng Trung giản thể theo từng ký tự (có thể cắt đôi một từ), nên gói này tự chèn dấu xuống dòng ở các đoạn dài, đúng chỗ giữa các từ. Các khung rất nhỏ (cửa hàng, bảng hướng dẫn) chưa kiểm tra hết, có thể còn hơi chật.
- Ghi công: font theo giấy phép SIL Open Font License 1.1 (văn bản trong thư mục `licenses`): **Noto Sans**, **Saira Semi Condensed**, **Chakra Petch**.
- Đây là gói của người hâm mộ, không chính thức. Gói không chứa file game nào ngoài các thay đổi nhỏ (delta). Bạn cần có bản game của riêng mình.
