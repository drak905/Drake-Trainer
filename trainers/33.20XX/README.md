# 20XX Trainer v1.0

English first, Tiếng Việt below ("TIẾNG VIỆT").

An in-game trainer menu with F-key toggles for **20XX** (Epic Games Store, build 1.42.13, 32-bit `20XX.exe`). Single-player, offline use. It changes the running game in memory only. No game file is edited.

## What works in v1.0

| Key | Feature | What happens |
|---|---|---|
| F1 | God mode | Health is kept full. Toggle on/off. Only a living player is topped up (it does not revive you). |
| F4 | Unlimited jump | Air jumps: every Space press jumps again, also in the air. Toggle on/off. |
| F5 | Move speed x2 | Walking and running are twice as fast. Toggle on/off. |
| F3 | Unlimited energy | The power-energy bar is kept full. Toggle on/off. (Money is not covered, see below.) |
| F7 | Refill health and energy | One press: health and energy go back to full. |
| F9 | Show / hide the menu | The menu is a keyboard-only overlay (no mouse). |
| F11 | Language | Switches the menu between Tiếng Việt (default) and English. |

Keys F10 and F12 are not used.

## What is NOT in v1.0 (listed in the menu as "chưa có" / "not yet")

F2 add money, unlimited money/items (F3 is energy only), F6 show all items, F8 one-hit kill. I could not find a safe, verified way to do these in this build (the game keeps these values in places the trainer could not pin down), and I did not want to ship something untested. The keys are reserved; the menu shows them greyed out and pressing them does nothing.

"Show all items on the map": 20XX has no map screen (the pause menu has Status / Powers / Augs / Datalore only), so there is nothing to reveal.

## Scores: do not submit while the trainer is on

The game has an online leaderboard (the "submit score" screens). I did **not** find a clean place to block the upload. Instead, while any feature is on, a banner "TRAINER ON: ..." (with the names of the active features) shows at the top-left of the screen, and the menu shows a yellow line "TRAINER ON - do not submit scores while it is on." Turn the features off (F1, F3, F4, F5) and do not submit scores from a run where you used it.

## Install (about 1 minute)

1. Close the game.
2. Unzip `20XX-Trainer-v1.zip` anywhere.
3. Double-click **Install.bat**. It looks for the game folder (Epic launcher record, then a folder with `20XX.exe`). If it cannot find it, it asks for the path.
4. Start the game from Epic as usual. Press **F9** to show the menu.

What the installer does: it checks `20XX.exe` is the known build (SHA-256 `9778689D...C57D99D2`), copies `dinput8.dll` into the game folder (an existing `dinput8.dll` is saved as `dinput8.dll.pre-trainer.bak`), verifies the copy by SHA-256 and writes `t20_install.json`. It does not look at or change `data\` or `fonts\`, so it works together with the Vietnamese language pack.

Requirements: Windows 10/11, PowerShell 5.1 (built in), the Epic build 1.42.13 `20XX.exe`. With another build the trainer switches itself off and says so in `t20_trainer.log`.

## Uninstall

Double-click **Uninstall.bat**. It removes only the trainer's own files (`dinput8.dll`, `t20_install.json`, `t20_trainer.log`) and puts back the previous `dinput8.dll` if there was one. Language-pack files and backups are left alone.

## Good to know

- Speed x2 also doubles conveyor belts and knock-back, and it ignores very large single steps (more than 2 units in one frame).

- The menu text uses the game's own font `mgenplus-1c-medium.ttf` (or `SourceHanSans-Medium.ttc`), loaded at run time from the game folder. No font is included here. If neither is found, the menu falls back to English text.
- Epic "Verify" may remove `dinput8.dll`; run Install.bat again. A game update to another build disables the trainer until it is updated.
- Antivirus: the DLL is unsigned and hooks the game's graphics call, so a false alarm is possible. The source is in `source\`.
- Log: `t20_trainer.log` in the game folder shows start-up checks. Send it with a bug report.
- Not tested: the trainer on other PCs, other GPU drivers, windowed vs. full screen other than the default, Steam build.

## Build from source

`source\` has the C++ code, Dear ImGui (MIT) and MinHook (BSD-2-Clause). `pip install ziglang`, then `python source\build.py` makes `source\out\dinput8.dll` (no Visual Studio). The result is functionally the same as the shipped file but not byte-identical.

---

# TIẾNG VIỆT

Menu trainer ngay trong game, bật/tắt bằng phím F, cho **20XX** (bản Epic Games, build 1.42.13, `20XX.exe` 32-bit). Chỉ dùng khi chơi một mình, offline. Trainer chỉ sửa game đang chạy trong bộ nhớ, không sửa file nào của game.

## Đã có trong v1.0

| Phím | Tính năng | Tác dụng |
|---|---|---|
| F1 | Bất tử | Máu luôn đầy. Bật/tắt. Chỉ hồi máu khi còn sống, không hồi sinh. |
| F4 | Nhảy vô hạn | Nhảy trên không: mỗi lần bấm Space là nhảy lại, kể cả khi đang ở trên không. Bật/tắt. |
| F5 | Chạy nhanh x2 | Đi và chạy nhanh gấp đôi. Bật/tắt. |
| F3 | Năng lượng vô hạn | Thanh năng lượng chiêu luôn đầy. Bật/tắt. (Không gồm tiền, xem bên dưới.) |
| F7 | Hồi đầy máu và năng lượng | Bấm một lần: máu và năng lượng đầy lại. |
| F9 | Hiện/ẩn menu | Menu chỉ dùng bàn phím (không dùng chuột). |
| F11 | Ngôn ngữ | Đổi menu giữa Tiếng Việt (mặc định) và English. |

Không dùng F10 và F12.

## Chưa có trong v1.0 (menu ghi "chưa có")

F2 cộng tiền, tiền và vật phẩm vô hạn (F3 chỉ là năng lượng), F6 hiện mọi vật phẩm, F8 hạ gục một đòn. Chưa tìm được cách làm an toàn và đã kiểm tra trong bản game này, nên không đưa vào bản chưa thử. Các phím này được giữ chỗ; menu hiện màu xám và bấm không có tác dụng.

"Hiện mọi vật phẩm trên bản đồ": 20XX không có màn hình bản đồ (menu tạm dừng chỉ có Status / Powers / Augs / Datalore) nên không có gì để hiện.

## Điểm số: đừng gửi khi trainer đang bật

Game có bảng xếp hạng online. Chưa tìm được chỗ chặn gửi điểm một cách sạch. Thay vào đó, khi có tính năng nào đang bật, góc trên bên trái màn hình hiện dải "TRAINER ON: ..." (kèm tên tính năng đang bật) và menu hiện dòng vàng "TRAINER ĐANG BẬT - đừng gửi điểm lên bảng xếp hạng khi đang bật." Hãy tắt (F1, F3, F4, F5) và đừng gửi điểm của lượt chơi đã dùng trainer.

## Cài đặt (khoảng 1 phút)

1. Tắt game.
2. Giải nén `20XX-Trainer-v1.zip` ở đâu cũng được.
3. Bấm đúp **Install.bat**. Nó tìm thư mục game (theo Epic, rồi thư mục có `20XX.exe`). Nếu không thấy, nó hỏi đường dẫn.
4. Mở game từ Epic như bình thường. Bấm **F9** để hiện menu.

Trình cài đặt kiểm tra `20XX.exe` đúng bản đã biết (SHA-256 `9778689D...C57D99D2`), chép `dinput8.dll` vào thư mục game (nếu đã có `dinput8.dll` khác thì lưu thành `dinput8.dll.pre-trainer.bak`), kiểm tra lại bằng SHA-256 và ghi `t20_install.json`. Nó không đụng tới `data\` hay `fonts\`, nên dùng chung được với bản Việt hóa.

## Gỡ cài đặt

Bấm đúp **Uninstall.bat**. Nó chỉ xóa file của trainer (`dinput8.dll`, `t20_install.json`, `t20_trainer.log`) và trả lại `dinput8.dll` cũ nếu có. File bản Việt hóa và bản sao lưu của nó được giữ nguyên.

## Lưu ý

- Chạy nhanh x2 cũng làm băng chuyền và lực đẩy lùi nhanh gấp đôi, và bỏ qua các bước di chuyển quá lớn (hơn 2 đơn vị trong một khung hình).

- Chữ trong menu dùng font của chính game (`mgenplus-1c-medium.ttf` hoặc `SourceHanSans-Medium.ttc`), nạp khi chạy từ thư mục game. Gói này không kèm font. Nếu không có font, menu dùng tiếng Anh.
- Epic "Verify" có thể xóa `dinput8.dll`; chạy lại Install.bat. Game cập nhật lên bản khác thì trainer tự tắt.
- Phần mềm diệt virus có thể báo nhầm (DLL không ký số, có hook đồ họa). Mã nguồn nằm trong `source\`.
- Nhật ký: `t20_trainer.log` trong thư mục game. Gửi kèm khi báo lỗi.
- Chưa thử: máy khác, driver đồ họa khác, bản Steam.
