# Neon Abyss - Vietnamese language pack v1

Adds **TIẾNG VIỆT** to the game's language list. No game file is edited. Made for the Epic Games build (Unity 2018.4.21).

## English

### Install
1. Close the game.
2. Double-click `Install.bat`. It finds the game through the Epic Games Launcher, then by searching your drives. If it finds nothing, drag the game folder (the one with `NeonAbyss.exe`) into the window, or onto `Install.bat`.
3. Start the game from the Epic Games Launcher as usual.

### Pick the language
Main menu > Options > Language. The last entry is **TIẾNG VIỆT**. Select it. The game remembers it, so the next start is still Vietnamese.

### Undo
Double-click `Uninstall.bat`. It removes only this plugin. If you also use the Neon Abyss trainer pack, the shared BepInEx files stay until the last plugin is removed. A game set to Vietnamese goes back to English.

### What this pack puts in the game folder
- `BepInEx\plugins\NeonAbyssVietnamese\` : `NeonAbyssVietnamese.dll` and `vi.txt` (the translation, 2631 terms).
- BepInEx 5.4.23.3 core (`winhttp.dll`, `doorstop_config.ini`, `BepInEx\core\`, `unstripped_corlib\`) only if it is not there yet. The game's own .NET and Unity files are cut down, so BepInEx needs the full copies in `unstripped_corlib\`.
- Two small text files that list what was installed: `NeonAbyssVietnamese_install_manifest.txt` and, when this pack added the core, `NeonAbyss_core_manifest.txt`.

### What stays English
- Anything the translation does not cover falls back to English.
- Hint lines written in `<...>` (for example seed hints such as `<In this seed you can jump like a Plumber>`).
- Texts that are pictures (logos, some sprite labels).
- Controller button names for DualShock 4, Joystick and Switch Pro.

### Notes
- Vietnamese letters use one font, built when the game starts from the LiberationSans font that already ships with the game (SIL Open Font License). No font file is added.
- If something looks wrong, run `Uninstall.bat` to return to the original game.

## Tiếng Việt

### Cài đặt
1. Tắt game.
2. Bấm đúp `Install.bat`. Trình cài tự tìm game qua Epic Games Launcher, rồi tìm trong các ổ đĩa. Nếu không thấy, kéo thư mục game (thư mục có `NeonAbyss.exe`) vào cửa sổ, hoặc thả lên `Install.bat`.
3. Mở game từ Epic Games Launcher như bình thường.

### Chọn ngôn ngữ
Menu chính > Options > Language. Mục cuối cùng là **TIẾNG VIỆT**. Chọn mục này. Game nhớ lựa chọn, lần sau mở vẫn là tiếng Việt.

### Gỡ cài đặt
Bấm đúp `Uninstall.bat`. Chỉ gỡ plugin này. Nếu bạn cũng dùng gói trainer của Neon Abyss, các tệp BepInEx dùng chung vẫn được giữ cho đến khi gỡ plugin cuối cùng. Game đang đặt tiếng Việt sẽ quay về tiếng Anh.

### Gói này thêm gì vào thư mục game
- `BepInEx\plugins\NeonAbyssVietnamese\` : `NeonAbyssVietnamese.dll` và `vi.txt` (bản dịch, 2631 mục).
- Lõi BepInEx 5.4.23.3 (`winhttp.dll`, `doorstop_config.ini`, `BepInEx\core\`, `unstripped_corlib\`) chỉ khi chưa có. Các tệp .NET và Unity của game đã bị cắt bớt, nên BepInEx cần bản đầy đủ trong `unstripped_corlib\`.
- Hai tệp văn bản nhỏ ghi lại những gì đã cài: `NeonAbyssVietnamese_install_manifest.txt` và, khi gói này cài lõi, `NeonAbyss_core_manifest.txt`.

### Phần vẫn là tiếng Anh
- Mục nào bản dịch chưa có sẽ hiện tiếng Anh.
- Các dòng gợi ý đặt trong `<...>` (ví dụ gợi ý về seed như `<In this seed you can jump like a Plumber>`).
- Chữ nằm trong hình ảnh (logo, một số nhãn sprite).
- Tên nút tay cầm DualShock 4, Joystick và Switch Pro.

### Ghi chú
- Chữ Việt dùng một phông duy nhất, tạo khi game khởi động từ phông LiberationSans có sẵn trong game (giấy phép SIL Open Font License). Không thêm tệp phông nào.
- Nếu có lỗi hiển thị, chạy `Uninstall.bat` để quay lại như cũ.
