# Meganoid Trainer v1 (GOG build, v2.2.3)

English first, Tiếng Việt bên dưới.

## English

An in-game trainer for **Meganoid 2017** (Orangepixel), GOG version. Press **F9** in the game to show or hide the menu. The trainer does not change `Meganoid.exe`, `Meganoid.jar` or `runtime\`. It adds one small jar and changes one line-set in `app\Meganoid.json`.

### Keys

| Key | What it does |
|---|---|
| F9 | Show or hide the trainer menu |
| F1 | God mode. Hits are ignored and lives stay full |
| F2 | +100 diamonds (up to 999). One press |
| F3 | Unlimited diamonds (kept at 999). Only the in-run diamonds. Your career total is not touched |
| F4 | Unlimited jump. You can jump again in the air as often as you like |
| F5 | Unlimited items. Detonators, zapper, EMP, plasma gun, rocket launcher and flare sticks are kept full |
| F6 | Speed x2. Your walking speed doubles. Enemies keep their speed |
| F7 | Show hidden items (classic visor effect) and lights on in dark levels. The game has no map, so this is the closest match to "show all items on the map" |
| F8 | Full heal. One press |
| F12 | Write a status block to `MeganoidTrainer\meganoid_trainer.log` |

F11 is not used. The Vietnamese pack uses F11 for its VI / EN switch. The menu text is English only.

Keys work only inside a level. In menus the trainer only shows its menu. Toggles show as ON or off in the menu, and a short line at the bottom left shows what is on.

### Install

1. Close the game (and do not run it from GOG Galaxy while you install).
2. Run `Install.bat`. It finds the game through the GOG registry key. If it does not, drag the game folder onto `Install.bat`.
3. Start the game as usual (Galaxy shortcut or `Meganoid.exe`). Press F9.

The installer refuses to run if `Meganoid.jar` is not the GOG v2.2.3 build (SHA-256 `84D888AB...C75738`), or if the game is running. It works together with the Vietnamese pack in either order.

### Uninstall

Run `Uninstall.bat`. It removes only the trainer. The Vietnamese pack stays as it is. If GOG Galaxy repairs or updates the game, `app\Meganoid.json` goes back to the original and the trainer stops loading. Run `Install.bat` again.

### Settings

`MeganoidTrainer\meganoid_trainer.ini` in the game folder:

- `speed_mode=1` (default): F6 doubles only your walking speed.
- `speed_mode=2`: F6 runs the whole game twice per frame (enemies too).
- `money_cap=999`: the most diamonds F2 and F3 set.

### Warnings

- **Saves.** Cheated lives, diamonds and items are written into your run save when the game saves. Back up `C:\Users\<you>\.prefs\meganoid2017` and `meganoid2017svg` first if you care about your progress.
- **Steam.** If Steam is running and logged in while you play, cheating could unlock Steam achievements. The GOG build has no Galaxy achievements in the game code.
- Do not start the game with the `epic_cheat` argument: the game uses F2 for itself in that mode.
- Use at your own risk. This is for single-player fun.

### Tested / Not tested

Tested on a scratch copy of the GOG build (Galaxy running), plus one real start in the game folder. "Tried" means I pressed the key in the real game and read the log or the screen.

| Item | Result |
|---|---|
| Start with the trainer | Works. Log: `hook installed`, then `first frame hooked` |
| F9 menu and the status line | Tried, seen on screen |
| F1 god mode | Tried. A forced hit (`hitMe`) was blocked and lives stayed 3/3. **Not tried against a real enemy, spike, pit or crush** |
| F2 +100 diamonds | Tried: 0 -> 100 |
| F3 unlimited diamonds | Tried: HUD showed 999 and went back to 999 after the value was set to 5 |
| F4 unlimited jump | Tried: the log counted two extra air jumps after the first. Height gain was not measured cleanly |
| F5 unlimited items | Tried: inventory filled to the caps. **Firing the weapons was not tried** |
| F6 speed x2 | Tried and measured: 1.5 -> 3.0 pixels per frame (player only). Mode 2 also measured about x2 per displayed frame |
| F7 show hidden items and lights | Flags tried (visor item set, dark flag cleared). **No hidden item or dark level was seen** |
| F8 full heal | Tried: 1 -> 3 lives |
| F12 log | Tried |
| Installer, both orders with a simulated Vietnamese pack | 17 of 17 checks passed on a fake folder |
| Renamed exe (`MeganoidTrainer.exe` + `app\MeganoidTrainer.json`) | Works, but the shipped route is the json route |
| Real folder start | Menu, F1, F2, F3, F5, F7, F8, F9, F12 tried. In that run the jump key did not move the player (cause not found, the player also did not walk away from the start), so F4 and F6 were measured on the scratch copy only |
| Not tested | GOG Galaxy closed, other game versions, gamepad, Steam running, long play sessions, F7 on the secret items, saving and loading a cheated run |

## Tiếng Việt

Trainer trong game cho **Meganoid 2017** (Orangepixel), bản GOG. Nhấn **F9** trong game để hiện hoặc ẩn menu. Trainer không sửa `Meganoid.exe`, `Meganoid.jar` hay `runtime\`. Nó thêm một file jar nhỏ và sửa một phần trong `app\Meganoid.json`.

### Phím

| Phím | Chức năng |
|---|---|
| F9 | Hiện / ẩn menu trainer |
| F1 | Bất tử. Bỏ qua mọi đòn đánh, máu luôn đầy |
| F2 | +100 kim cương (tối đa 999). Nhấn một lần |
| F3 | Kim cương vô hạn (giữ ở 999). Chỉ tính kim cương trong lượt chơi, tổng kim cương sự nghiệp không đổi |
| F4 | Nhảy vô hạn. Nhảy lại trên không bao nhiêu lần cũng được |
| F5 | Vật phẩm vô hạn. Bom, súng điện, EMP, súng plasma, tên lửa và pháo sáng luôn đầy |
| F6 | Tốc độ x2. Tốc độ đi bộ của bạn gấp đôi, kẻ địch giữ nguyên |
| F7 | Hiện vật phẩm ẩn (hiệu ứng kính classic) và bật đèn ở màn tối. Game không có bản đồ nên đây là chức năng gần nhất với "hiện mọi vật phẩm trên bản đồ" |
| F8 | Hồi đầy máu. Nhấn một lần |
| F12 | Ghi trạng thái vào `MeganoidTrainer\meganoid_trainer.log` |

Không dùng F11 vì gói tiếng Việt dùng F11 để đổi VI / EN. Menu trainer chỉ có tiếng Anh.

Phím chỉ có tác dụng khi đang trong màn chơi. Ở menu game, trainer chỉ hiện menu của nó.

### Cài đặt

1. Tắt game.
2. Chạy `Install.bat`. File tự tìm thư mục game qua registry của GOG. Nếu không tìm thấy, kéo thư mục game thả lên `Install.bat`.
3. Mở game như bình thường (shortcut Galaxy hoặc `Meganoid.exe`) rồi nhấn F9.

Bộ cài từ chối chạy nếu `Meganoid.jar` không phải bản GOG v2.2.3 (SHA-256 `84D888AB...C75738`) hoặc nếu game đang chạy. Dùng chung được với gói tiếng Việt, cài thứ tự nào cũng được.

### Gỡ cài đặt

Chạy `Uninstall.bat`. Chỉ gỡ trainer, gói tiếng Việt giữ nguyên. Nếu GOG Galaxy sửa chữa hoặc cập nhật game, `app\Meganoid.json` trở về bản gốc và trainer ngừng nạp. Chạy lại `Install.bat`.

### Cài đặt nâng cao

`MeganoidTrainer\meganoid_trainer.ini` trong thư mục game:

- `speed_mode=1` (mặc định): F6 chỉ nhân đôi tốc độ đi bộ của bạn.
- `speed_mode=2`: F6 chạy cả game hai lần mỗi khung hình (kẻ địch cũng nhanh gấp đôi).
- `money_cap=999`: số kim cương tối đa F2 và F3 đặt.

### Cảnh báo

- **Save game.** Máu, kim cương và vật phẩm đã gian lận sẽ được ghi vào save khi game lưu. Hãy sao lưu `C:\Users\<tên bạn>\.prefs\meganoid2017` và `meganoid2017svg` trước nếu bạn quan tâm tiến độ.
- **Steam.** Nếu Steam đang chạy và đăng nhập khi bạn chơi, gian lận có thể mở thành tựu Steam. Bản GOG không có thành tựu Galaxy trong mã game.
- Đừng mở game với tham số `epic_cheat`: ở chế độ đó game tự dùng F2.
- Tự chịu rủi ro. Chỉ dùng cho chơi đơn.

### Đã thử / Chưa thử

Đã thử trên bản sao của bản GOG (Galaxy đang chạy) và một lần chạy thật trong thư mục game. "Đã thử" nghĩa là đã nhấn phím trong game thật và đọc log hoặc màn hình.

| Mục | Kết quả |
|---|---|
| Khởi động với trainer | Chạy được. Log: `hook installed`, rồi `first frame hooked` |
| Menu F9 và dòng trạng thái | Đã thử, thấy trên màn hình |
| F1 bất tử | Đã thử. Một đòn đánh ép buộc (`hitMe`) bị chặn, máu giữ 3/3. **Chưa thử với kẻ địch, gai, hố hay vật nghiền thật** |
| F2 +100 kim cương | Đã thử: 0 -> 100 |
| F3 kim cương vô hạn | Đã thử: HUD hiện 999 và quay lại 999 sau khi đặt về 5 |
| F4 nhảy vô hạn | Đã thử: log đếm được hai lần nhảy thêm trên không. Chưa đo độ cao sạch |
| F5 vật phẩm vô hạn | Đã thử: kho đồ đầy đến mức tối đa. **Chưa thử bắn vũ khí** |
| F6 tốc độ x2 | Đã thử và đo: 1,5 -> 3,0 pixel mỗi khung hình (chỉ người chơi). Chế độ 2 cũng đo được khoảng x2 |
| F7 hiện vật phẩm ẩn và đèn | Đã thử cờ (đặt kính, tắt cờ tối). **Chưa thấy vật phẩm ẩn hay màn tối nào** |
| F8 hồi máu | Đã thử: 1 -> 3 mạng |
| F12 log | Đã thử |
| Bộ cài, cả hai thứ tự với gói tiếng Việt giả lập | Đạt 17 / 17 kiểm tra trên thư mục giả |
| Đổi tên exe (`MeganoidTrainer.exe` + `app\MeganoidTrainer.json`) | Chạy được, nhưng bản phát hành dùng cách sửa json |
| Chạy thật trong thư mục game | Đã thử menu, F1, F2, F3, F5, F7, F8, F9, F12. Trong lần chạy đó phím nhảy không làm nhân vật nhảy (chưa tìm ra nguyên nhân), nên F4 và F6 chỉ được đo trên bản sao |
| Chưa thử | Tắt GOG Galaxy, phiên bản game khác, tay cầm, Steam đang chạy, chơi lâu, F7 với vật phẩm bí mật, lưu và nạp lại save đã gian lận |
