# Wonder Boy: The Dragon's Trap - Vietnamese language pack v1

Game: Wonder Boy: The Dragon's Trap (Epic, folder `WonderBoyTheDragonsTFUa87`, `exe64\wb.exe`). Single-player use.

## English

### What it does
Adds a Vietnamese translation of all 514 text entries that the game's language files carry (menus, options, controls, hero descriptions, intro, tutorial prompts, shop and nurse chat, location names, items, trophies, ending).
The game has no spare language slot, so Vietnamese takes the place of **Swedish**: the game's language list gets an entry `tiếng việt` (last, after `polski`) instead of `svenska`.
Two font files (`DragonVietSans-Regular.ttf`, `DragonVietSans-SemiBold.ttf`, based on Josefin Sans, SIL OFL) are added to `bin_pc\font`, because the game's own Josefin Sans font has no Vietnamese tone marks.
The game exe (`wb.exe`), the saves and the trainer (`winmm.dll`) are not touched. The original Swedish file is kept as `bin_pc\strings\lang_04_sv.csv.VANILLA`.

### Install
1. Close the game.
2. Run `Install.bat`. It looks for a folder `WonderBoyTheDragonsT*` (with `exe64\wb.exe` and `.egstore`) on every drive (root, `EpicGames`, `Epic Games`, `Games`, `Program Files\Epic Games`).
   If it finds none it asks for the folder. Or run
   `powershell -ExecutionPolicy Bypass -File install.ps1 -GameDir "F:\EpicGames\WonderBoyTheDragonsTFUa87"`.
3. Start the game. Open **Options > Language** and choose **tiếng việt** (the last entry, below `polski`). The choice is saved.

The installer checks the files by hash, keeps the original Swedish file, and refuses to run while the game is open.

### Uninstall
Run `Uninstall.bat`. It restores the original Swedish file (only if the file is still this pack's file), removes the `.VANILLA` copy and the two font files. If the game was set to `tiếng việt`, choose another language in Options > Language afterwards.

### After a game update or Epic "Verify"
Epic restores the Swedish file. Run `Install.bat` again (the fonts stay). If the game build changed (`wb.exe` does not have the hash 6A23CD37... that this pack was made for; the installer warns about it), new texts of that build are not translated.

### What stays English
- The retro mode: text that comes from the original 1989 game ROM (the old-style screens, dialogue boxes and the password screen) is not in the language files.
- Words drawn inside pictures (logo, signs, some menu art).
- Names of the game, "Monster Land", "Meka Dragon" and similar names are kept as in the original. Some Vietnamese lines are longer than English; if you see text cut off or overlapping, tell us which screen.
- Not every screen was checked in a live game (see `vi-report.md` in the project if you have it).

### Check the files
`SHA256SUMS.txt` lists the hash of every file of the pack. `source\` holds the English text, the translation, the style guide and the checking scripts (not needed to install).

### Fonts and licence
`DragonVietSans-*.ttf` are modified versions of Josefin Sans (Copyright 2010 The Josefin Sans Project Authors), renamed "Dragon Viet Sans" as the SIL Open Font License requires. The licence is `DragonVietSans-OFL.txt`.
This is a fan translation. Game text and art belong to their owners (Lizardcube / Dotemu / SEGA).

## Tiếng Việt

### Gói này làm gì
Thêm bản dịch tiếng Việt của toàn bộ 514 mục chữ nằm trong các file ngôn ngữ của game (menu, tùy chọn, điều khiển, mô tả nhân vật, đoạn mở đầu, hướng dẫn, cửa hàng và y tá, tên địa điểm, vật phẩm, thành tích, đoạn kết).
Game không còn ô ngôn ngữ trống, nên tiếng Việt **thay chỗ tiếng Thụy Điển (Svenska)**: danh sách ngôn ngữ của game sẽ có mục `tiếng việt` (mục cuối, sau `polski`) thay cho `svenska`.
Hai file font (`DragonVietSans-Regular.ttf`, `DragonVietSans-SemiBold.ttf`, dựa trên Josefin Sans, giấy phép SIL OFL) được thêm vào `bin_pc\font`, vì font Josefin Sans của game không có dấu thanh tiếng Việt.
File chạy game (`wb.exe`), file lưu (save) và trainer (`winmm.dll`) không bị động tới. File tiếng Thụy Điển gốc được giữ thành `bin_pc\strings\lang_04_sv.csv.VANILLA`.

### Cài đặt
1. Tắt game.
2. Chạy `Install.bat`. Gói tự tìm thư mục `WonderBoyTheDragonsT*` (có `exe64\wb.exe` và `.egstore`) trên mọi ổ đĩa (gốc ổ, `EpicGames`, `Epic Games`, `Games`, `Program Files\Epic Games`).
   Nếu không thấy, gói sẽ hỏi đường dẫn thư mục. Hoặc chạy
   `powershell -ExecutionPolicy Bypass -File install.ps1 -GameDir "F:\EpicGames\WonderBoyTheDragonsTFUa87"`.
3. Mở game. Vào **Options > Language** và chọn **tiếng việt** (mục cuối, dưới `polski`). Lựa chọn được lưu lại.

Bộ cài kiểm tra file bằng mã hash, giữ lại file tiếng Thụy Điển gốc, và không chạy khi game đang mở.

### Gỡ cài đặt
Chạy `Uninstall.bat`. Gói trả lại file tiếng Thụy Điển gốc (chỉ khi file hiện tại vẫn là file của gói này), xóa bản `.VANILLA` và hai file font. Nếu game đang để `tiếng việt`, hãy chọn ngôn ngữ khác trong Options > Language.

### Sau khi game cập nhật hoặc Epic "Verify"
Epic sẽ trả file tiếng Thụy Điển về như cũ. Chạy lại `Install.bat` (font vẫn còn). Nếu bản game đổi (`wb.exe` không có mã hash 6A23CD37... mà gói này được làm cho; bộ cài sẽ cảnh báo), các chữ mới của bản đó chưa được dịch.

### Phần còn là tiếng Anh
- Chế độ retro: chữ lấy từ ROM game gốc 1989 (màn hình kiểu cũ, khung thoại, màn nhập mật mã) không nằm trong file ngôn ngữ nên giữ nguyên.
- Chữ vẽ trong hình (logo, biển hiệu, một số hình menu).
- Tên game, "Monster Land", "Meka Dragon" và các tên tương tự được giữ như bản gốc. Một số câu tiếng Việt dài hơn tiếng Anh; nếu thấy chữ bị cắt hoặc chồng lên nhau, hãy báo là màn hình nào.
- Chưa kiểm tra mọi màn hình trong game thật (xem `vi-report.md` của dự án nếu có).

### Kiểm tra file
`SHA256SUMS.txt` ghi mã hash của mọi file trong gói. Thư mục `source\` chứa văn bản tiếng Anh, bản dịch, hướng dẫn văn phong và các script kiểm tra (không cần để cài đặt).

### Font và giấy phép
`DragonVietSans-*.ttf` là bản chỉnh sửa của Josefin Sans (Copyright 2010 The Josefin Sans Project Authors), đổi tên thành "Dragon Viet Sans" theo yêu cầu của SIL Open Font License. Giấy phép nằm trong `DragonVietSans-OFL.txt`.
Đây là bản dịch của người hâm mộ. Chữ và hình của game thuộc về chủ sở hữu (Lizardcube / Dotemu / SEGA).
