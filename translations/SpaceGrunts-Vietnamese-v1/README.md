# Space Grunts - Vietnamese pack v1

Vietnamese text for **Space Grunts v1.7.5** (GOG build, game id 1538951699). English / Tiếng Việt below.

---

## English

### What it does
- Adds Vietnamese for the player-facing text: menus, options, key setup, character select, tutorials, item and monster texts, datacards, moonbase log, level names, intro dialogue, pause and inventory screens. About 2,340 English words, about 530 strings plus 28 rules for texts the game builds (counters, "killed by ...", level names).
- Press **F11** in the game to switch between Vietnamese and English at any time. The choice is kept for the next start.
- The game's own pixel font has no accented letters. The pack adds the 67 Vietnamese capitals (A, E, I, O, U, Y with all marks, and Đ), made from the game's own glyphs. The game draws capitals only, so the text keeps its original look.
- The pack does not change `spacegrunts.exe`, `spacegrunts.dat` or the `jre` folder. It adds one file, `SpaceGruntsVI.jar`, and one entry at the front of `classPath` in `config.json`.
- Works together with the Space Grunts trainer pack (`SpaceGrunts-Trainer-v1`) in either install order. Both packs use the same `config-merge.ps1`. The trainer uses its own F-keys; this pack uses F11.

### Install (Windows, GOG build)
1. Close the game.
2. Unzip the pack anywhere and run **`Install.bat`**. It finds the game from the GOG registry key. If it cannot, drag your Space Grunts folder (the one with `spacegrunts.exe`) onto `Install.bat`.
3. Start the game as usual (GOG Galaxy or `spacegrunts.exe`). The game is in Vietnamese. F11 switches back to English.

The installer only works with `spacegrunts.dat` SHA-256 `BF9FFDD25DD9EA58F29247BF7A48C0BE6CCEC513344C9623EB6CE2C506074016`. Any other build is refused and nothing is changed. The installer keeps a copy of the original launcher file as `config.json.orig`.

### Uninstall
Run **`Uninstall.bat`** (or drag the game folder onto it). It removes only this pack's entry and files. If the trainer pack is also installed, it stays installed. Your saves are not touched (this pack never reads or writes them).

### If GOG Galaxy "repairs" the game
A repair or update restores `config.json` and the game goes back to English. Run `Install.bat` again.

### Tested (live, scratch copy of the game, 1280x720 window)
- Title prompt, main menu (Chơi, Dữ liệu, Tùy chọn, Thoát), New game / Daily menu.
- Options, Keyboard setup (all key names), character select (names, descriptions, skill labels).
- Intro dialogue, the first tutorial box, inventory (empty), level map screen, pause menu, "Stats and data" menu, stored datacards list, moonbase log (empty).
- F11: Vietnamese to English and back, in menus and in a level.
- Installer and uninstaller in a sandbox folder: alone, and with the trainer in both orders; a wrong game build, a wrong folder and an unknown `classPath` entry are refused.
- Layout of long texts was checked by a script that replays the game's word wrap (all texts fit their boxes).

### Not tested
- Texts that appear only deeper in a run: datacard pages with monster descriptions, moonbase log entries, weapon upgrade page, trade with a survivor, CPU screen, item pickup pop-ups, death screen, leaderboards, statistics page, skill upgrade page, credits (scrolling text), Steam/online screens.
- Gamepad and touch hints (`~d`, `~0` button icons) were not tried with a pad.
- Text inside pictures stays English (the SPACE GRUNTS logo, the HUD labels such as "2 HIT", level art, the "(c) orangepixel" line). The trainer's own menu stays English.
- The game draws capitals only. Tone marks are 1-2 pixels, so in a small window they are small. Lines with marks are 1 pixel taller than English lines.
- GOG Galaxy repair/update puts the original launcher file back (Vietnamese off). Run `Install.bat` again.
- Steam and other builds are not supported (different `spacegrunts.dat`).

---

## Tiếng Việt

### Gói này làm gì
- Thêm tiếng Việt cho chữ người chơi nhìn thấy: menu, tùy chọn, cài đặt phím, chọn nhân vật, hướng dẫn, chữ vật phẩm và quái vật, thẻ dữ liệu, nhật ký căn cứ, tên màn, thoại mở đầu, màn tạm dừng và kho đồ. Khoảng 2.340 từ tiếng Anh, khoảng 530 câu và 28 quy tắc cho chữ game tự ghép (số đếm, "bị ... giết", tên màn).
- Nhấn **F11** trong game để chuyển qua lại giữa tiếng Việt và tiếng Anh. Lựa chọn được nhớ cho lần chạy sau.
- Phông chữ pixel gốc không có chữ có dấu. Gói thêm 67 chữ hoa tiếng Việt (A, E, I, O, U, Y đủ dấu và Đ), vẽ từ chính chữ của game. Game chỉ vẽ chữ hoa nên chữ vẫn giống kiểu gốc.
- Gói không sửa `spacegrunts.exe`, `spacegrunts.dat` hay thư mục `jre`. Gói chỉ thêm một tệp `SpaceGruntsVI.jar` và một dòng ở đầu `classPath` trong `config.json`.
- Chạy cùng gói trainer Space Grunts (`SpaceGrunts-Trainer-v1`) theo thứ tự cài nào cũng được. Hai gói dùng chung `config-merge.ps1`. Trainer dùng phím F riêng của nó, gói này dùng F11.

### Cài đặt (Windows, bản GOG)
1. Tắt game.
2. Giải nén gói ở đâu cũng được, chạy **`Install.bat`**. Trình cài đặt tự tìm game qua khóa registry của GOG. Nếu không tìm thấy, kéo thư mục Space Grunts (thư mục có `spacegrunts.exe`) thả vào `Install.bat`.
3. Mở game như bình thường (GOG Galaxy hoặc `spacegrunts.exe`). Game sẽ hiện tiếng Việt. F11 để quay lại tiếng Anh.

Trình cài đặt chỉ chạy với `spacegrunts.dat` có SHA-256 `BF9FFDD25DD9EA58F29247BF7A48C0BE6CCEC513344C9623EB6CE2C506074016`. Bản game khác sẽ bị từ chối và không có gì bị thay đổi. Bản gốc của tệp cấu hình được giữ lại là `config.json.orig`.

### Gỡ cài đặt
Chạy **`Uninstall.bat`** (hoặc kéo thư mục game thả vào). Nó chỉ gỡ phần của gói này. Nếu gói trainer cũng đã cài thì trainer vẫn còn. Tệp lưu game không bị đụng tới (gói này không đọc hay ghi chúng).

### Nếu GOG Galaxy "sửa" game
Sửa chữa hoặc cập nhật sẽ khôi phục `config.json` và game trở về tiếng Anh. Chạy lại `Install.bat`.

### Đã kiểm tra (chạy thật, bản sao của game, cửa sổ 1280x720)
- Dòng bắt đầu, menu chính (Chơi, Dữ liệu, Tùy chọn, Thoát), menu Game mới / Hằng ngày.
- Tùy chọn, Cài đặt phím (mọi tên phím), chọn nhân vật (tên, mô tả, nhãn kỹ năng).
- Thoại mở đầu, khung hướng dẫn đầu tiên, kho đồ (trống), màn bản đồ, menu tạm dừng, menu "Thống kê và dữ liệu", danh sách thẻ dữ liệu, nhật ký căn cứ (trống).
- F11: tiếng Việt sang tiếng Anh và ngược lại, cả trong menu lẫn trong màn chơi.
- Trình cài đặt và gỡ cài đặt trong thư mục thử: cài riêng, cài cùng trainer theo cả hai thứ tự; bản game sai, thư mục sai và dòng `classPath` lạ đều bị từ chối.
- Việc xuống dòng của các đoạn dài được kiểm tra bằng công cụ mô phỏng cách game ngắt dòng (mọi đoạn đều vừa khung).

### Chưa kiểm tra
- Chữ chỉ hiện sâu hơn trong một lượt chơi: trang thẻ dữ liệu mô tả quái vật, mục nhật ký căn cứ, trang nâng cấp vũ khí, trao đổi với người sống sót, màn CPU, thông báo nhặt vật phẩm, màn chết, bảng xếp hạng, trang thống kê, trang nâng kỹ năng, phần giới thiệu tác giả (chữ chạy), màn Steam/trực tuyến.
- Gợi ý tay cầm và cảm ứng (biểu tượng nút `~d`, `~0`) chưa thử với tay cầm.
- Chữ nằm trong hình ảnh vẫn là tiếng Anh (logo SPACE GRUNTS, nhãn trên màn hình chơi như "2 HIT", hình nền màn chơi, dòng "(c) orangepixel"). Menu của trainer vẫn là tiếng Anh.
- Game chỉ vẽ chữ hoa. Dấu thanh chỉ 1-2 điểm ảnh nên ở cửa sổ nhỏ sẽ nhỏ. Dòng có dấu cao hơn dòng tiếng Anh 1 điểm ảnh.
- Sửa chữa/cập nhật của GOG Galaxy trả lại tệp cấu hình gốc (tiếng Việt tắt). Chạy lại `Install.bat`.
- Bản Steam và các bản khác không được hỗ trợ (`spacegrunts.dat` khác).
