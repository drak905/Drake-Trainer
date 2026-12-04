# Next Up Hero - Offline Trainer v1 (Epic build 1.0.5)

English first, Tiếng Việt bên dưới.

In-game trainer menu with F-key toggles for **Next Up Hero** (Epic Games build 1.0.5, Unity 2017.1.3, Mono).
It is a BepInEx 5 plugin (`NuhTrainer.dll`). **No game file is edited.** The pack refuses any other game version (it checks `Game\NextUpHero.exe` and `Assembly-CSharp.dll` by SHA-256).

## OFFLINE ONLY

The trainer works **only in the game's own offline mode**. Online (rooms, co-op, leaderboards) it does nothing: the menu says "ONLINE: trainer off" and no value is changed.

- Next Up Hero is an online game. If you start `Game\NextUpHero.exe` directly (not through the Epic launcher), the game has no Epic account ID, and its normal "START" can only end in "ERROR CONNECTING TO SERVERS". With the trainer installed, clicking **START** on the title screen then takes the game's own offline route instead (no server is contacted).
- If you start the game through the launcher and an Epic account ID is present, START runs the game's normal online login and the trainer stays off. Press **F12** on the title screen to go offline anyway.
- Offline mode is the game's own mode: no co-op, no leaderboards, no purchases (the game hides them offline).

## Install

1. Close the game.
2. Double-click **`Install.bat`**. It finds the game from the Epic Games Launcher manifests, then by searching the drives (`EpicGames`, `Epic Games`, `Games`). If it cannot find it, drag the game folder (the one that has the `Game` folder inside) into the window, or drop it on `Install.bat`.
3. Start the game. A small menu appears on the left side of the screen (F9 hides it).

Everything goes into the `Game` folder. Undo: close the game and double-click **`Uninstall.bat`**. It removes the trainer. The shared BepInEx core (see below) is removed only when no other plugin is left and this pack added it.

## Keys

| Key | Feature |
|---|---|
| F1 | God mode: your hero takes no damage (health never goes down) |
| F2 | Heal to full (press) |
| F3 | Add tokens: +1000 Prestige tokens and +1000 Grand tokens (press; amount in the config file) |
| F4 | Unlimited tokens: your Prestige and Grand token counts never go down while it is on (anything that spends them is paid back at once) |
| F5 | Unlimited dash. **This game has no jump button.** The dash is the nearest thing to a jump. With F5 the dash meter never empties, so you can dash again at once |
| F6 | Move speed x2 |
| F7 | Pickup markers. **The game has no map.** F7 draws a marker on every token, item and chest in the level, and an edge arrow-style marker with the distance for those off screen |
| F8 | Wide camera: zooms the camera out (30 to 75). Use with F7 to see the whole area. Off again to restore |
| F9 | Hide / show the menu. **Shift+F9** switches the menu between Vietnamese and English |
| F10 | One-hit kill: any hit on an enemy kills it. Bosses were not tested |
| F11 | Unlock all items (press): adds every weapon, armor and accessory in the game's equipment list to your local offline collection |
| F12 | Go offline (title screen) |

There is no gold in this game. **Tokens are the game's money**, so "money" features act on tokens, and "items" means the equipment list.
Settings (token amount, speed factor, camera zoom, menu at start, menu language) are in `BepInEx\config\com.drake.nuh.trainer.cfg` (created after the first start). The F-keys are fixed; the game uses none of them.

## Read this

- **Tokens and items go into your local save and may sync to the server later.** In offline mode the game keeps your tokens and items in `%USERPROFILE%\AppData\LocalLow\DigitalContinue\NextUpHero\HeroUpSave.gs`. When you later sign in online, the game can upload local values to the server. The trainer never signs in and never sends anything, but what you add offline can be sent by the game itself later. Use the trainer on a save you do not mind about, or back that folder up first. Using it with an online account could get that account flagged: that risk is yours.
- The menu text is drawn by the plugin, not by the game, so it does not depend on the game's language.
- Epic "Verify / Repair" does not remove these files. If a game update breaks the trainer, run `Uninstall.bat`.
- If something does not work, see `BepInEx\LogOutput.log` in the `Game` folder.

## What is installed (shared BepInEx core)

Only if missing: `winhttp.dll`, `doorstop_config.ini` (stock), `.doorstop_version`, `BepInEx\core\` (BepInEx 5.4.23.3 x64, Harmony). Files the pack added are listed in `NUH_core_manifest.txt`. The trainer itself is one file: `BepInEx\plugins\NuhTrainer.dll` (listed in `NuhTrainer_install_manifest.txt`). The game's own Mono and Unity libraries are used as they are. The Next Up Hero Vietnamese pack uses the same core, so both packs can be installed in any order.

Source: `source\` (build with `source\build.ps1 -Game <Game folder with BepInEx\core>`; needs the .NET Framework compiler `csc.exe` that ships with Windows). Hashes of all files: `SHA256SUMS.txt`.

---

# Next Up Hero - Trainer Offline v1 (bản Epic 1.0.5)

Menu trainer ngay trong game cho **Next Up Hero** (bản Epic Games 1.0.5, Unity 2017.1.3, Mono), bật/tắt bằng phím F.
Đây là plugin BepInEx 5 (`NuhTrainer.dll`). **Không sửa file nào của game.** Gói từ chối mọi phiên bản game khác (kiểm tra SHA-256 của `Game\NextUpHero.exe` và `Assembly-CSharp.dll`).

## CHỈ DÙNG OFFLINE

Trainer **chỉ hoạt động trong chế độ offline có sẵn của game**. Khi online (phòng, chơi đôi, bảng xếp hạng) nó không làm gì: menu hiện "ONLINE: trainer tắt" và không giá trị nào bị đổi.

- Next Up Hero là game online. Nếu bạn mở thẳng `Game\NextUpHero.exe` (không qua Epic launcher), game không có ID tài khoản Epic và nút "START" bình thường chỉ ra lỗi "ERROR CONNECTING TO SERVERS". Khi đã cài trainer, bấm **START** ở màn hình tiêu đề sẽ đi vào đường offline của chính game (không liên lạc với máy chủ nào).
- Nếu bạn mở game qua launcher và có ID tài khoản Epic, START chạy đăng nhập online bình thường của game và trainer vẫn tắt. Bấm **F12** ở màn hình tiêu đề để vào offline.
- Offline là chế độ có sẵn của game: không chơi đôi, không bảng xếp hạng, không mua bán (game tự ẩn các thứ đó khi offline).

## Cài đặt

1. Tắt game.
2. Bấm đúp **`Install.bat`**. Trình cài tự tìm game qua Epic Games Launcher, rồi tìm trong các ổ đĩa (`EpicGames`, `Epic Games`, `Games`). Nếu không thấy, kéo thư mục game (thư mục có chứa thư mục `Game`) thả vào cửa sổ, hoặc thả lên `Install.bat`.
3. Mở game. Menu nhỏ hiện ở bên trái màn hình (F9 để ẩn).

Mọi file nằm trong thư mục `Game`. Gỡ: tắt game rồi bấm đúp **`Uninstall.bat`**. Chỉ gỡ trainer; phần lõi BepInEx dùng chung chỉ bị gỡ khi không còn plugin nào khác và chính gói này đã thêm nó.

## Phím

| Phím | Chức năng |
|---|---|
| F1 | Bất tử: nhân vật không bị trừ máu |
| F2 | Hồi đầy máu (bấm một lần) |
| F3 | Thêm token: +1000 token Prestige và +1000 token Grand (bấm một lần; số lượng chỉnh trong file config) |
| F4 | Token không giảm: số token Prestige và Grand không bao giờ giảm khi đang bật (thứ gì trừ token sẽ được bù lại ngay) |
| F5 | Lướt (dash) vô hạn. **Game không có nút nhảy.** Cú lướt là thứ gần giống "nhảy" nhất. Bật F5 thì thanh dash không bao giờ cạn, lướt tiếp ngay được |
| F6 | Tốc độ chạy x2 |
| F7 | Đánh dấu vật phẩm. **Game không có bản đồ.** F7 vẽ một dấu lên mọi token, vật phẩm và rương trong màn chơi; cái nào ngoài màn hình thì dấu nằm ở mép kèm khoảng cách |
| F8 | Camera rộng: kéo camera ra xa (30 lên 75). Dùng cùng F7 để thấy cả khu vực. Tắt là trả lại như cũ |
| F9 | Ẩn / hiện menu. **Shift+F9** đổi menu giữa tiếng Việt và tiếng Anh |
| F10 | Một đòn hạ gục: mọi đòn đánh vào quái đều giết ngay. Boss chưa được thử |
| F11 | Mở khóa mọi vật phẩm (bấm một lần): thêm mọi vũ khí, giáp, phụ kiện trong danh sách trang bị của game vào bộ sưu tập offline trên máy |
| F12 | Vào chế độ offline (màn hình tiêu đề) |

Game này không có vàng. **Token là tiền của game**, nên các tính năng "tiền" tác động lên token, và "vật phẩm" là danh sách trang bị.
Cài đặt (số token, hệ số tốc độ, mức zoom, hiện menu khi mở game, ngôn ngữ menu) nằm trong `BepInEx\config\com.drake.nuh.trainer.cfg` (tạo sau lần chạy đầu). Phím F cố định; game không dùng phím F nào.

## Đọc kỹ

- **Token và vật phẩm được ghi vào save trên máy và có thể đồng bộ lên máy chủ sau này.** Ở chế độ offline game giữ token và vật phẩm trong `%USERPROFILE%\AppData\LocalLow\DigitalContinue\NextUpHero\HeroUpSave.gs`. Khi sau này bạn đăng nhập online, game có thể tải các giá trị cục bộ lên máy chủ. Trainer không bao giờ đăng nhập và không gửi gì, nhưng thứ bạn thêm khi offline có thể do chính game gửi đi sau đó. Hãy dùng trên save bạn không tiếc, hoặc sao lưu thư mục đó trước. Dùng với tài khoản online có thể khiến tài khoản bị gắn cờ: rủi ro này do bạn chịu.
- Chữ trong menu do plugin vẽ, không phụ thuộc ngôn ngữ của game.
- "Verify / Repair" của Epic không xóa các file này. Nếu bản cập nhật game làm trainer hỏng, hãy chạy `Uninstall.bat`.
- Nếu có lỗi, xem `BepInEx\LogOutput.log` trong thư mục `Game`.

## Những gì được cài (lõi BepInEx dùng chung)

Chỉ khi còn thiếu: `winhttp.dll`, `doorstop_config.ini` (bản gốc), `.doorstop_version`, `BepInEx\core\` (BepInEx 5.4.23.3 x64, Harmony). File gói đã thêm được ghi trong `NUH_core_manifest.txt`. Bản thân trainer là một file: `BepInEx\plugins\NuhTrainer.dll` (ghi trong `NuhTrainer_install_manifest.txt`). Thư viện Mono và Unity của game được dùng nguyên bản. Gói Việt hóa Next Up Hero dùng cùng lõi này, nên có thể cài hai gói theo thứ tự bất kỳ.

Mã nguồn: `source\` (build bằng `source\build.ps1 -Game <thư mục Game có BepInEx\core>`; cần trình biên dịch .NET Framework `csc.exe` có sẵn trong Windows). Hash của mọi file: `SHA256SUMS.txt`.
