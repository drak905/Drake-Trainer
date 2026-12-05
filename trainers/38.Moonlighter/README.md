# Moonlighter - Offline Trainer v1 (GOG build)

English first, Tiếng Việt bên dưới.

In-game trainer menu with F-key toggles for **Moonlighter** (GOG build, Unity 2019.2.7, Mono).
It is a BepInEx 5 plugin (`MoonlighterTrainer.dll`). **No game file is edited.** The pack refuses any other game build (it checks `Moonlighter.exe` and `Assembly-CSharp.dll` by SHA-256).

## Install

1. Close the game (and GOG Galaxy if you can: it may sync save files while you test).
2. Double-click **`Install.bat`**. It finds the game from the GOG registry, then by searching the drives (`GOGGalaxy`, `GOG Galaxy\Games`, `GOG Games`, `Games`). If it cannot find it, drag the game folder (the one with `Moonlighter.exe`) into the window, or drop the folder on `Install.bat`.
3. Start the game (from GOG Galaxy or `Moonlighter.exe`). A small menu appears on the left side of the screen (F9 hides it).

Undo: close the game and double-click **`Uninstall.bat`**. It removes the trainer. The shared BepInEx core (see below) is removed only when no other plugin is left and this pack added it.

## Keys (single-player only)

| Key | Feature |
|---|---|
| F1 | God mode. Uses the game's own god mode (the game's debug "Set God Mode"): Will cannot be hurt and **flies**, so holes and low obstacles do not stop him. If you get stuck in a wall or a boss fight does not start, switch it off, or set `GodModeStyle = block` in the config (damage is blocked, no flying) |
| F2 | +100,000 gold (press). The amount is in the config |
| F3 | Unlimited gold: gold is never spent (shops, bank, blacksmith, witch, town board, thieves) |
| F4 | **This game has no jump.** F4 = the roll has no cooldown (roll again at once, as often as you like) and Will never falls into holes |
| F5 | Move speed x2 |
| F6 | Automap: the dungeon map shows every room with its icons (chests, enemies, portal). Items lying on the floor have no icon in the game and are not shown |
| F7 | Full heal (press) |
| F8 | Unlimited potions: the equipped potion stack is kept full. Nothing is blocked: selling, crafting and trading work as normal. If no potion is equipped, the first potion in the bag is equipped for you; with none at all, press F12 to get a stack |
| F9 | Hide / show the trainer menu |
| F10 | Teleport to the end of the floor (press). Only on floors that have an exit or a boss door; on the tutorial floor it says so and does nothing |
| F11 | Menu language: English / Tiếng Việt |
| F12 | Give a full stack of one item (default `HP Potion IV`; change the name in the config) |

The menu shows ON / OFF for every toggle. Settings are in `BepInEx\config\com.drake.moonlighter.trainer.cfg` (created after the first start). The F-keys are fixed; the game uses none of them.

## Read this

- **What you get is saved.** Gold, potions and items go into your normal save (`%USERPROFILE%\AppData\LocalLow\11BitStudios\Moonlighter`). **Gold of 5,000 / 50,000 / 100,000 / 1,000,000 unlocks the gold achievements in the save.** Back up that folder before you play if you want a clean save.
- The game's built-in debug panel is never turned on (it has a "reset save" shortcut).
- GOG "Verify / Repair" does not remove these files. If a game update breaks the trainer, run `Uninstall.bat`.
- If something does not work, see `BepInEx\LogOutput.log` in the game folder.

## What is installed (shared BepInEx core)

Only if missing: `winhttp.dll`, `doorstop_config.ini` (stock), `.doorstop_version`, `BepInEx\core\` (BepInEx 5.4.23.3 x64, Harmony). Files the pack added are listed in `Moonlighter_core_manifest.txt`. The trainer itself is one file: `BepInEx\plugins\MoonlighterTrainer.dll` (listed in `MoonlighterTrainer_install_manifest.txt`). The Moonlighter Vietnamese pack uses the same core, so both packs can be installed in any order.

Source: `source\` (build with `source\build.ps1 -Game <game folder with BepInEx\core>`; needs the .NET Framework compiler `csc.exe` that ships with Windows). Hashes of all files: `SHA256SUMS.txt`.

---

# Moonlighter - Trainer Offline v1 (bản GOG)

Menu trainer ngay trong game cho **Moonlighter** (bản GOG, Unity 2019.2.7, Mono), bật/tắt bằng phím F.
Đây là plugin BepInEx 5 (`MoonlighterTrainer.dll`). **Không sửa file nào của game.** Gói từ chối mọi bản game khác (kiểm tra SHA-256 của `Moonlighter.exe` và `Assembly-CSharp.dll`).

## Cài đặt

1. Tắt game (và tắt GOG Galaxy nếu được: Galaxy có thể đồng bộ file save khi bạn thử).
2. Bấm đúp **`Install.bat`**. Trình cài tự tìm game qua registry của GOG, rồi tìm trong các ổ đĩa (`GOGGalaxy`, `GOG Galaxy\Games`, `GOG Games`, `Games`). Nếu không thấy, kéo thư mục game (thư mục có `Moonlighter.exe`) thả vào cửa sổ, hoặc thả thư mục đó lên `Install.bat`.
3. Mở game (từ GOG Galaxy hoặc `Moonlighter.exe`). Menu nhỏ hiện ở bên trái màn hình (F9 để ẩn).

Gỡ: tắt game rồi bấm đúp **`Uninstall.bat`**. Chỉ gỡ trainer; phần lõi BepInEx dùng chung chỉ bị gỡ khi không còn plugin nào khác và chính gói này đã thêm nó.

## Phím (chỉ dùng chơi đơn)

| Phím | Chức năng |
|---|---|
| F1 | Bất tử. Dùng chế độ bất tử có sẵn của game (nút debug "Set God Mode"): Will không bị thương và **bay**, nên hố và vật cản thấp không cản được. Nếu bị kẹt trong tường hoặc trận boss không bắt đầu, hãy tắt nó, hoặc đặt `GodModeStyle = block` trong file cấu hình (chỉ chặn sát thương, không bay) |
| F2 | +100.000 vàng (bấm một lần). Số lượng chỉnh trong file cấu hình |
| F3 | Vàng vô hạn: vàng không bao giờ bị trừ (cửa hàng, ngân hàng, thợ rèn, phù thủy, bảng thị trấn, trộm) |
| F4 | **Game không có nút nhảy.** F4 = lăn không hồi chiêu (lăn lại ngay, bao nhiêu lần cũng được) và Will không bao giờ rơi xuống hố |
| F5 | Tốc độ chạy x2 |
| F6 | Tự mở bản đồ: bản đồ hầm ngục hiện mọi phòng cùng biểu tượng (rương, quái, cổng). Vật phẩm nằm dưới sàn không có biểu tượng trong game nên không hiện |
| F7 | Hồi đầy máu (bấm một lần) |
| F8 | Thuốc vô hạn: chồng thuốc đang trang bị luôn đầy. Không chặn gì cả: bán, chế tạo, trao đổi vẫn như thường. Nếu chưa trang bị thuốc, trainer tự trang bị loại thuốc đầu tiên trong túi; nếu không có thuốc nào, nhấn F12 để thêm một chồng |
| F9 | Ẩn / hiện menu trainer |
| F10 | Dịch chuyển tới cuối tầng (bấm một lần). Chỉ ở tầng có lối ra hoặc cửa boss; ở tầng hướng dẫn trainer báo không có và không làm gì |
| F11 | Ngôn ngữ menu: English / Tiếng Việt |
| F12 | Thêm một chồng đầy của một vật phẩm (mặc định `HP Potion IV`; đổi tên trong file cấu hình) |

Menu hiện ON / OFF cho từng chức năng. Cài đặt nằm trong `BepInEx\config\com.drake.moonlighter.trainer.cfg` (tạo sau lần chạy đầu). Phím F cố định; game không dùng phím F nào.

## Đọc kỹ

- **Những gì bạn nhận được sẽ được lưu.** Vàng, thuốc và vật phẩm vào save thường (`%USERPROFILE%\AppData\LocalLow\11BitStudios\Moonlighter`). **Vàng đạt 5.000 / 50.000 / 100.000 / 1.000.000 sẽ mở các thành tựu vàng trong save.** Hãy sao lưu thư mục đó trước khi chơi nếu muốn giữ save sạch.
- Bảng debug có sẵn của game không bao giờ được bật (nó có phím tắt "xóa save").
- "Verify / Repair" của GOG không xóa các file này. Nếu bản cập nhật game làm trainer hỏng, hãy chạy `Uninstall.bat`.
- Nếu có lỗi, xem `BepInEx\LogOutput.log` trong thư mục game.

## Những gì được cài (lõi BepInEx dùng chung)

Chỉ khi còn thiếu: `winhttp.dll`, `doorstop_config.ini` (bản gốc), `.doorstop_version`, `BepInEx\core\` (BepInEx 5.4.23.3 x64, Harmony). File gói đã thêm được ghi trong `Moonlighter_core_manifest.txt`. Bản thân trainer là một file: `BepInEx\plugins\MoonlighterTrainer.dll` (ghi trong `MoonlighterTrainer_install_manifest.txt`). Gói Việt hóa Moonlighter dùng cùng lõi này, nên có thể cài hai gói theo thứ tự bất kỳ.

Mã nguồn: `source\` (build bằng `source\build.ps1 -Game <thư mục game có BepInEx\core>`; cần trình biên dịch .NET Framework `csc.exe` có sẵn trong Windows). Hash của mọi file: `SHA256SUMS.txt`.
