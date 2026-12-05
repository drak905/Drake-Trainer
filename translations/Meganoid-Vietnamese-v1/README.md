# Meganoid - Vietnamese pack v1

Vietnamese text for **Meganoid 2017 v2.2.3** (GOG build, game id 1438861093). English / Tiếng Việt below.

---

## English

### What it does
- Adds Vietnamese for all player-facing text (menus, settings, hints, item and creature pages, world texts, hack names, intro dialogue, credits, high scores): about 2,640 English words, 370 strings.
- Press **F11** in the game to switch between Vietnamese and English at any time. The choice is kept for the next start.
- The game's own pixel font had no accented letters. The pack adds the 67 Vietnamese capitals (A, E, I, O, U, Y with all marks, and Đ). The game draws capitals only, so the text looks like the original style.
- The pack does not change `Meganoid.exe`, `Meganoid.jar` or the `runtime` folder. It adds one file, `MeganoidVI.jar`, and one entry at the front of `classPath` in `app\Meganoid.json`.
- Works together with the Meganoid trainer pack (`Meganoid-Trainer-v1`) in either install order. The trainer uses F1-F10 and F12, this pack uses F11.

### Install (Windows, GOG build)
1. Close the game.
2. Unzip the pack anywhere and run **`Install.bat`**. It finds the game from the GOG registry key. If it cannot, drag your Meganoid folder (the one with `Meganoid.exe`) onto `Install.bat`.
3. Start the game as usual (GOG Galaxy or `Meganoid.exe`). The game is in Vietnamese. F11 switches back to English.

The installer only works with `Meganoid.jar` SHA-256 `84D888AB56FA12A931707A514E5EAAABDC3F509BCDA5A4215F9993D1C8C75738`. Any other build is refused and nothing is changed. The installer keeps a copy of the original launcher file as `app\Meganoid.json.orig`.

### Uninstall
Run **`Uninstall.bat`** (or drag the game folder onto it). It removes only this pack's entry and files. Your saves are not touched (this pack never reads or writes them).

### If GOG Galaxy "repairs" the game
A repair or update restores `app\Meganoid.json` and the game goes back to English. Run `Install.bat` again.

### Seen in the game (live checks, 1920x1080)
- Title prompt ("NHẤN [X] ĐỂ BẮT ĐẦU"), Options menu, Stats/Data menu, Settings, Keyboard setup, Credits (first lines).
- Intro dialogue (two boxes), the in-game hint "để đổi vật phẩm", the item pickup page, the Database list and an item page (long text wraps correctly).
- Game-over screen (big font: KẾT THÚC, ĐIỂM, THẾ GIỚI, MÀN).
- F11 switching to English and back to Vietnamese while the game runs.
- Together with the trainer pack installed: see `artifacts\meganoid\vi-report.md` of the project (F9 trainer menu still opens, text is Vietnamese).

### Not seen / known limits
- Not seen live (translated and checked by script only): shop and replicator prompts, hack station screen, world intermission texts, gamepad setup, high scores / leaderboard, load-game and perma-item screens, the entity and world database pages, loader hints, rare in-run messages, challenge modes.
- Text inside pictures stays English (the MEGANOID logo, the HACK sign, level art). The trainer's own menu stays English.
- The game draws capitals only. Tone marks are 1-2 pixels, so on a small window they are small. Lines with marks are 1-2 pixels taller than English lines, so a few long texts may wrap to one more line than in English.
- GOG Galaxy repair/update puts the original launcher file back (Vietnamese off). Run `Install.bat` again.
- Steam/Epic builds are not supported (different `Meganoid.jar`).

---

## Tiếng Việt

### Gói này làm gì
- Thêm tiếng Việt cho toàn bộ chữ người chơi nhìn thấy (menu, cài đặt, gợi ý, trang vật phẩm và sinh vật, mô tả thế giới, tên hack, thoại mở đầu, giới thiệu, bảng điểm): khoảng 2.640 từ tiếng Anh, 370 câu.
- Nhấn **F11** trong game để chuyển qua lại giữa tiếng Việt và tiếng Anh. Lựa chọn được nhớ cho lần chạy sau.
- Phông chữ pixel gốc không có chữ có dấu. Gói thêm 67 chữ hoa tiếng Việt (A, E, I, O, U, Y đủ dấu và Đ). Game chỉ vẽ chữ hoa nên chữ vẫn giống kiểu gốc.
- Gói không sửa `Meganoid.exe`, `Meganoid.jar` hay thư mục `runtime`. Gói chỉ thêm một tệp `MeganoidVI.jar` và một dòng ở đầu `classPath` trong `app\Meganoid.json`.
- Chạy cùng gói trainer Meganoid (`Meganoid-Trainer-v1`) theo thứ tự cài nào cũng được. Trainer dùng F1-F10 và F12, gói này dùng F11.

### Cài đặt (Windows, bản GOG)
1. Tắt game.
2. Giải nén gói ở đâu cũng được, chạy **`Install.bat`**. Trình cài đặt tự tìm game qua khóa registry của GOG. Nếu không tìm thấy, kéo thư mục Meganoid (thư mục có `Meganoid.exe`) thả vào `Install.bat`.
3. Mở game như bình thường (GOG Galaxy hoặc `Meganoid.exe`). Game sẽ hiện tiếng Việt. F11 để quay lại tiếng Anh.

Trình cài đặt chỉ chạy với `Meganoid.jar` có SHA-256 `84D888AB56FA12A931707A514E5EAAABDC3F509BCDA5A4215F9993D1C8C75738`. Bản game khác sẽ bị từ chối và không có gì bị thay đổi. Bản gốc của tệp cấu hình được giữ lại là `app\Meganoid.json.orig`.

### Gỡ cài đặt
Chạy **`Uninstall.bat`** (hoặc kéo thư mục game thả vào). Nó chỉ gỡ phần của gói này. Tệp lưu game không bị đụng tới (gói này không đọc hay ghi chúng).

### Nếu GOG Galaxy "sửa" game
Sửa chữa hoặc cập nhật sẽ khôi phục `app\Meganoid.json` và game trở về tiếng Anh. Chạy lại `Install.bat`.

### Đã xem trong game (kiểm tra thật, 1920x1080)
- Dòng bắt đầu ("NHẤN [X] ĐỂ BẮT ĐẦU"), menu Tùy chọn, menu Thống kê/Dữ liệu, Cài đặt, Cài đặt bàn phím, Giới thiệu (vài dòng đầu).
- Thoại mở đầu (hai khung), gợi ý trong màn chơi "để đổi vật phẩm", trang nhặt vật phẩm, danh sách Cơ sở dữ liệu và một trang vật phẩm (đoạn văn dài xuống dòng đúng).
- Màn kết thúc (chữ lớn: KẾT THÚC, ĐIỂM, THẾ GIỚI, MÀN).
- Nhấn F11 đổi sang tiếng Anh và quay lại tiếng Việt ngay khi đang chơi.
- Khi cài cùng gói trainer: xem báo cáo `artifacts\meganoid\vi-report.md` của dự án (F9 vẫn mở menu trainer, chữ vẫn là tiếng Việt).

### Chưa xem / giới hạn
- Chưa xem trực tiếp (chỉ kiểm tra bằng công cụ): lời nhắc ở cửa hàng và máy nhân bản, màn trạm hack, chữ giữa các thế giới, cài đặt tay cầm, bảng điểm, màn tải game và chọn vật phẩm vĩnh viễn, trang sinh vật và thế giới trong cơ sở dữ liệu, gợi ý khi tải, thông báo hiếm trong lúc chơi, chế độ thử thách.
- Chữ nằm trong hình ảnh vẫn là tiếng Anh (logo MEGANOID, bảng HACK, hình nền màn chơi). Menu của trainer vẫn là tiếng Anh.
- Game chỉ vẽ chữ hoa. Dấu thanh chỉ 1-2 điểm ảnh nên ở cửa sổ nhỏ sẽ nhỏ. Dòng có dấu cao hơn dòng tiếng Anh 1-2 điểm ảnh, nên vài đoạn dài có thể xuống thêm một dòng.
- Sửa chữa/cập nhật của GOG Galaxy trả lại tệp cấu hình gốc (tiếng Việt tắt). Chạy lại `Install.bat`.
- Bản Steam/Epic không được hỗ trợ (`Meganoid.jar` khác).

---

Files: `Install.bat`, `Uninstall.bat`, `install.ps1`, `uninstall.ps1`, `payload\MeganoidVI.jar`, `manifest.json`, `SHA256SUMS.txt`, `FONT_LICENSE_NOTES.txt`, `source\` (the changed GUI class source, translation file, build scripts).
