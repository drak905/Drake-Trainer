# Space Grunts 2 Trainer v1 (GOG build, v2.0.1b)

English first, Tiếng Việt bên dưới.

## English

An in-game trainer for **Space Grunts 2** (Orangepixel), GOG version. Press **F9** in the game to show or hide the menu. The trainer does not change `spacegrunts2.exe`, `spacegrunts2.dat` or `jre\`. It adds one small jar and changes one file, `config.json`.

Space Grunts 2 is a turn-based card game. It has no money, no jumping and no walking speed, so some of the usual trainer features are mapped to the closest thing the game has (see the table).

### Keys

| Key | What it does |
|---|---|
| F9 | Show or hide the trainer menu |
| F1 | God mode. Your health is set to 999 while it is on, so hits do nothing. Switching it off puts your real health bar back (full). It pauses by itself when you are within 3 tiles of a level exit, so the game's save at the end of a level holds your real values |
| F2 | "Add money". One press = one level-up (the game's own level-up: +1 skill point, +1 to attack, defense and tech). The game has no money. Works on the map only |
| F3 | Unlimited cards, items and keys. Every card in your deck and bag is marked "999" (the game's own never-used-up value), and the red and blue keys stay on. Switching it off sets the cards back to their normal use counts |
| F4 | "Unlimited jump". The game has no jump, so this puts a **Teleport** card and a **Beam Out** card at the top of your deck and keeps them from being used up. They show up in your hand in a card fight |
| F5 | "Speed x2". The game has no walking speed. On the map the monsters move only every second step, so you move twice per monster move. In a card fight you may play 2 cards in your first turn of each round |
| F6 | Show the whole level. The map and monsters of the level are revealed once the key is pressed (and again every second or so) |
| F8 | Full heal. One press |
| F12 | Write a status block to `SpaceGrunts2Trainer\spacegrunts2_trainer.log` |

F7 and F10 are not used. F11 is not used: the Vietnamese pack uses F11 for its VI / EN switch. The menu text is English only.

Do not bind F1 to F12 to game actions in the game's own key setup screen, or the keys will do both.

### Install

1. Close the game.
2. Run `Install.bat`. It finds the game through the GOG registry key. If it does not, drag the game folder onto `Install.bat`.
3. Start the game as usual (GOG Galaxy or `spacegrunts2.exe`). Press F9.

The installer refuses to run if `spacegrunts2.dat` is not the GOG v2.0.1b build (SHA-256 `0E32B249...DCCB27`), if `config.json` has an unknown layout, or if the game is running. It works together with the Vietnamese pack in either order: both packs edit `config.json` with the same merge code (`config-merge.ps1`). The trainer jar goes at the end of `classPath`, the Vietnamese jar goes at the front.

### Uninstall

Run `Uninstall.bat`. It removes only the trainer. The Vietnamese pack stays as it is. If GOG Galaxy repairs or updates the game, `config.json` goes back to the original and the trainer stops loading. Run `Install.bat` again.

### Settings

`SpaceGrunts2Trainer\spacegrunts2_trainer.ini` in the game folder has one setting, `dev=0`. Leave it at 0 (1 turns on a developer command file).

### Warnings

- **Saves.** The game saves your run when a level ends. Cheated values are saved with it: skill points, level, and cards at the "999" count. F1 is paused near the exit so the saved health is real. Back up `%APPDATA%\SpaceGrunts2` and `%USERPROFILE%\.prefs\SpaceGrunts2svg1` first if you care about your progress.
- **Newsletter pop-up.** This is the game's own behaviour, the trainer leaves it alone. On the third normal exit the game shows an e-mail sign-up box and waits until you close it. The counter is a file shared by all Orangepixel games: `%USERPROFILE%\.prefs\com.orangepixel.net.gamessub`.
- **Steam.** This game build uploads nothing from GOG. This pack is made for the GOG build only.
- **Card limit.** F3 cards never leave your hand, so a long chain of "+1 card" cards could fill the game's 8 card slots. The trainer closes your turn after 6 cards to stop the crash.
- Use at your own risk. This is for single-player fun.

### Tested / Not tested

Tested on a scratch copy of the GOG build with GOG Galaxy running (windowed, character Roak, level 1). "Tried" means I pressed the key in the real game and read the log or the screen.

| Item | Result |
|---|---|
| Start with the trainer (second jar in `classPath`, new `mainClass`) | Works. Log: `hook installed`, then `first frame hooked` |
| F9 menu and the status line | Tried, seen on screen |
| F1 god mode | Tried: a forced 50-damage hit was wiped at once (health stayed 999/999). A real monster hit in a card fight (1 damage) was wiped too. Switching off gave 24/24 back. Going near an exit paused it (logged), and the level-end save then held real values (saved energy 24, level 2, skill points 1) |
| F2 | Tried: level 1 -> 2, skill points 0 -> 1, attack/defense/tech 3/2/1 -> 4/3/2 |
| F3 | Tried: every card in deck showed 999, both keys on, a card played in a fight stayed in hand |
| F4 | Tried: Teleport and Beam Out cards were put at the top of the deck and were in the next fight's hand. Playing Beam Out ended the fight and the card stayed in hand. **Playing the Teleport card was tried once: the fight ended and the card stayed in hand, but where the hero landed was not checked** |
| F5 | Tried on the map: the monster round was skipped every second step. Tried in a fight: 2 cards could be played in the first turn. **Not tried with monsters in view on the map** |
| F6 | Tried: 2267 tiles of the level were revealed, the mini map and a monster showed up on screen |
| F8 full heal | Tried: the toast appeared. **Healing from low health was not tried** |
| F12 log | Tried |
| A crash found and fixed | F3 + F5 cards chain past the game's 8 card slots (ArrayIndexOutOfBounds). Now one extra card per round and a cap of 6 cards |
| Installer and uninstaller on a fake folder with a simulated Vietnamese pack | 27 of 27 checks passed (both install orders, installing twice, removing one pack and keeping the other, refusing a wrong `spacegrunts2.dat`, an unknown `mainClass` and a folder without the game) |
| Real folder (`E:\GOGGalaxy\SpaceGrunts2`) | Installed with `install.ps1`, then one real start: the hook loaded, the menu showed, F1 to F6, F8 and F12 were pressed and logged. That start stayed on the main menu, so the in-level effects were seen on the scratch copy only. `spacegrunts2.exe` and `spacegrunts2.dat` were unchanged, saves and the newsletter file were the same afterwards |
| Not tested | Fullscreen, other characters (only Roak), later levels and other planets, a real monster hit with F1 on in a long fight, where the Teleport card lands the hero, item markers on the map, challenges and daily game, GOG Galaxy closed, gamepad, other game versions, starting from the Galaxy shortcut, long play sessions, loading a cheated save |

## Tiếng Việt

Trainer trong game cho **Space Grunts 2** (Orangepixel), bản GOG. Nhấn **F9** trong game để hiện hoặc ẩn menu. Trainer không sửa `spacegrunts2.exe`, `spacegrunts2.dat` hay `jre\`. Nó thêm một file jar nhỏ và sửa một file là `config.json`.

Space Grunts 2 là game thẻ bài theo lượt. Game không có tiền, không có nhảy và không có tốc độ đi bộ, nên một số chức năng quen thuộc được gán cho thứ gần nhất mà game có (xem bảng).

### Phím

| Phím | Chức năng |
|---|---|
| F9 | Hiện / ẩn menu trainer |
| F1 | Bất tử. Máu được đặt 999 khi bật, nên mọi đòn đánh vô hiệu. Tắt đi thì thanh máu thật quay lại (đầy). Phím tự tạm dừng khi bạn ở trong 3 ô quanh lối ra của màn, để lần lưu cuối màn của game giữ giá trị thật |
| F2 | "Thêm tiền". Nhấn một lần = lên một cấp (cách lên cấp của game: +1 điểm kỹ năng, +1 tấn công, phòng thủ và công nghệ). Game không có tiền. Chỉ dùng được trên bản đồ |
| F3 | Thẻ, vật phẩm và chìa khóa vô hạn. Mọi thẻ trong bộ bài và túi được đặt "999" (giá trị không bao giờ hết của game), chìa đỏ và chìa xanh luôn có. Tắt đi thì thẻ về số lần dùng bình thường |
| F4 | "Nhảy vô hạn". Game không có nhảy, nên phím này đặt một thẻ **Teleport** và một thẻ **Beam Out** lên đầu bộ bài và không cho chúng hết. Chúng xuất hiện trong tay khi vào trận đánh bài |
| F5 | "Tốc độ x2". Game không có tốc độ đi bộ. Trên bản đồ quái chỉ di chuyển mỗi bước thứ hai, nên bạn đi hai bước cho mỗi lần quái di chuyển. Trong trận đánh bài, ở lượt đầu của mỗi vòng bạn được đánh 2 thẻ |
| F6 | Hiện toàn bộ màn chơi. Bản đồ và quái của màn được hé lộ khi nhấn (và lặp lại mỗi giây hoặc hơn) |
| F8 | Hồi đầy máu. Nhấn một lần |
| F12 | Ghi trạng thái vào `SpaceGrunts2Trainer\spacegrunts2_trainer.log` |

Không dùng F7 và F10. Không dùng F11 vì gói tiếng Việt dùng F11 để đổi VI / EN. Menu trainer chỉ có tiếng Anh.

Đừng gán F1 đến F12 cho hành động game trong màn hình cài phím của game, nếu không phím sẽ làm cả hai việc.

### Cài đặt

1. Tắt game.
2. Chạy `Install.bat`. File tự tìm thư mục game qua registry của GOG. Nếu không tìm thấy, kéo thư mục game thả lên `Install.bat`.
3. Mở game như bình thường (GOG Galaxy hoặc `spacegrunts2.exe`) rồi nhấn F9.

Bộ cài từ chối chạy nếu `spacegrunts2.dat` không phải bản GOG v2.0.1b (SHA-256 `0E32B249...DCCB27`), nếu `config.json` có cấu trúc lạ, hoặc nếu game đang chạy. Dùng chung được với gói tiếng Việt, cài thứ tự nào cũng được: hai gói sửa `config.json` bằng cùng một đoạn mã gộp (`config-merge.ps1`). Jar trainer nằm cuối `classPath`, jar tiếng Việt nằm đầu.

### Gỡ cài đặt

Chạy `Uninstall.bat`. Chỉ gỡ trainer, gói tiếng Việt giữ nguyên. Nếu GOG Galaxy sửa chữa hoặc cập nhật game, `config.json` trở về bản gốc và trainer ngừng nạp. Chạy lại `Install.bat`.

### Cài đặt nâng cao

`SpaceGrunts2Trainer\spacegrunts2_trainer.ini` trong thư mục game chỉ có một mục là `dev=0`. Hãy để 0 (số 1 bật file lệnh dành cho lập trình viên).

### Cảnh báo

- **Save game.** Game lưu lượt chơi khi kết thúc một màn. Giá trị gian lận được lưu theo: điểm kỹ năng, cấp độ và thẻ ở mức "999". F1 tạm dừng gần lối ra nên máu được lưu là máu thật. Hãy sao lưu `%APPDATA%\SpaceGrunts2` và `%USERPROFILE%\.prefs\SpaceGrunts2svg1` trước nếu bạn quan tâm tiến độ.
- **Hộp đăng ký bản tin.** Đây là hành vi của chính game, trainer không đụng tới. Ở lần thoát bình thường thứ ba, game hiện hộp đăng ký e-mail và chờ đến khi bạn đóng. Bộ đếm là một file dùng chung cho mọi game Orangepixel: `%USERPROFILE%\.prefs\com.orangepixel.net.gamessub`.
- **Steam.** Gói này chỉ làm cho bản GOG.
- **Giới hạn thẻ.** Thẻ F3 không rời khỏi tay, nên một chuỗi thẻ "+1 thẻ" dài có thể lấp đầy 8 ô thẻ của game. Trainer đóng lượt sau 6 thẻ để tránh bị crash.
- Tự chịu rủi ro. Chỉ dùng cho chơi đơn.

### Đã thử / Chưa thử

Đã thử trên bản sao của bản GOG khi GOG Galaxy đang chạy (cửa sổ, nhân vật Roak, màn 1). "Đã thử" nghĩa là đã nhấn phím trong game thật và đọc log hoặc màn hình.

| Mục | Kết quả |
|---|---|
| Khởi động với trainer (jar thứ hai trong `classPath`, `mainClass` mới) | Chạy được. Log: `hook installed`, rồi `first frame hooked` |
| Menu F9 và dòng trạng thái | Đã thử, thấy trên màn hình |
| F1 bất tử | Đã thử: một đòn ép buộc 50 sát thương bị xóa ngay (máu giữ 999/999). Một đòn thật của quái trong trận đánh bài (1 sát thương) cũng bị xóa. Tắt đi trả lại 24/24. Đến gần lối ra thì tạm dừng (có ghi log), và lần lưu cuối màn giữ giá trị thật (lưu energy 24, cấp 2, điểm kỹ năng 1) |
| F2 | Đã thử: cấp 1 -> 2, điểm kỹ năng 0 -> 1, tấn công/phòng thủ/công nghệ 3/2/1 -> 4/3/2 |
| F3 | Đã thử: mọi thẻ trong bộ bài hiện 999, cả hai chìa khóa bật, thẻ đã đánh trong trận vẫn ở trong tay |
| F4 | Đã thử: thẻ Teleport và Beam Out được đặt lên đầu bộ bài và có trong tay ở trận sau. Đánh thẻ Beam Out kết thúc trận và thẻ vẫn ở trong tay. **Đã đánh thẻ Teleport một lần: trận kết thúc và thẻ vẫn ở trong tay, nhưng chưa kiểm tra nhân vật đáp xuống đâu** |
| F5 | Đã thử trên bản đồ: vòng quái bị bỏ qua mỗi bước thứ hai. Đã thử trong trận: đánh được 2 thẻ ở lượt đầu. **Chưa thử trên bản đồ khi có quái trong tầm nhìn** |
| F6 | Đã thử: 2267 ô của màn được hé lộ, mini map và một con quái hiện trên màn hình |
| F8 hồi máu | Đã thử: thông báo hiện ra. **Chưa thử hồi máu từ lúc máu thấp** |
| F12 log | Đã thử |
| Lỗi crash đã tìm và sửa | Chuỗi thẻ F3 + F5 vượt 8 ô thẻ của game (ArrayIndexOutOfBounds). Giờ chỉ thêm một thẻ mỗi vòng và giới hạn 6 thẻ |
| Bộ cài và bộ gỡ trên thư mục giả với gói tiếng Việt giả lập | Đạt 27 / 27 kiểm tra (cả hai thứ tự cài, cài hai lần, gỡ một gói giữ gói kia, từ chối `spacegrunts2.dat` sai, `mainClass` lạ và thư mục không có game) |
| Thư mục thật (`E:\GOGGalaxy\SpaceGrunts2`) | Đã cài bằng `install.ps1`, rồi chạy thật một lần: hook nạp được, menu hiện, F1 đến F6, F8 và F12 đã nhấn và có ghi log. Lần chạy đó dừng ở menu chính, nên hiệu ứng trong màn chỉ thấy trên bản sao thử. `spacegrunts2.exe` và `spacegrunts2.dat` không đổi, save và file bản tin giống như trước |
| Chưa thử | Toàn màn hình, nhân vật khác (chỉ có Roak), các màn sau và hành tinh khác, đòn đánh thật của quái khi bật F1 trong trận dài, vị trí nhân vật sau thẻ Teleport, dấu vật phẩm trên bản đồ, thử thách và game hằng ngày, tắt GOG Galaxy, tay cầm, phiên bản game khác, mở từ shortcut Galaxy, chơi lâu, nạp lại save đã gian lận |
