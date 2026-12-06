# Space Grunts 2 - Vietnamese pack v1

Vietnamese text for **Space Grunts II v2.0.1b** (GOG build, game id 1682258648). English / Tiếng Việt below.

---

## English

### What it does
- Adds Vietnamese for the player-facing text: menus, options, key setup, character select, tutorials, all 103 card names and descriptions, monster and object texts, station texts, chapter names, challenges, statistics, codex pages, messages and the card-battle texts. That is the game's whole text file (444 entries, about 2,300 English words) plus about 200 hard-coded texts and 9 rules / 42 fragments for texts the game builds (counters, "Deal 3 damage.", "Playtime: 2 hours").
- Press **F11** in the game to switch between Vietnamese and English at any time. The choice is kept for the next start. A card or a tutorial that is already on screen changes language the next time it is built.
- The game draws text with TrueType fonts that have no Vietnamese letters. The pack replaces the four font files with **Tiny5** (a pixel font, SIL Open Font License) cut to the right pixel size, so all Vietnamese letters and tone marks are drawn with the game's own look and lower case works. Licences: `FONT_LICENSE_NOTES.txt`.
- The pack does not change `spacegrunts2.exe`, `spacegrunts2.dat` or the `jre` folder. It adds one file, `SpaceGrunts2VI.jar`, and one entry at the front of `classPath` in `config.json`.
- Works together with the Space Grunts 2 trainer pack (`SpaceGrunts2-Trainer-v1`) in either install order. Both packs use the same `config-merge.ps1`. The trainer uses its own F-keys; this pack uses F11 only. Do not bind F11 in the game's own key setup.
- Names of heroes and monsters (Roak, Grimm, Gadget, Babygon ...) stay English on purpose. Credits names, leaderboards and the editor are not translated.

### Install (Windows, GOG build)
1. Close the game.
2. Unzip the pack anywhere and run **`Install.bat`**. It finds the game from the GOG registry key. If it cannot, drag your Space Grunts 2 folder (the one with `spacegrunts2.exe`) onto `Install.bat`.
3. Start the game as usual (GOG Galaxy or `spacegrunts2.exe`). The game is in Vietnamese. F11 switches back to English.

The installer only works with `spacegrunts2.dat` SHA-256 `0E32B2492D543D182DC2FE06056333600A634E9D05FC95386FBCC5FEC0DCCB27`. Any other build is refused and nothing is changed. The installer keeps a copy of the original launcher file as `config.json.orig`.

### Uninstall
Run **`Uninstall.bat`** (or drag the game folder onto it). It removes only this pack's entry and files. If the trainer pack is also installed, it stays installed. Your saves are not touched (this pack never reads or writes them). The only file it writes outside the game folder is the language choice `C:\Users\<you>\.prefs\drake_spacegrunts2_vi.properties`, and the uninstaller deletes it.

### If GOG Galaxy "repairs" the game
A repair or update restores `config.json` and the game goes back to English. Run `Install.bat` again.

### Good to know
- The game shows an Orangepixel newsletter dialog when you close it normally (a few times per PC). That is the game's own behaviour, not this pack.

### Tested (live, scratch copy of the game, 1920x1080 window)
- Game news box, title and main menu (Chơi, Thống kê+Dữ liệu, Tùy chọn, Thoát), Play menu, character select (names, skill labels), customize screen, first tutorial boxes, the HUD and an empty inventory, pause menu with the card list and card descriptions, a card battle (hand of cards, card names and texts), Statistics page, Codex menu and Deck of Cards page, Options menu, Graphics page, Keyboard setup (all key names), the first credits page.
- F11: Vietnamese to English and back in the main menu.
- Together with the trainer pack (both installed with their own installers, trainer first): Vietnamese main menu and the F9 trainer menu on top of it. The trainer menu text stays English.
- The lookup for built texts (counters, damage lines, play time, chapter and level lines) has a test with 38 checks (`source\tools\ViTextTest.java`, all pass).
- Card description text was checked by a script that replays the game's word wrap: all 85 card descriptions fit in 70 px with at most 5 lines.
- Installer and uninstaller in a sandbox folder: alone, and with the trainer in both orders; a wrong game build, a wrong folder and an unknown `classPath` entry are refused.

### Not tested
- Game over and death screen, leaderboards and daily run, the Alien Research and Entities codex pages, Audio and gamepad setup pages, touch setup, the rest of the credits pages, Steam / online screens, all later tutorial boxes and chapters (each is plain translated text).
- Gamepad and touch hints (`~d`, `~0` button icons) were not tried with a pad.
- Text inside pictures stays English (the SPACE GRUNTS 2 logo, "Lvl" on the hero card, card art).
- The small 5 px text on cards is readable at 1080p but small at 720p; tone marks are 1-2 pixels.
- GOG Galaxy repair/update puts the original launcher file back (Vietnamese off). Run `Install.bat` again.
- Steam and other builds are not supported (different `spacegrunts2.dat`).

---

## Tiếng Việt

### Gói này làm gì
- Thêm tiếng Việt cho chữ người chơi nhìn thấy: menu, tùy chọn, cài đặt phím, chọn nhân vật, hướng dẫn, toàn bộ 103 tên và mô tả thẻ, chữ quái vật và vật thể, chữ trạm, tên chương, thử thách, thống kê, trang bách khoa, thông báo và chữ trong trận đấu thẻ. Đó là toàn bộ tệp chữ của game (444 mục, khoảng 2.300 từ tiếng Anh) cộng khoảng 200 câu viết sẵn trong mã và 9 quy tắc / 42 đoạn cho chữ game tự ghép (số đếm, "Gây 3 sát thương.", "Thời gian chơi: 2 giờ").
- Nhấn **F11** trong game để chuyển qua lại giữa tiếng Việt và tiếng Anh. Lựa chọn được nhớ cho lần chạy sau. Thẻ hay hướng dẫn đang hiện trên màn hình sẽ đổi ngôn ngữ ở lần được tạo lại tiếp theo.
- Game vẽ chữ bằng phông TrueType không có chữ tiếng Việt. Gói thay bốn tệp phông bằng **Tiny5** (phông pixel, giấy phép SIL Open Font License) đã cắt đúng cỡ điểm ảnh, nên đủ chữ và dấu thanh, giữ kiểu pixel của game và có chữ thường. Giấy phép: `FONT_LICENSE_NOTES.txt`.
- Gói không sửa `spacegrunts2.exe`, `spacegrunts2.dat` hay thư mục `jre`. Gói chỉ thêm một tệp `SpaceGrunts2VI.jar` và một dòng ở đầu `classPath` trong `config.json`.
- Chạy cùng gói trainer Space Grunts 2 (`SpaceGrunts2-Trainer-v1`) theo thứ tự cài nào cũng được. Hai gói dùng chung `config-merge.ps1`. Trainer dùng phím F riêng của nó, gói này chỉ dùng F11. Đừng gán F11 trong phần cài đặt phím của game.
- Tên nhân vật và quái vật (Roak, Grimm, Gadget, Babygon ...) được giữ tiếng Anh có chủ đích. Tên trong phần giới thiệu, bảng xếp hạng và trình soạn thảo không dịch.

### Cài đặt (Windows, bản GOG)
1. Tắt game.
2. Giải nén gói ở đâu cũng được, chạy **`Install.bat`**. Trình cài đặt tự tìm game qua khóa registry của GOG. Nếu không tìm thấy, kéo thư mục Space Grunts 2 (thư mục có `spacegrunts2.exe`) thả vào `Install.bat`.
3. Mở game như bình thường (GOG Galaxy hoặc `spacegrunts2.exe`). Game sẽ hiện tiếng Việt. F11 để quay lại tiếng Anh.

Trình cài đặt chỉ chạy với `spacegrunts2.dat` có SHA-256 `0E32B2492D543D182DC2FE06056333600A634E9D05FC95386FBCC5FEC0DCCB27`. Bản game khác sẽ bị từ chối và không có gì bị thay đổi. Bản gốc của tệp cấu hình được giữ lại là `config.json.orig`.

### Gỡ cài đặt
Chạy **`Uninstall.bat`** (hoặc kéo thư mục game thả vào). Nó chỉ gỡ phần của gói này. Nếu gói trainer cũng đã cài thì trainer vẫn còn. Tệp lưu game không bị đụng tới (gói này không đọc hay ghi chúng). Tệp duy nhất gói ghi ngoài thư mục game là lựa chọn ngôn ngữ `C:\Users\<bạn>\.prefs\drake_spacegrunts2_vi.properties`, và trình gỡ sẽ xóa nó.

### Nếu GOG Galaxy "sửa" game
Sửa chữa hoặc cập nhật sẽ khôi phục `config.json` và game trở về tiếng Anh. Chạy lại `Install.bat`.

### Cần biết
- Game hiện hộp thoại bản tin Orangepixel khi bạn đóng game bình thường (vài lần trên mỗi máy). Đó là hành vi của chính game, không phải của gói này.

### Đã kiểm tra (chạy thật, bản sao của game, cửa sổ 1920x1080)
- Hộp tin tức của game, màn hình chờ và menu chính (Chơi, Thống kê+Dữ liệu, Tùy chọn, Thoát), menu Chơi, chọn nhân vật (tên, nhãn kỹ năng), màn tùy chỉnh, các khung hướng dẫn đầu, giao diện trong màn chơi và kho đồ trống, menu tạm dừng với danh sách thẻ và mô tả thẻ, một trận đấu thẻ (bài trên tay, tên và chữ trên thẻ), trang Thống kê, menu Bách khoa và trang Bộ bài, menu Tùy chọn, trang Đồ họa, Cài đặt phím (mọi tên phím), trang đầu phần giới thiệu tác giả.
- F11: tiếng Việt sang tiếng Anh và ngược lại ở menu chính.
- Cùng với gói trainer (cả hai cài bằng trình cài đặt riêng, trainer trước): menu chính tiếng Việt và menu trainer F9 hiện phía trên. Chữ trong menu trainer vẫn là tiếng Anh.
- Phần tra chữ cho chữ game tự ghép (số đếm, dòng sát thương, thời gian chơi, tên chương và màn) có bài kiểm tra 38 mục (`source\tools\ViTextTest.java`, đều đạt).
- Chữ mô tả thẻ được kiểm tra bằng công cụ mô phỏng cách game ngắt dòng: cả 85 mô tả thẻ vừa chiều rộng 70 px, tối đa 5 dòng.
- Trình cài đặt và gỡ cài đặt trong thư mục thử: cài riêng, cài cùng trainer theo cả hai thứ tự; bản game sai, thư mục sai và dòng `classPath` lạ đều bị từ chối.

### Chưa kiểm tra
- Màn game over và chết, bảng xếp hạng và ván hằng ngày, trang Nghiên cứu quái vật và Thực thể, trang Âm thanh và cài đặt tay cầm, cài đặt cảm ứng, các trang còn lại của phần giới thiệu, màn Steam/trực tuyến, mọi khung hướng dẫn và chương về sau (đều là chữ dịch thông thường).
- Gợi ý tay cầm và cảm ứng (biểu tượng nút `~d`, `~0`) chưa thử với tay cầm.
- Chữ nằm trong hình ảnh vẫn là tiếng Anh (logo SPACE GRUNTS 2, "Lvl" trên thẻ nhân vật, hình thẻ).
- Chữ nhỏ 5 px trên thẻ đọc được ở 1080p nhưng nhỏ ở 720p; dấu thanh chỉ 1-2 điểm ảnh.
- Sửa chữa/cập nhật của GOG Galaxy trả lại tệp cấu hình gốc (tiếng Việt tắt). Chạy lại `Install.bat`.
- Bản Steam và các bản khác không được hỗ trợ (`spacegrunts2.dat` khác).
