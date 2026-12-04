# Guacamelee! 2 - Vietnamese language pack v1 / Bản Việt hóa Guacamelee! 2 v1

Game: Guacamelee! 2 (Epic Games Store build of 2023-07-07, `Game64.exe` 7,563,776 bytes).
Hash gate: the installer only touches files whose SHA-256 is exactly the one below, and keeps the originals.

| File | Original SHA-256 | Patched SHA-256 |
|---|---|---|
| `Game64.exe` | `06E0E9646B3B5F67A855EFBAE9CD1A6DA708176E4FD5EF634E7AB711258B1976` | `96BC0E618D80342DE1B84C17D01B52DAA26594DC6359869B21B45EB5224174A3` |
| `misc.dat` | `A965DEC57631CA1209874273B802ADB3F7C11E00177A2024E8751808C22D0C64` | `E7A1E8079407EFF32565CE2E4933595006FBAFA8BCF330A2129CA43ADCCF7659` |

---

## English

### What it does
- Adds **Tiếng Việt** as the 10th entry of **Options > Language**.
- Translates all game text (menus, dialogue, side quests, upgrades, trophies, tutorials, credits text) into Vietnamese.
- Adds the Vietnamese letters (ă â đ ê ô ơ ư and all tone marks) to the game's fonts.
- It reuses the game's empty "ChineseTraditional" language slot, so **no shipped language is removed**.
- No game data is deleted. Saves are never touched.

### Install
1. Close the game.
2. Extract the whole zip (keep the `tools` and `payload` folders next to the scripts).
3. Double-click **Install.bat**. It finds the game folder by itself (Epic, Steam and common folders on every drive). If it cannot, paste the folder that contains `Game64.exe`. You can also run `install.ps1 -GameDir "D:\Games\Guacamelee2"`.
4. Start the game and open **Options > Language > Tiếng Việt**. Confirm with Yes.

Launch tip: if the game freezes on the first start (a black window), start it from the Epic launcher with the launch argument `-window` (Epic Games Launcher > Settings > Guacamelee! 2 > Additional Command Line Arguments).

### Uninstall
Double-click **Uninstall.bat**. It puts back the original `Game64.exe` and `misc.dat` byte for byte (from `VietnamesePatch_backup`, or by running the reverse delta) and removes the backup folder. If the game was left on Tiếng Việt, pick another language afterwards.
Epic's **Verify** also restores the original files.

### Works with the trainer
The installer changes only `Game64.exe` and `misc.dat` (plus the folder `VietnamesePatch_backup`). Trainer files (`dinput8.dll`, `GuacTrainer.ini`) are never touched, and Uninstall.bat leaves them alone.

### Notes
- Game updates replace the two files: run Install.bat again after an update (it refuses files it does not know).
- Saves: `Documents\Guacamelee2_EGS` (with OneDrive: `OneDrive\Tài liệu\Guacamelee2_EGS`).
- Fan translation, made with machine help, not official. Mistakes are possible.
- Source and tools: folder `source` (Python 3, Pillow, numpy). `source/README_SOURCE.md` shows how to rebuild.

---

## Tiếng Việt

### Gói này làm gì
- Thêm **Tiếng Việt** vào mục thứ 10 của **Options > Language**.
- Dịch toàn bộ chữ trong game (menu, hội thoại, nhiệm vụ phụ, nâng cấp, cúp, hướng dẫn...) sang tiếng Việt.
- Thêm đủ chữ cái tiếng Việt (ă â đ ê ô ơ ư và mọi dấu thanh) vào phông chữ của game.
- Dùng lại ô ngôn ngữ trống "ChineseTraditional", nên **không mất ngôn ngữ nào** của game.
- Không xóa dữ liệu game. File lưu (save) không bị đụng tới.

### Cài đặt
1. Tắt game.
2. Giải nén cả file zip (giữ nguyên thư mục `tools` và `payload` cạnh các script).
3. Bấm đúp **Install.bat**. Script tự tìm thư mục game (Epic, Steam và các thư mục thường gặp trên mọi ổ đĩa). Nếu không tìm thấy, dán đường dẫn thư mục chứa `Game64.exe`. Có thể chạy `install.ps1 -GameDir "D:\Games\Guacamelee2"`.
4. Vào game, chọn **Options > Language > Tiếng Việt**, rồi bấm Yes để xác nhận.

Mẹo: nếu lần chạy đầu game bị treo (cửa sổ đen), hãy mở game từ Epic Launcher với tham số `-window` (Epic Games Launcher > Settings > Guacamelee! 2 > Additional Command Line Arguments).

### Gỡ cài đặt
Bấm đúp **Uninstall.bat**. Script trả `Game64.exe` và `misc.dat` về bản gốc, giống từng byte (lấy từ thư mục `VietnamesePatch_backup`, hoặc chạy bản delta ngược), rồi xóa thư mục sao lưu. Nếu game đang để Tiếng Việt, hãy chọn lại ngôn ngữ khác. Chức năng **Verify** của Epic cũng khôi phục file gốc.

### Dùng chung với trainer
Bộ cài chỉ đổi `Game64.exe` và `misc.dat` (cùng thư mục `VietnamesePatch_backup`). Các file trainer (`dinput8.dll`, `GuacTrainer.ini`) không bị đụng tới, và Uninstall.bat cũng để nguyên chúng.

### Lưu ý
- Khi game cập nhật, hai file này bị thay: chạy lại Install.bat (bộ cài từ chối file lạ).
- Nơi lưu game: `Documents\Guacamelee2_EGS` (có OneDrive: `OneDrive\Tài liệu\Guacamelee2_EGS`).
- Bản dịch của người hâm mộ, có máy hỗ trợ, không phải bản chính thức. Có thể còn lỗi.
