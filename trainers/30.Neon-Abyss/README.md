# Neon Abyss - Offline Trainer v1 (Epic build)

English first, Tiếng Việt bên dưới.

In-game trainer menu with F-key toggles for **Neon Abyss** (Epic Games build, Unity 2018.4.21, Mono).
It is a BepInEx 5 plugin (`NeonAbyssTrainer.dll`). **No game file is edited.** Epic login, entitlements, DLC and online code are not touched.

## Install

1. Close the game.
2. Double-click **`Install.bat`**. It finds the game from the Epic Games Launcher manifests, then by searching the drives (`EpicGames`, `Epic Games`, `Games`). If it cannot find it, drag the game folder (the one with `NeonAbyss.exe`) into the window, or drop the folder on `Install.bat`.
3. Start the game from the **Epic Games Launcher** as usual. A small menu appears at the top left.

Undo: close the game and double-click **`Uninstall.bat`**. It removes the trainer. The shared BepInEx core (see below) is removed only when no other plugin is left.

## Keys (single-player only)

| Key | Feature |
|---|---|
| F1 | God mode: the player takes no damage (bullets, contact, traps) |
| F2 | +1000 coins (capped by the game's coin cap, 999) |
| F3 | Unlimited money and items: coins and keys are never spent and are topped up; bombs stay at 3 or more; crystal hearts are never spent |
| F4 | Unlimited jump: unlimited mid-air jumps |
| F5 | Move speed x2 |
| F6 | Show all rooms and item icons on the map (also on every new room and level) |
| F7 | Heal: refill the hearts (crystal hearts are not created) |
| F8 | Hide / show the trainer menu |
| F9 | One-hit kill: hits on monsters deal 99999. Bosses have scripted phases, use with care |

The menu shows ON / OFF for each toggle. Keys can be changed in `BepInEx\config\com.drake.neonabyss.trainer.cfg` (created after the first start).

## Achievements are switched off

While any feature is ON (and after you used F2 or F7), the trainer raises the game's own "no achievement" flag, the same flag the game's cheat console raises. Achievements are not unlocked for the rest of that run, so the trainer cannot post achievements to your Epic account. The game's console and cheat codes are never used, and no cheat code is unlocked in your save.

## Notes

- Money and items you get are normal in-game values, so they stay in your run save. Back up `SavesDir` (in the game folder) if you want to keep a clean save.
- The game quits at start when it is not started by the Epic Games Launcher (Epic Online Services check). The trainer does not change that.
- Epic "Verify / Repair" does not remove these files. If a game update breaks the trainer, run `Uninstall.bat`.
- If something does not work, see `BepInEx\LogOutput.log` in the game folder.

## What is installed (shared BepInEx core)

The game's own Unity and .NET libraries are stripped, so BepInEx 5.4.23.3 only starts with full copies of them. The pack therefore adds, only if missing:
`winhttp.dll`, `doorstop_config.ini` (with `dll_search_path_override = unstripped_corlib`), `.doorstop_version`, `BepInEx\core\`, `unstripped_corlib\`; and the plugin `BepInEx\plugins\NeonAbyssTrainer.dll`.
The libraries in `unstripped_corlib` are the unstripped Mono 2018.4.21 class libraries and Unity 2018.4.21 modules published by the BepInEx project (`unity.bepinex.dev`). The Neon Abyss Vietnamese pack uses the same core, so both packs can be installed in any order.

Source of the plugin: `source\` (build with `source\build.ps1`, see its header). Hashes of all files: `SHA256SUMS.txt`.

---

# Neon Abyss - Trainer Offline v1 (bản Epic)

Menu trainer ngay trong game cho **Neon Abyss** (bản Epic Games, Unity 2018.4.21, Mono), bật/tắt bằng phím F.
Đây là plugin BepInEx 5 (`NeonAbyssTrainer.dll`). **Không sửa file nào của game.** Không đụng tới đăng nhập Epic, bản quyền, DLC hay phần online.

## Cài đặt

1. Tắt game.
2. Bấm đúp **`Install.bat`**. Trình cài tự tìm game qua Epic Games Launcher, rồi tìm trong các ổ đĩa (`EpicGames`, `Epic Games`, `Games`). Nếu không thấy, kéo thư mục game (thư mục có `NeonAbyss.exe`) thả vào cửa sổ, hoặc thả thư mục đó lên `Install.bat`.
3. Mở game bằng **Epic Games Launcher** như bình thường. Menu nhỏ hiện ở góc trên bên trái.

Gỡ: tắt game rồi bấm đúp **`Uninstall.bat`**. Chỉ gỡ trainer; phần lõi BepInEx dùng chung chỉ bị gỡ khi không còn plugin nào khác.

## Phím (chỉ dùng chơi đơn)

| Phím | Chức năng |
|---|---|
| F1 | Bất tử: không nhận sát thương (đạn, va chạm, bẫy) |
| F2 | +1000 xu (tối đa theo giới hạn của game, 999) |
| F3 | Tiền và vật phẩm vô hạn: xu và chìa khóa không bị trừ và luôn được bù đầy; bom luôn từ 3 trở lên; tim pha lê không bị trừ |
| F4 | Nhảy vô hạn trên không |
| F5 | Tốc độ chạy x2 |
| F6 | Hiện tất cả phòng và biểu tượng vật phẩm trên bản đồ (cả phòng và màn mới) |
| F7 | Hồi máu: đầy tim (không tạo thêm tim pha lê) |
| F8 | Ẩn / hiện menu trainer |
| F9 | Một đòn hạ gục: đòn đánh vào quái gây 99999. Boss có các pha theo kịch bản, hãy cẩn thận |

Menu hiện ON / OFF cho từng chức năng. Đổi phím trong `BepInEx\config\com.drake.neonabyss.trainer.cfg` (tạo sau lần chạy đầu).

## Thành tựu bị tắt

Khi có chức năng nào đang BẬT (và sau khi dùng F2 hoặc F7), trainer bật cờ "không thành tựu" của chính game, giống cờ mà console cheat của game bật. Thành tựu không được mở trong phần còn lại của lượt chơi đó, nên trainer không thể đẩy thành tựu lên tài khoản Epic của bạn. Trainer không dùng console hay mã cheat của game và không mở khóa mã cheat nào trong save.

## Lưu ý

- Tiền và vật phẩm nhận được là giá trị bình thường trong game nên sẽ nằm trong save của lượt chơi. Hãy sao lưu `SavesDir` (trong thư mục game) nếu muốn giữ save sạch.
- Game tự thoát khi không được mở từ Epic Games Launcher (kiểm tra của Epic Online Services). Trainer không thay đổi điều này.
- "Verify / Repair" của Epic không xóa các file này. Nếu bản cập nhật game làm trainer hỏng, hãy chạy `Uninstall.bat`.
- Nếu có lỗi, xem `BepInEx\LogOutput.log` trong thư mục game.

## Những gì được cài (lõi BepInEx dùng chung)

Thư viện Unity và .NET của game đã bị cắt bớt, nên BepInEx 5.4.23.3 chỉ chạy được khi có bản đầy đủ. Vì vậy gói thêm (chỉ khi còn thiếu):
`winhttp.dll`, `doorstop_config.ini` (có dòng `dll_search_path_override = unstripped_corlib`), `.doorstop_version`, `BepInEx\core\`, `unstripped_corlib\`; và plugin `BepInEx\plugins\NeonAbyssTrainer.dll`.
Các thư viện trong `unstripped_corlib` là bản đầy đủ của thư viện Mono 2018.4.21 và module Unity 2018.4.21 do dự án BepInEx công bố (`unity.bepinex.dev`). Gói Việt hóa Neon Abyss dùng cùng lõi này, nên có thể cài hai gói theo thứ tự bất kỳ.

Mã nguồn plugin: `source\` (build bằng `source\build.ps1`). Hash của mọi file: `SHA256SUMS.txt`.
