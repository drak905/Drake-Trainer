# Space Grunts Trainer v1 (GOG build, v1.7.5)

English first, Tiếng Việt bên dưới.

## English

An in-game trainer for **Space Grunts** (Orangepixel), GOG version. Press **F9** in the game to show or hide the menu. The trainer does not change `spacegrunts.exe`, `spacegrunts.dat` or `jre\`. It adds one small jar and changes one file, `config.json`.

Space Grunts is a turn-based game. It has no money, no jumping and no walking speed, so three of the usual trainer features are mapped to the closest thing the game has (see the table).

### Keys

| Key | What it does |
|---|---|
| F9 | Show or hide the trainer menu |
| F1 | God mode. Every hit is ignored and your life stays full |
| F2 | "Add money". One press: +1 level-up point (spend it on health or a weapon upgrade) and +2 key cards. The game has no money |
| F3 | Unlimited ammo, key cards and items. Shells, frags and plasma stay at 99. Key cards stay at 9 or more. Eight items stay on for good: small absorber, big absorber, shot doubler, triple shot, battle suit, super regen, gas mask, invisibility. Press F3 again to switch the items off (ammo and key cards keep what they have) |
| F4 | "Unlimited jump". The game has no jump, so this keeps a **teleporter** and a **home beacon** in your bag. Use the teleporter as often as you like to beam back to the last beacon (or your start point) |
| F5 | "Speed x2". The game has no walking speed, so you get an extra turn: the monsters move only every second round, so you act twice per monster move |
| F6 | Show the whole map. Lights the whole level and turns on the atlas effect, so the map screen (key M) shows the level layout |
| F8 | Full heal. One press |
| F12 | Write a status block to `SpaceGruntsTrainer\spacegrunts_trainer.log` |

F7 and F10 are not used. F11 is not used: the Vietnamese pack uses F11 for its VI / EN switch. The menu text is English only.

The keys work only while you are playing a level (not in menus, the pause menu or a pop-up). Toggles show as ON or off in the menu, and a short line at the bottom left shows what is on.

### Install

1. Close the game.
2. Run `Install.bat`. It finds the game through the GOG registry key. If it does not, drag the game folder onto `Install.bat`.
3. Start the game as usual (GOG Galaxy or `spacegrunts.exe`). Press F9.

The installer refuses to run if `spacegrunts.dat` is not the GOG v1.7.5 build (SHA-256 `BF9FFDD2...074016`), if `config.json` has an unknown layout, or if the game is running. It works together with the Vietnamese pack in either order: both packs edit `config.json` with the same merge code (`config-merge.ps1`). The trainer jar goes at the end of `classPath`, the Vietnamese jar goes at the front.

### Uninstall

Run `Uninstall.bat`. It removes only the trainer. The Vietnamese pack stays as it is. If GOG Galaxy repairs or updates the game, `config.json` goes back to the original and the trainer stops loading. Run `Install.bat` again.

### Settings

`SpaceGruntsTrainer\spacegrunts_trainer.ini` in the game folder has one setting, `dev=0`. Leave it at 0 (1 turns on a developer command file).

### Warnings

- **Saves.** Cheated life, ammo, key cards and items are written into your saved run when the game saves. The game deletes the saved run when your character dies. Back up `%APPDATA%\spacegrunts` and `%APPDATA%\spacegruntssavedgame` first if you care about your progress.
- **Steam.** The GOG build uploads nothing. If you run a Steam build of the same game, cheating might unlock achievements or send scores. This pack is made for the GOG build only.
- Use at your own risk. This is for single-player fun.

### Tested / Not tested

Tested on a scratch copy of the GOG build with GOG Galaxy running (windowed 1080x720, character Captain, level 1), then one real start in the game folder. "Tried" means I pressed the key in the real game and read the log or the screen.

| Item | Result |
|---|---|
| Start with the trainer (second jar in `classPath`, new `mainClass`) | Works. Log: `hook installed`, then `first frame hooked` |
| F9 menu and the status line | Tried, seen on screen |
| F1 god mode | Tried. A forced hit of 3 did nothing (life stayed 18/18). A hit of 1 with F1 off took 1 life (18 -> 17). **Not tried against a real monster, acid, radiation, explosion or web** |
| F2 | Tried: level-up points 0 -> 1, key cards 0 -> 2. **Spending the point was not tried** |
| F3 | Tried: ammo 0/0/0 -> 99/99/99, key cards 0 -> 9, the eight items showed 100 (permanent). Switching off cleared the items. **Not tried: shooting with the ammo, opening a door with the key cards, getting hit with the absorbers on** |
| F4 | Tried: teleporter and beacon were put in the bag. After walking 2 tiles, using the teleporter moved the hero back to the start, and a new teleporter was in the bag at once. **Not tried with a beacon placed on another tile** |
| F5 | Tried: 6 turns with F5 on skipped the monster round 3 times (every second round). **Not tried with monsters in view, so the real effect on monsters is not shown** |
| F6 | Tried: the map screen showed more of the level layout after F6 (screenshots in the report). **Item markers were not seen on the map. Secret rooms were not checked** |
| F8 full heal | Tried: 17 -> 18 |
| F12 log | Tried |
| Installer and uninstaller on a fake folder with a simulated Vietnamese pack | 27 of 27 checks passed (both install orders, installing twice, removing one pack and keeping the other, refusing a wrong `spacegrunts.dat`, an unknown `mainClass` and a folder without the game) |
| Real folder | See the report: one real start with the trainer installed |
| Not tested | Fullscreen (the overlay scales with the window height, only 1080x720 was seen), other characters, later levels, GOG Galaxy closed, Steam build, gamepad, other game versions, starting from the Galaxy shortcut, long play sessions, saving and loading a cheated run |

## Tiếng Việt

Trainer trong game cho **Space Grunts** (Orangepixel), bản GOG. Nhấn **F9** trong game để hiện hoặc ẩn menu. Trainer không sửa `spacegrunts.exe`, `spacegrunts.dat` hay `jre\`. Nó thêm một file jar nhỏ và sửa một file là `config.json`.

Space Grunts là game theo lượt. Game không có tiền, không có nhảy và không có tốc độ đi bộ, nên ba chức năng quen thuộc được gán cho thứ gần nhất mà game có (xem bảng).

### Phím

| Phím | Chức năng |
|---|---|
| F9 | Hiện / ẩn menu trainer |
| F1 | Bất tử. Mọi đòn đánh bị bỏ qua, máu luôn đầy |
| F2 | "Thêm tiền". Nhấn một lần: +1 điểm lên cấp (dùng để nâng máu hoặc vũ khí) và +2 thẻ khóa. Game không có tiền |
| F3 | Đạn, thẻ khóa và vật phẩm vô hạn. Đạn shell, frag, plasma giữ ở 99. Thẻ khóa giữ từ 9 trở lên. Tám vật phẩm luôn bật: small absorber, big absorber, shot doubler, triple shot, battle suit, super regen, gas mask, invisibility. Nhấn F3 lần nữa để tắt vật phẩm (đạn và thẻ khóa giữ nguyên số đang có) |
| F4 | "Nhảy vô hạn". Game không có nhảy, nên phím này luôn giữ trong túi một **teleporter** và một **home beacon**. Dùng teleporter bao nhiêu lần cũng được để dịch chuyển về beacon gần nhất (hoặc điểm xuất phát) |
| F5 | "Tốc độ x2". Game không có tốc độ đi bộ, nên bạn được thêm một lượt: quái chỉ di chuyển mỗi vòng thứ hai, bạn hành động hai lần cho mỗi lần quái di chuyển |
| F6 | Hiện toàn bộ bản đồ. Chiếu sáng cả màn và bật hiệu ứng atlas, nên màn hình bản đồ (phím M) hiện bố cục cả màn |
| F8 | Hồi đầy máu. Nhấn một lần |
| F12 | Ghi trạng thái vào `SpaceGruntsTrainer\spacegrunts_trainer.log` |

Không dùng F7 và F10. Không dùng F11 vì gói tiếng Việt dùng F11 để đổi VI / EN. Menu trainer chỉ có tiếng Anh.

Phím chỉ có tác dụng khi bạn đang chơi trong màn (không phải menu, menu tạm dừng hay hộp thông báo). Trạng thái hiện ON hoặc off trong menu, và một dòng ngắn ở góc dưới bên trái cho biết chức năng nào đang bật.

### Cài đặt

1. Tắt game.
2. Chạy `Install.bat`. File tự tìm thư mục game qua registry của GOG. Nếu không tìm thấy, kéo thư mục game thả lên `Install.bat`.
3. Mở game như bình thường (GOG Galaxy hoặc `spacegrunts.exe`) rồi nhấn F9.

Bộ cài từ chối chạy nếu `spacegrunts.dat` không phải bản GOG v1.7.5 (SHA-256 `BF9FFDD2...074016`), nếu `config.json` có cấu trúc lạ, hoặc nếu game đang chạy. Dùng chung được với gói tiếng Việt, cài thứ tự nào cũng được: hai gói sửa `config.json` bằng cùng một đoạn mã gộp (`config-merge.ps1`). Jar trainer nằm cuối `classPath`, jar tiếng Việt nằm đầu.

### Gỡ cài đặt

Chạy `Uninstall.bat`. Chỉ gỡ trainer, gói tiếng Việt giữ nguyên. Nếu GOG Galaxy sửa chữa hoặc cập nhật game, `config.json` trở về bản gốc và trainer ngừng nạp. Chạy lại `Install.bat`.

### Cài đặt nâng cao

`SpaceGruntsTrainer\spacegrunts_trainer.ini` trong thư mục game chỉ có một mục là `dev=0`. Hãy để 0 (số 1 bật file lệnh dành cho lập trình viên).

### Cảnh báo

- **Save game.** Máu, đạn, thẻ khóa và vật phẩm đã gian lận sẽ được ghi vào save của lượt chơi khi game lưu. Game xóa save lượt chơi khi nhân vật chết. Hãy sao lưu `%APPDATA%\spacegrunts` và `%APPDATA%\spacegruntssavedgame` trước nếu bạn quan tâm tiến độ.
- **Steam.** Bản GOG không gửi gì lên mạng. Nếu bạn chạy bản Steam của game này, gian lận có thể mở thành tựu hoặc gửi điểm. Gói này chỉ làm cho bản GOG.
- Tự chịu rủi ro. Chỉ dùng cho chơi đơn.

### Đã thử / Chưa thử

Đã thử trên bản sao của bản GOG khi GOG Galaxy đang chạy (cửa sổ 1080x720, nhân vật Captain, màn 1), sau đó một lần chạy thật trong thư mục game. "Đã thử" nghĩa là đã nhấn phím trong game thật và đọc log hoặc màn hình.

| Mục | Kết quả |
|---|---|
| Khởi động với trainer (jar thứ hai trong `classPath`, `mainClass` mới) | Chạy được. Log: `hook installed`, rồi `first frame hooked` |
| Menu F9 và dòng trạng thái | Đã thử, thấy trên màn hình |
| F1 bất tử | Đã thử. Một đòn ép buộc 3 máu không có tác dụng (máu giữ 18/18). Một đòn 1 máu khi tắt F1 thì trừ 1 máu (18 -> 17). **Chưa thử với quái, axit, bức xạ, vụ nổ hay mạng nhện thật** |
| F2 | Đã thử: điểm lên cấp 0 -> 1, thẻ khóa 0 -> 2. **Chưa thử tiêu điểm đó** |
| F3 | Đã thử: đạn 0/0/0 -> 99/99/99, thẻ khóa 0 -> 9, tám vật phẩm hiện 100 (vĩnh viễn). Tắt đi thì vật phẩm được xóa. **Chưa thử: bắn bằng đạn đó, mở cửa bằng thẻ khóa, bị đánh khi bật absorber** |
| F4 | Đã thử: teleporter và beacon được đưa vào túi. Sau khi đi 2 ô, dùng teleporter đưa nhân vật về điểm xuất phát, và một teleporter mới có ngay trong túi. **Chưa thử với beacon đặt ở ô khác** |
| F5 | Đã thử: 6 lượt khi bật F5 bỏ qua vòng quái 3 lần (cứ vòng thứ hai). **Chưa thử khi có quái trong tầm nhìn nên chưa thấy tác dụng thật lên quái** |
| F6 | Đã thử: màn hình bản đồ hiện thêm bố cục màn sau khi nhấn F6 (ảnh chụp trong báo cáo). **Chưa thấy dấu vật phẩm trên bản đồ. Chưa kiểm tra phòng bí mật** |
| F8 hồi máu | Đã thử: 17 -> 18 |
| F12 log | Đã thử |
| Bộ cài và bộ gỡ trên thư mục giả với gói tiếng Việt giả lập | Đạt 27 / 27 kiểm tra (cả hai thứ tự cài, cài hai lần, gỡ một gói giữ gói kia, từ chối `spacegrunts.dat` sai, `mainClass` lạ và thư mục không có game) |
| Thư mục thật | Xem báo cáo: một lần chạy thật với trainer đã cài |
| Chưa thử | Toàn màn hình (lớp phủ co giãn theo chiều cao cửa sổ, chỉ thấy ở 1080x720), nhân vật khác, các màn sau, tắt GOG Galaxy, bản Steam, tay cầm, phiên bản game khác, mở từ shortcut Galaxy, chơi lâu, lưu và nạp lại save đã gian lận |
