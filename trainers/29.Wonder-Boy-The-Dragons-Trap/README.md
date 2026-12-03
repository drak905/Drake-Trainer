# Wonder Boy: The Dragon's Trap - Trainer v1.0

English first, Tiếng Việt bên dưới (phần "TIẾNG VIỆT").

An in-game trainer menu with F-key toggles for **Wonder Boy: The Dragon's Trap** (Epic Games Store, build 1.03g, DirectX 11 `wb.exe`).
For single-player, offline use. It changes the running game in memory only. No game file is edited, `wb.exe` is untouched.

## What it does

| Key | Feature | What happens |
|---|---|---|
| F10 | Trainer menu | Opens or closes the menu (mouse). Every feature below is also a checkbox or button there. |
| F3 | God mode | Hits do no damage and your life stays full. |
| F4 | Add gold | Adds the amount set in the menu (default 10000, max total 999999). |
| F5 | Unlimited gold and items | Gold stays 999999, shopping costs nothing, fireballs/potions/magic items stay at 99. |
| F6 | Unlimited jump | Press jump again in the air to jump again (works in every form). |
| F7 | Move speed x2 | The hero walks, runs and flies twice as fast. Monsters, music and the rest of the game keep normal speed. |
| F11 | Reveal all locations | Marks every location in the savegame as visited (the game's own debug cheat). |
| F12 | Get all 6 stones | Sets the savegame to have all 6 stones. |
| - | One-hit kill (menu only) | Experimental. Sets normal monsters to 1 life so one hit should kill. Bosses are not changed. |

Keys F1, F2, F9 and the game's own keys (arrows, Z, X, D, I, P, A, S) are not used by the trainer.
Toggles start switched off every time the game starts. Menu language (English / Tiếng Việt), UI size and the small "active cheats" strip are in the menu under Settings.

**About "show all items on the map":** the game has no item map. The only "map" data in the savegame is the list of visited locations, so this feature became **Reveal all locations (F11)**. I could not confirm on screen what it changes in the Gallery or elsewhere; the savegame list is set (250 of 250 locations).

## Install (about 1 minute)

1. Close the game (also check Task Manager for `wb.exe`).
2. Unzip `WonderBoyDT-Trainer-v1.zip` anywhere.
3. Double-click **Install.bat**. It looks for the game folder on every drive (a folder named `WonderBoyTheDragonsT...` that contains `exe64\wb.exe`, or the Epic launcher's record). If it cannot find it, it asks you to paste the folder path.
4. Start the game from Epic as usual. A small line "Dragon's Trap Trainer v1.0 - press F10 for the menu" shows for a few seconds.

What the installer does: copies `winmm.dll` to `<game>\exe64\`, after saving any existing file as `winmm.dll.pre-trainer.bak`. It checks the file by SHA-256 after copying and writes `wbdt_install.json` there. It also checks `wb.exe` is the known build.

Requirements: Windows 10/11 64-bit with Windows installed in `C:\Windows`, PowerShell 5.1 (built in), game version 1.03g DX11 (`wb.exe` SHA-256 `6A23CD37...FB59F94`). With another build the trainer switches itself off and says so in `exe64\wbdt_trainer.log`. It does nothing for `wb_gl.exe` (OpenGL) or another game version.

## Uninstall / undo

Double-click **Uninstall.bat**. It removes `winmm.dll` and every `wbdt_*` file, puts back the previous `winmm.dll` if there was one, and checks that the folder is back to its original state. Deleting `exe64\winmm.dll` by hand also disables the trainer.

## Good to know

- **Back up your saves** before using cheats (`Documents\Lizardcube`, and the OneDrive copy if you use OneDrive). The trainer does not write save files, but the game saves your cheated gold, stones and locations like normal progress.
- **Epic "Verify" / repair:** the launcher only knows its own files. I did not test what Verify does with the extra `winmm.dll`. If it removes it, run Install.bat again. A game update to a new build disables the trainer until it is updated.
- **Antivirus:** the DLL is not code-signed and hooks the game's graphics call, which can trigger a false positive. The source is in `source\`.
- **Other mods:** the Vietnamese language patch (`WonderBoyDT-Vietnamese`) edits different files and works together with this. `xinput1_3.dll` is not touched.
- **Speed x2** adds the hero's own step a second time, except while the hero touches a wall and for big moves (doors, knock-back, scrolling), so it can feel slightly uneven there.
- **Not tested:** one-hit kill; whether invincibility covers every kind of pit/lava/water death (the tests only covered monster hits and the ordinary levels tested); other Windows installs than `C:\Windows`.
- **Log:** `exe64\wbdt_trainer.log` shows start-up checks ("Present hooked", "ImGui initialised"). Send it with any bug report.

## Build from source

`source\` has the C++ code, Dear ImGui (MIT) and MinHook (BSD-2-Clause) sources. `pip install ziglang`, then `python source\build.py` makes `source\out\winmm.dll` (plain zig c++, no Visual Studio). `python source\build.py --debug` adds a debug channel used for testing only. The result is functionally the same as the shipped file but not byte-identical (build timestamps).
The trainer reads and writes the game's emulated Master System memory by fixed addresses of this exe build (see comments in `source\src\wbdt_game.cpp`).

Menu font: the game's own `bin_pc\font\DroidSans.ttf`, loaded at run time (no font is included in this package).

---

# TIẾNG VIỆT

Menu trainer ngay trong game, bật/tắt bằng phím F, dành cho **Wonder Boy: The Dragon's Trap** (bản Epic Games, build 1.03g, `wb.exe` DirectX 11). Chỉ dùng khi chơi một mình, offline. Trainer chỉ sửa game đang chạy trong bộ nhớ, không sửa file nào của game.

## Tính năng

| Phím | Tính năng | Tác dụng |
|---|---|---|
| F10 | Menu trainer | Mở / đóng menu (dùng chuột). Mọi tính năng bên dưới cũng có trong menu. |
| F3 | Bất tử | Bị đánh không mất máu, máu luôn đầy. |
| F4 | Cộng vàng | Cộng số vàng đặt trong menu (mặc định 10000, tối đa tổng 999999). |
| F5 | Vàng và vật phẩm vô hạn | Vàng luôn 999999, mua đồ không mất tiền, bóng lửa/thuốc/vật phẩm phép luôn 99. |
| F6 | Nhảy vô hạn | Bấm nhảy lần nữa khi đang ở trên không để nhảy tiếp (mọi dạng nhân vật). |
| F7 | Chạy nhanh x2 | Nhân vật đi, chạy, bay nhanh gấp đôi. Quái, nhạc và phần còn lại của game giữ tốc độ thường. |
| F11 | Mở toàn bộ địa điểm | Đánh dấu mọi địa điểm trong file save là đã đến (cheat debug có sẵn của game). |
| F12 | Nhận đủ 6 viên đá | Đặt file save có đủ 6 viên đá. |
| - | Hạ gục 1 đòn (chỉ trong menu) | Thử nghiệm. Quái thường chỉ còn 1 máu nên một đòn là chết. Boss không đổi. |

Trainer không dùng F1, F2, F9 và các phím của game (mũi tên, Z, X, D, I, P, A, S). Mỗi lần mở game, các tính năng đều ở trạng thái tắt. Ngôn ngữ menu (English / Tiếng Việt), cỡ giao diện nằm ở mục Cài đặt trong menu.

**Về "hiện tất cả vật phẩm trên bản đồ":** game không có bản đồ vật phẩm. Dữ liệu "bản đồ" duy nhất trong file save là danh sách địa điểm đã đến, nên tính năng này thành **Mở toàn bộ địa điểm (F11)**. Tôi chưa xác nhận được trên màn hình nó đổi gì trong Gallery hay chỗ khác; danh sách trong save đã được đặt (250/250 địa điểm).

## Cài đặt (khoảng 1 phút)

1. Tắt game (kiểm tra cả Task Manager xem còn `wb.exe` không).
2. Giải nén `WonderBoyDT-Trainer-v1.zip` ở đâu cũng được.
3. Nhấp đúp **Install.bat**. Nó tự tìm thư mục game trên mọi ổ đĩa (thư mục tên `WonderBoyTheDragonsT...` có `exe64\wb.exe`, hoặc theo bản ghi của Epic launcher). Nếu không thấy, nó hỏi bạn dán đường dẫn thư mục.
4. Mở game từ Epic như bình thường. Vài giây đầu có dòng nhỏ "Dragon's Trap Trainer v1.0 - press F10 for the menu".

Bộ cài copy `winmm.dll` vào `<thư mục game>\exe64\`, file cũ (nếu có) được lưu thành `winmm.dll.pre-trainer.bak`. Sau khi copy nó kiểm tra lại bằng SHA-256 và ghi `wbdt_install.json`. Nó cũng kiểm tra `wb.exe` có đúng bản đã biết.

Yêu cầu: Windows 10/11 64-bit cài ở `C:\Windows`, PowerShell 5.1 (có sẵn), game bản 1.03g DX11. Với bản khác, trainer tự tắt và ghi lý do vào `exe64\wbdt_trainer.log`. Không hoạt động với `wb_gl.exe` (OpenGL).

## Gỡ cài đặt

Nhấp đúp **Uninstall.bat**: xóa `winmm.dll` và mọi file `wbdt_*`, trả lại `winmm.dll` cũ nếu có, rồi kiểm tra thư mục đã về như ban đầu. Xóa tay `exe64\winmm.dll` cũng tắt trainer.

## Lưu ý

- **Hãy sao lưu save** trước khi dùng cheat (`Documents\Lizardcube`, và bản trong OneDrive nếu bạn dùng OneDrive). Trainer không ghi file save, nhưng game sẽ lưu vàng, đá, địa điểm đã cheat như tiến trình bình thường.
- **Epic "Verify" / sửa file:** launcher chỉ biết file của chính nó. Tôi chưa thử Verify xử lý `winmm.dll` thừa ra sao. Nếu nó bị xóa, chạy lại Install.bat. Game cập nhật lên build mới thì trainer tự tắt cho tới khi được cập nhật.
- **Phần mềm diệt virus:** DLL chưa được ký số và hook vào hàm vẽ của game nên có thể bị báo nhầm. Mã nguồn nằm trong `source\`.
- **Mod khác:** bản Việt hóa (`WonderBoyDT-Vietnamese`) sửa file khác nên dùng chung được. `xinput1_3.dll` không bị đụng tới.
- **Chưa kiểm tra:** hạ gục 1 đòn; bất tử có chặn mọi kiểu chết do hố/dung nham/nước hay không (chỉ thử với đòn của quái ở các màn đã chọn); Windows cài ngoài `C:\Windows`.
- **Chạy nhanh x2** cộng thêm một bước di chuyển của nhân vật, trừ khi đang chạm tường hoặc khi di chuyển lớn (cửa, bị đẩy lùi, cuộn màn hình), nên chỗ đó có thể hơi không đều.
- **Log:** `exe64\wbdt_trainer.log`. Gửi kèm khi báo lỗi.
