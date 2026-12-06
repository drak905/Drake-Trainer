# Treasure of Nadia Trainer v1 (GOG build)

English first, Tiếng Việt bên dưới.

## English

An in-game trainer for **Treasure of Nadia** (GOG version, RPG Maker MV). It is an 18+ adult game. Press **F1** in the game to show or hide the trainer menu.

The trainer is one plugin file, `www\js\plugins\DrakeTrainer.js`, plus one line at the end of `www\js\plugins.js`. It does not change `Game.exe`, `package.json`, `www\data`, `www\img`, the game's own scripts or the fonts. It makes no network calls.

This game has no health, no fights and no jumping. So there is no real "god mode" or "jump": one **No-clip** key (walk through walls) stands in for both.

### Keys

F2, F3, F4 and F5 belong to the game (FPS meter, stretch mode, full screen, reload), so the trainer uses F1 and F6 to F12. You can change every key in `DrakeTrainer.ini`.

| Key | What it does |
|---|---|
| F1 | Show or hide the trainer menu |
| F6 | Add money. +10,000 per press (the game's limit is 99,999,999) |
| F7 | Unlimited money. Money is raised back to 9,999,999 whenever it drops below |
| F8 | Unlimited items. Items you already own are kept at 99. It never gives you new items. Key items and hidden items are left alone (setting in the ini) |
| F9 | Move speed x2. Only for the player on the map, not during events and scenes |
| F10 | Show pickups on the map. A yellow "!" marks every event on the current map that still gives an item |
| F11 | No-clip. Walk through walls and objects. Off by default. When you switch it off inside a wall, the hero is moved to the nearest free tile |
| F12 | Switch the menu language between English and Tiếng Việt (saved in the ini) |

### Install

1. Close the game.
2. Run `Install.bat`. It finds the game through the GOG registry key. If it does not, drag the game folder onto `Install.bat`.
3. Start the game as usual (GOG Galaxy or `Game.exe`). Press F1.

The installer refuses to run if the game is not the GOG build it was made for (`www\data\System.json` versionId 25067903, `www\js\rpg_core.js` SHA-256 `9020B78D...AF7C5B`), if `plugins.js` has an unknown layout, or if the game is running. It works together with the Vietnamese pack in either order: both packs edit `plugins.js` with the same merge code (`plugins-merge.ps1`). The original is kept as `www\js\plugins.js.orig` until the last pack is removed.

### Uninstall

Run `Uninstall.bat`. It removes only the trainer. If GOG Galaxy repairs or updates the game, `plugins.js` goes back to the original and the trainer stops loading. Run `Install.bat` again.

### Settings

`www\js\plugins\DrakeTrainer.ini` holds the keys, the money step (10,000), the money floor (9,999,999), the item count (99), whether key items are included, and the menu language. Edit it with Notepad and restart the game. `DrakeTrainer.log` next to it lists the key presses of the last run.

### Warnings

- **Saves.** The game saves what the trainer changed: money, item counts, and anything you reach early with No-clip. Back up your saves first. They are in `%LOCALAPPDATA%\User Data\Default` (the folder is shared by every NW.js game that has no name set).
- **Story.** No-clip can take you to places before the story opens them. The trainer never writes a game switch, but a scene you skip past may not play. Pickup markers also show story items.
- **Money and items.** Money only goes up, and only to the limits above. Some events check for exact money or item counts. If a quest stops, switch the trainer feature off.
- **Updates.** Galaxy "Verify / Repair" or a game update restores `plugins.js` and removes the trainer line. Run `Install.bat` again.
- Use at your own risk. This is for single-player fun.

### Tested / Not tested

Tested on a scratch copy of the GOG build (new game started by a test script, real key presses sent to the game window, values read back from the running game). "Tried" means I pressed the key in the real game.

| Item | Result |
|---|---|
| Plugin loads in NW.js 0.29 and the menu draws over the game | Tried. Menu and status line are seen on screen at the game's normal window size. F10, F11 and F12 reach the game page (the plan feared F10 might not) |
| F6 add money | Tried: money 0 -> 10,000, and the money text the HUD uses became `$10,000` |
| F7 unlimited money | Tried: money set to 0 was raised to 9,999,999 within a second. After switching off, money stayed where it was |
| F8 unlimited items | Tried: owned items 3 and 2 became 99 and 99. An item not owned stayed 0. A key item and a hidden item stayed at 2. After 60 were taken away, the count was back at 99 within 1.5 s. After switching off, a count of 39 stayed 39 |
| F9 move speed x2 | Tried: distance per frame 0.0625 -> 0.125, and the hero moved 3.75 tiles in one second without the trainer and 7.5 with it |
| F10 pickup markers | Tried on one map (6 markers, placed on the 6 item events the trainer found, shown in the menu as "(6)"). Hidden while an event is running |
| F11 no-clip | Tried: at a wall the hero did not move without it (0 tiles) and walked 2.9 tiles through with it. Put inside a wall and switched off, the hero was moved one tile to a free tile |
| F12 language | Tried: all menu text switches to Vietnamese and back, with accents |
| Installer and uninstaller on a fake folder with a simulated Vietnamese pack | 29 of 29 checks passed (both install orders, installing twice, removing one pack and keeping the other, refusing another `rpg_core.js`, `versionId`, `gameTitle`, a folder without `Game.exe`, an unknown `plugins.js` and a running game) |
| `plugins.js` merge code | 35 of 35 checks passed (both orders, removal in any order, byte-identical restore, CRLF, broken layouts refused) |
| Real folder (`E:\GOGGalaxy\Treasure of Nadia`) | Installed with `install.ps1` on top of the Full Vietnamese pack, then one real start. The trainer loaded, the menu showed on the title screen in Vietnamese (F12), and F1, F6, F10, F11 and F12 were pressed and logged. The in-game effects were seen on the scratch copy only. At the title screen the trainer ignores F6 and F11 on purpose. `Game.exe`, `package.json`, `rpg_core.js` and the Vietnamese pack's files were unchanged, `plugins.js` listed `DrakeVI` then `DrakeTrainer`, and the saves folder was the same afterwards |
| Not tested | Full screen (F4) and stretch (F3) overlay position, the trainer with a mouse or a gamepad, saving and loading with a feature on, long play, speed during events (the code skips events, not run), unlimited money in every shop, markers on every map and for items given from a script chain deeper than two common events, starting from the GOG Galaxy shortcut, other game versions |

## Tiếng Việt

Trainer trong game cho **Treasure of Nadia** (bản GOG, RPG Maker MV). Đây là game người lớn 18+. Nhấn **F1** trong game để hiện hoặc ẩn menu trainer.

Trainer là một file plugin `www\js\plugins\DrakeTrainer.js` cùng một dòng ở cuối `www\js\plugins.js`. Nó không sửa `Game.exe`, `package.json`, `www\data`, `www\img`, các script gốc của game hay font. Nó không gọi mạng.

Game này không có máu, không có chiến đấu và không có nhảy. Vì vậy không có "bất tử" hay "nhảy" thật: một phím **Xuyên tường** (đi xuyên tường) thay cho cả hai.

### Phím

F2, F3, F4 và F5 là của game (đo FPS, chế độ kéo giãn, toàn màn hình, tải lại), nên trainer dùng F1 và F6 đến F12. Bạn có thể đổi mọi phím trong `DrakeTrainer.ini`.

| Phím | Chức năng |
|---|---|
| F1 | Hiện / ẩn menu trainer |
| F6 | Thêm tiền. +10.000 mỗi lần nhấn (giới hạn của game là 99.999.999) |
| F7 | Tiền không giới hạn. Tiền được nâng lại lên 9.999.999 mỗi khi thấp hơn |
| F8 | Vật phẩm không giới hạn. Vật phẩm bạn đang có được giữ ở 99. Không bao giờ thêm vật phẩm mới. Vật phẩm quan trọng và vật phẩm ẩn được để yên (cài trong ini) |
| F9 | Tốc độ di chuyển x2. Chỉ cho nhân vật trên bản đồ, không áp dụng khi đang có sự kiện hay cảnh |
| F10 | Hiện vật phẩm trên bản đồ. Dấu "!" vàng đánh dấu mọi sự kiện trên bản đồ hiện tại còn cho vật phẩm |
| F11 | Xuyên tường. Đi xuyên tường và vật cản. Mặc định tắt. Khi tắt mà đang kẹt trong tường, nhân vật được chuyển đến ô trống gần nhất |
| F12 | Đổi ngôn ngữ menu giữa English và Tiếng Việt (lưu trong ini) |

### Cài đặt

1. Tắt game.
2. Chạy `Install.bat`. File tự tìm thư mục game qua registry của GOG. Nếu không tìm thấy, kéo thư mục game thả lên `Install.bat`.
3. Mở game như bình thường (GOG Galaxy hoặc `Game.exe`) rồi nhấn F1.

Bộ cài từ chối chạy nếu game không phải bản GOG mà gói này được làm cho (`www\data\System.json` versionId 25067903, `www\js\rpg_core.js` SHA-256 `9020B78D...AF7C5B`), nếu `plugins.js` có cấu trúc lạ, hoặc nếu game đang chạy. Dùng chung được với gói tiếng Việt, cài thứ tự nào cũng được: hai gói sửa `plugins.js` bằng cùng một đoạn mã gộp (`plugins-merge.ps1`). Bản gốc được giữ là `www\js\plugins.js.orig` cho đến khi gỡ gói cuối cùng.

### Gỡ cài đặt

Chạy `Uninstall.bat`. Chỉ gỡ trainer. Nếu GOG Galaxy sửa chữa hoặc cập nhật game, `plugins.js` trở về bản gốc và trainer ngừng nạp. Chạy lại `Install.bat`.

### Cài đặt nâng cao

`www\js\plugins\DrakeTrainer.ini` chứa các phím, mức tiền mỗi lần thêm (10.000), mức tiền tối thiểu (9.999.999), số vật phẩm (99), có gồm vật phẩm quan trọng hay không, và ngôn ngữ menu. Sửa bằng Notepad rồi mở lại game. `DrakeTrainer.log` bên cạnh ghi các phím đã nhấn ở lần chạy gần nhất.

### Cảnh báo

- **Save game.** Game lưu những gì trainer đã đổi: tiền, số vật phẩm, và những nơi bạn đến sớm nhờ Xuyên tường. Hãy sao lưu save trước. Save nằm trong `%LOCALAPPDATA%\User Data\Default` (thư mục dùng chung cho mọi game NW.js không đặt tên).
- **Cốt truyện.** Xuyên tường có thể đưa bạn đến nơi trước khi cốt truyện mở. Trainer không bao giờ ghi công tắc (switch) của game, nhưng một cảnh bị bỏ qua có thể không chạy. Dấu vật phẩm cũng hiện cả vật phẩm cốt truyện.
- **Tiền và vật phẩm.** Tiền chỉ tăng, và chỉ đến các mức trên. Một số sự kiện kiểm tra đúng số tiền hay số vật phẩm. Nếu nhiệm vụ bị kẹt, hãy tắt chức năng của trainer.
- **Cập nhật.** "Verify / Repair" của Galaxy hoặc bản cập nhật game khôi phục `plugins.js` và làm mất dòng của trainer. Chạy lại `Install.bat`.
- Tự chịu rủi ro. Chỉ dùng cho chơi đơn.

### Đã thử / Chưa thử

Đã thử trên bản sao của bản GOG (game mới do script thử khởi động, phím thật được gửi vào cửa sổ game, giá trị đọc lại từ game đang chạy). "Đã thử" nghĩa là đã nhấn phím trong game thật.

| Mục | Kết quả |
|---|---|
| Plugin nạp trong NW.js 0.29 và menu vẽ đè lên game | Đã thử. Thấy menu và dòng trạng thái trên màn hình ở cỡ cửa sổ bình thường. F10, F11 và F12 đến được trang game (bản kế hoạch từng lo F10 không đến được) |
| F6 thêm tiền | Đã thử: tiền 0 -> 10.000, và chuỗi tiền mà HUD dùng thành `$10,000` |
| F7 tiền không giới hạn | Đã thử: tiền đặt về 0 được nâng lên 9.999.999 trong chưa đầy một giây. Tắt đi thì tiền giữ nguyên |
| F8 vật phẩm không giới hạn | Đã thử: hai vật phẩm đang có (3 và 2) thành 99 và 99. Vật phẩm chưa có vẫn là 0. Một vật phẩm quan trọng và một vật phẩm ẩn vẫn là 2. Sau khi bị trừ 60, số lượng về lại 99 trong 1,5 giây. Tắt đi thì số 39 vẫn là 39 |
| F9 tốc độ x2 | Đã thử: quãng đường mỗi khung hình 0,0625 -> 0,125, và nhân vật đi 3,75 ô trong một giây khi không bật, 7,5 ô khi bật |
| F10 hiện vật phẩm | Đã thử trên một bản đồ (6 dấu, đặt đúng tại 6 sự kiện vật phẩm mà trainer tìm thấy, menu hiện "(6)"). Ẩn khi đang có sự kiện |
| F11 xuyên tường | Đã thử: tại tường nhân vật không nhúc nhích khi tắt (0 ô) và đi xuyên 2,9 ô khi bật. Đặt vào trong tường rồi tắt, nhân vật được chuyển một ô sang ô trống |
| F12 ngôn ngữ | Đã thử: toàn bộ chữ trong menu đổi sang tiếng Việt và ngược lại, có dấu |
| Bộ cài và bộ gỡ trên thư mục giả với gói tiếng Việt giả lập | Đạt 29 / 29 kiểm tra (cả hai thứ tự cài, cài hai lần, gỡ một gói giữ gói kia, từ chối `rpg_core.js`, `versionId`, `gameTitle` khác, thư mục không có `Game.exe`, `plugins.js` lạ và game đang chạy) |
| Mã gộp `plugins.js` | Đạt 35 / 35 kiểm tra (cả hai thứ tự, gỡ theo thứ tự bất kỳ, khôi phục giống từng byte, CRLF, từ chối cấu trúc hỏng) |
| Thư mục thật (`E:\GOGGalaxy\Treasure of Nadia`) | Đã cài bằng `install.ps1` lên trên gói tiếng Việt đầy đủ, rồi chạy thật một lần. Trainer nạp được, menu hiện ở màn hình tiêu đề bằng tiếng Việt (F12), và F1, F6, F10, F11, F12 đã nhấn và có ghi log. Hiệu ứng trong game chỉ thấy trên bản sao thử. Ở màn hình tiêu đề trainer cố ý bỏ qua F6 và F11. `Game.exe`, `package.json`, `rpg_core.js` và các file của gói tiếng Việt không đổi, `plugins.js` liệt kê `DrakeVI` rồi `DrakeTrainer`, và thư mục save giống như trước |
| Chưa thử | Vị trí menu khi toàn màn hình (F4) và kéo giãn (F3), dùng chuột hoặc tay cầm, lưu và nạp save khi đang bật chức năng, chơi lâu, tốc độ trong lúc có sự kiện (mã bỏ qua sự kiện, chưa chạy thử), tiền không giới hạn ở mọi cửa hàng, dấu vật phẩm ở mọi bản đồ và với vật phẩm cho từ chuỗi script sâu hơn hai sự kiện chung, mở từ shortcut GOG Galaxy, phiên bản game khác |
