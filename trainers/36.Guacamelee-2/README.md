# Guacamelee! 2 - Trainer v1.0.0

In-game trainer for **Guacamelee! 2** (Epic Games Store build, 64-bit, Direct3D 11).
Tiny proxy `dinput8.dll` next to `Game64.exe`. **No game file is changed.** Remove it with `Uninstall.bat`.
Works with the plain game and with the Vietnamese language pack (it never touches `Game64.exe` or `misc.dat`).

> **Status: NOT tried in the game.** The game only runs with an Epic login code, and the owner chose to ship without it.
> Every F-key and the menu below are **not tried in the game**. What was checked without the game running a level:
> all addresses and console flags are found in the running game process (14 of 14 checks, on the vanilla exe and on the Vietnamese-pack exe),
> all 4 hooks install without a crash, and 7 unit tests drive the speed, one-hit-kill and spend detours and the three flags with fake data.
> If a key does nothing, send `GuacTrainer.log` (it lists what was found).

**Offline play only.** The trainer never calls or hooks Epic Online Services, but cheats can still unlock
achievements and post leaderboard scores. All features start **OFF**.

## Install / remove
1. Close the game. Run `Install.bat` (it finds the game folder by itself, or asks for it).
2. The installer checks the `sha256` of `Game64.exe` (vanilla Epic build `06E0E964...1976` and the Vietnamese-pack
   exe `96BC0E61...74A3` are accepted; anything else needs `-AllowUnknownExe`) and copies `dinput8.dll` + `GuacTrainer.ini`.
3. Start the game. A hint shows at the top left. Press **F12** or **Insert** for the menu (mouse works while it is open).
4. `Uninstall.bat` removes only the trainer files (`dinput8.dll`, `GuacTrainer.ini`, `GuacTrainer.log`).

## Keys (change them in `GuacTrainer.ini`)
| Key | Feature |
|---|---|
| F1 | God mode (players take no damage) |
| F2 | Infinite stamina (attacks cost nothing) |
| F3 | Add Gold (+10,000; the game caps at 99,999) |
| F4 | Unlimited money (spending is blocked, gold kept at the cap) |
| F5 | Unlimited jump (infinite air jumps) |
| F6 | Move speed x2 (F9 cycles x2 / x3 / x4) |
| F7 | Show the whole map (switching off restores the map of the current level) |
| F8 | One-hit kill (enemies that take damage die; off by default) |
| F10 | Infinite Intenso (keeps the Intenso bar full) |
| F11 | Add Platinum (+1,000; the game caps at 99,999) |
| F12 / Insert | Open / close the menu |

The keys work while the game window has the focus. The menu has a check box for every switch.
Every key above, and the menu, is **not tried in the game (owner chose to ship without Epic)**.

### About "unlimited items"
Guacamelee! 2 has no inventory, so there is nothing to make unlimited. The closest things are
**unlimited money** (shops), **infinite stamina** and **infinite Intenso**. The trainer offers those three.

## Files
`dinput8.dll` (the trainer), `GuacTrainer.ini` (keys and amounts), `GuacTrainer.log` (what the trainer found; useful for bug reports).
Every address is found at start-up from byte signatures and from the game's own console-variable names, so it keeps working on
builds that differ slightly. A feature the trainer cannot find is greyed out in the menu.

## Build from source
`source\` has the C / C++ source, MinHook and Dear ImGui. `python -m pip install ziglang==0.13.0.post1`, then `python source\build.py`.

## Known limits
* Tested only on the two exes above. The start of a first run on some PCs hangs in the game's own fullscreen switch;
  starting the game with `-window` avoids that (a game option, not part of the trainer).
* Show whole map: leaving a level and entering a new one reveals again while the switch is on.
* Platinum and Gold are capped at 99,999 by the game.

---

# Tiếng Việt

Trainer trong game cho **Guacamelee! 2** (bản Epic Games, 64-bit, Direct3D 11). Chỉ thêm một file `dinput8.dll` cạnh `Game64.exe`,
**không sửa file nào của game**. Gỡ bằng `Uninstall.bat`. Dùng được cùng gói Việt hóa (không đụng `Game64.exe` hay `misc.dat`).

> **Tình trạng: CHƯA thử trong game.** Game chỉ chạy khi có mã đăng nhập Epic, và chủ dự án chọn phát hành mà không thử.
> Mọi phím F và menu bên dưới đều **chưa thử trong game**. Đã kiểm tra khi game chưa vào màn chơi: tìm đủ địa chỉ và cờ trong tiến trình game
> (14/14, trên exe gốc và exe của gói Việt hóa), 4 hook cài được không lỗi, và 7 bài test đơn vị chạy các hàm tốc độ, hạ gục 1 đòn, trừ tiền và 3 cờ với dữ liệu giả.
> Nếu phím không có tác dụng, gửi file `GuacTrainer.log` (ghi lại những gì trainer tìm được).

**Chỉ chơi offline.** Trainer không gọi hay hook Epic Online Services, nhưng gian lận vẫn có thể mở thành tựu hoặc đẩy điểm lên bảng xếp hạng.
Mọi tính năng mặc định **TẮT**.

## Cài đặt / gỡ
1. Đóng game, chạy `Install.bat` (tự tìm thư mục game, hoặc hỏi bạn).
2. Trình cài đặt kiểm tra `sha256` của `Game64.exe` (bản Epic gốc và bản exe của gói Việt hóa đều được chấp nhận) rồi chép `dinput8.dll` và `GuacTrainer.ini`.
3. Vào game, nhấn **F12** hoặc **Insert** để mở menu (dùng chuột được khi menu mở).
4. `Uninstall.bat` chỉ xóa file của trainer.

## Phím (đổi trong `GuacTrainer.ini`)
| Phím | Tính năng |
|---|---|
| F1 | Bất tử |
| F2 | Thể lực vô hạn |
| F3 | Thêm Gold (+10.000; game giới hạn 99.999) |
| F4 | Tiền vô hạn (không bị trừ tiền) |
| F5 | Nhảy vô hạn |
| F6 | Tốc độ chạy x2 (F9 đổi x2 / x3 / x4) |
| F7 | Hiện toàn bộ bản đồ |
| F8 | Hạ gục 1 đòn (kẻ địch trúng đòn là chết) |
| F10 | Intenso vô hạn |
| F11 | Thêm Platinum (+1.000; game giới hạn 99.999) |
| F12 / Insert | Mở / đóng menu |

**Về "vật phẩm vô hạn":** Guacamelee! 2 không có túi đồ, nên không có gì để làm vô hạn. Trainer thay bằng
**tiền vô hạn**, **thể lực vô hạn** và **Intenso vô hạn**.

Mọi phím trên và menu đều **chưa thử trong game (chủ dự án chọn phát hành khi chưa có Epic)**.

Menu trong game dùng tiếng Anh (không dấu) để không cần font riêng.
