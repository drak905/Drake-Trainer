# Mark of the Deep Trainer v1.0.0

In-game trainer for **Mark of the Deep** (Mad Mimic, Unreal Engine 5.6.1, Epic Games Store build). A small panel at the left of the screen shows every feature with its F-key and an ON/OFF state.
**Single-player and offline only.** The trainer does not touch the game's online (EOS) code, and it does not change any game file: it loads through the UE4SS modding layer and works in memory.

[Tiếng Việt bên dưới / Vietnamese version below](#tiếng-việt)

---

## English

### Features and keys

| Key | Feature | What it does |
|---|---|---|
| **F1** | God Mode | You take no damage and cannot die (enemies, bosses, traps, falls). The hurt animation still plays. Nothing is written to the save. |
| **F2** | Add Money | Adds 5,000 gold each press (change `money_big` in `config.lua`). |
| **F3** | Unlimited Money & Items | Keeps gold at 99,999 and abyssal ores, abyssal ingots, weapon parts and weapon chunks at 99 or more. Buying in a shop does not run you out: the value is topped up within one second. Never lowers a value you already have above the limit. |
| **F4** | Unlimited Jump | While ON, press **J** to jump. You can jump again in mid-air, as often as you press. |
| **F5** | Move Speed x2 | Doubles your walking speed. It is re-applied after every level load. Press F5 again to go back to the normal speed. |
| **F6** | Show Full Map | Opens the whole world map: every area and every connection is shown, not only the places you reached. The save is not changed. |
| **F7** | Infinite SP (Soul) | Uses the game's own SP regeneration cheat, so firearms and special attacks do not run out. |
| **F8** | Full Heal | Refills HP now. |
| **F9** | Unlock All Abilities | Unlocks every ability, every firearm and every trinket (uses the game's own cheat functions). This **is saved** with the game, so use it on purpose. |
| **F10** | Kill Nearby Enemies | Kills the enemies around you (radius 2,500 units). |
| **F11** | Hide / show panel | Collapses the panel to a small bar. |

The keys can be changed in `MarkOfTheDeep\Binaries\Win64\ue4ss\Mods\MOTD_Trainer\Scripts\config.lua`. The game itself uses A D E F M Q R S W, Space, Tab, Esc, Shift, Ctrl, 1-4 and the mouse buttons, so the trainer avoids them.

### Install (Windows)

1. Close the game.
2. Unzip the pack anywhere.
3. Double-click **`Install.bat`**. It finds your Epic Games install by itself (Epic launcher data, then the usual Epic library folders on every drive). If it cannot find it, a folder window opens: choose the game folder, the one that contains `MarkOfTheDeep.exe` (for example `D:\Epic Games\MarkoftheDeep`). You can also run `Install.bat -GameDir "D:\Epic Games\MarkoftheDeep"`.
4. Start the game and load a save. About 10 seconds later the panel appears.

What the installer does: it copies the UE4SS loader (`dwmapi.dll` and the `ue4ss` folder) **only if it is not there yet**, copies the `MOTD_Trainer` mod, adds `MOTD_Trainer : 1` to `ue4ss\Mods\mods.txt` (other mods are kept), and writes `MOTD_Trainer_install.json` with what it did. It checks every copied file by hash. It never changes the game's `.exe` or `.pak` files.

### Uninstall

Close the game and double-click **`Uninstall.bat`**. It removes only the trainer. The UE4SS loader stays when another mod, for example the Mark of the Deep Vietnamese pack, still needs it.

### Epic Games notes

- The game starts **directly** from `MarkOfTheDeep\Binaries\Win64\MarkOfTheDeep-Win64-Shipping.exe` (tested while the Epic launcher was running), and from `MarkOfTheDeep.exe` in the game folder, the file the Epic launcher starts. Both load the trainer. The game does not need the Epic launcher to be the one that starts it for the trainer to work.
- The trainer adds files next to the game but does not change any file Epic installed. Epic **Verify** / **Repair** only checks the files that belong to the game, so it leaves `dwmapi.dll`, the `ue4ss` folder, `MOTD_Trainer` and the Vietnamese pack file `pakchunk99-Windows_P.pak` alone. If a mod file ever goes missing (after a reinstall, an update or a manual clean-up), run `Install.bat` again.
- If you moved the game folder, use *Locate existing install* in the Epic launcher, then run `Install.bat` again.
- After a game update, run `Install.bat` again if the panel does not show up.
- Use it only in single player. Do not use it online.
### Good to know

- God Mode works through the game's own HP code. Cheats that change the save (F9, F3 items) stay in your save file. Make a copy of `%LOCALAPPDATA%\MarkOfTheDeep\Saved\SaveGames` first if you want to keep the old state.
- If something goes wrong, the log is `MarkOfTheDeep\Binaries\Win64\ue4ss\UE4SS.log` (search for `MOTD_Trainer`).
- UE4SS (RE-UE4SS v4.0.0, MIT-style licence) is included, see `LICENSE-UE4SS.txt`.

---

## Tiếng Việt

### Tính năng và phím

| Phím | Tính năng | Chức năng |
|---|---|---|
| **F1** | Bất tử (God Mode) | Không nhận sát thương và không thể chết (quái, trùm, bẫy, rơi). Hoạt ảnh bị thương vẫn chạy. Không ghi gì vào file lưu. |
| **F2** | Thêm tiền | Mỗi lần bấm cộng 5.000 vàng (đổi `money_big` trong `config.lua`). |
| **F3** | Tiền và vật phẩm vô hạn | Giữ vàng ở 99.999; quặng vực thẳm, thỏi vực thẳm, mảnh vũ khí, cục vũ khí từ 99 trở lên. Mua đồ ở cửa hàng không bị hết: giá trị được bù lại trong vòng 1 giây. Không bao giờ giảm giá trị bạn đang có nếu đã cao hơn mức này. |
| **F4** | Nhảy vô hạn | Khi BẬT, bấm **J** để nhảy. Có thể nhảy tiếp giữa không trung, bấm bao nhiêu lần cũng được. |
| **F5** | Tốc độ chạy x2 | Gấp đôi tốc độ đi bộ. Tự áp dụng lại sau mỗi lần tải màn chơi. Bấm F5 lần nữa để về tốc độ thường. |
| **F6** | Hiện toàn bộ bản đồ | Mở cả bản đồ thế giới: mọi khu vực và đường nối đều hiện, không chỉ nơi bạn đã đến. Không thay đổi file lưu. |
| **F7** | SP (Linh hồn) vô hạn | Dùng chính lệnh hồi SP của game, nên súng và chiêu đặc biệt không bị hết. |
| **F8** | Hồi đầy máu | Hồi đầy HP ngay. |
| **F9** | Mở khóa mọi kỹ năng | Mở khóa mọi kỹ năng, mọi loại súng và mọi trang sức (dùng hàm cheat có sẵn của game). Thay đổi này **được lưu** vào game, hãy dùng có chủ ý. |
| **F10** | Diệt quái xung quanh | Diệt quái quanh bạn (bán kính 2.500 đơn vị). |
| **F11** | Ẩn / hiện bảng | Thu bảng thành thanh nhỏ. |

Có thể đổi phím trong `MarkOfTheDeep\Binaries\Win64\ue4ss\Mods\MOTD_Trainer\Scripts\config.lua`. Game đã dùng A D E F M Q R S W, Space, Tab, Esc, Shift, Ctrl, 1-4 và chuột, nên trainer tránh các phím này.

### Cài đặt (Windows)

1. Tắt game.
2. Giải nén gói ở bất kỳ đâu.
3. Bấm đúp **`Install.bat`**. Nó tự tìm bản cài Epic Games (dữ liệu Epic launcher, rồi các thư mục thư viện Epic quen thuộc trên mọi ổ đĩa). Nếu không tìm thấy, một cửa sổ chọn thư mục sẽ mở: hãy chọn thư mục game, nơi có `MarkOfTheDeep.exe` (ví dụ `D:\Epic Games\MarkoftheDeep`). Cũng có thể chạy `Install.bat -GameDir "D:\Epic Games\MarkoftheDeep"`.
4. Mở game và tải một file lưu. Khoảng 10 giây sau bảng sẽ hiện ra.

Trình cài đặt làm gì: chép bộ nạp UE4SS (`dwmapi.dll` và thư mục `ue4ss`) **chỉ khi chưa có**, chép mod `MOTD_Trainer`, thêm dòng `MOTD_Trainer : 1` vào `ue4ss\Mods\mods.txt` (giữ nguyên các mod khác) và ghi `MOTD_Trainer_install.json` để nhớ những gì đã làm. Mọi file chép đều được kiểm tra bằng mã băm. Nó không bao giờ sửa file `.exe` hay `.pak` của game.

### Gỡ cài đặt

Tắt game và bấm đúp **`Uninstall.bat`**. Chỉ trainer bị gỡ. Bộ nạp UE4SS được giữ lại khi mod khác, ví dụ gói Việt hóa Mark of the Deep, vẫn cần nó.

### Lưu ý về Epic Games

- Game chạy **trực tiếp** từ `MarkOfTheDeep\Binaries\Win64\MarkOfTheDeep-Win64-Shipping.exe` (đã thử khi Epic launcher đang chạy) và từ `MarkOfTheDeep.exe` trong thư mục game, là file mà Epic launcher khởi động. Cả hai đều nạp trainer. Trainer không cần phải do Epic launcher mở game.
- Trainer thêm file cạnh game nhưng không sửa file nào do Epic cài. **Verify** / **Repair** của Epic chỉ kiểm tra các file thuộc về game, nên không đụng tới `dwmapi.dll`, thư mục `ue4ss`, `MOTD_Trainer` và file Việt hóa `pakchunk99-Windows_P.pak`. Nếu một file mod bị mất (sau khi cài lại, cập nhật hoặc dọn dẹp thủ công), hãy chạy lại `Install.bat`.
- Nếu bạn đã chuyển thư mục game, dùng *Locate existing install* trong Epic launcher rồi chạy lại `Install.bat`.
- Sau khi game cập nhật, nếu bảng không hiện, hãy chạy lại `Install.bat`.
- Chỉ dùng khi chơi một người. Không dùng khi chơi online.
### Cần biết

- Bất tử hoạt động qua mã HP của chính game. Các cheat thay đổi file lưu (F9, vật phẩm của F3) sẽ nằm lại trong file lưu. Hãy sao lưu `%LOCALAPPDATA%\MarkOfTheDeep\Saved\SaveGames` trước nếu muốn giữ trạng thái cũ.
- Nếu có lỗi, xem log `MarkOfTheDeep\Binaries\Win64\ue4ss\UE4SS.log` (tìm `MOTD_Trainer`).
- Gói có kèm UE4SS (RE-UE4SS v4.0.0), xem `LICENSE-UE4SS.txt`.
