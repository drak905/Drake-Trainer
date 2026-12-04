# Crashlands - Vietnamese patch v1 / Bản Việt hóa Crashlands v1

## English

Full Vietnamese text for **Crashlands** (Epic Games Store, v1.5.139, publish 100.0.164.0): menus, settings, item names and descriptions, creature and stat text, quests and all story dialogue (about 86,000 words).

**How it works.** Crashlands ships one extra language, Chinese (zh-CN), as plain text files. This patch puts Vietnamese into that slot. The game files `Crashlands.exe` and `data.win` are never changed. While the patch is installed the Chinese text is gone. Uninstall brings it back.

Files changed (only these 5): `l10n.json`, `ui_text_zh-cn.json`, `campaign_story_zh-cn.json`, `campaign_sandbox_zh-cn.json`, `campaign_creative_zh-cn.json`. Vietnamese letters use the font the game already ships for Chinese (`Rumpus\cjkfonts.otf`).

### Install
1. Close Crashlands.
2. Double-click `Install.bat`. It finds the game by itself (Epic manifests and common folders). If it cannot, run it from a command prompt: `Install.bat "D:\Path\To\Crashlands"`.
3. It checks the game build by hash, saves the 5 original files into `VietnamesePatch_backup` inside the game folder, copies the Vietnamese files and checks each copy by hash.

### Choose the language
Start Crashlands, then **Settings > Interface > Language**. Press the **right arrow once**. The entry reads **Tiếng Việt**. The choice is saved by the game.

### Uninstall
Double-click `Uninstall.bat`. It puts the original files back from `VietnamesePatch_backup` (hash checked) and removes the backup folder. Then pick English or Chinese again in Settings.

### Notes
- Works together with the Crashlands trainer: the installer never touches `winmm.dll` or other trainer files.
- If Epic **Verify** or an update restores the original files, run `Install.bat` again.
- Some text is a picture inside the game and stays as it is: the logo (shown in Chinese in the Chinese slot), a few signs and splash images. Voices and music are unchanged.
- Name policy: invented names (Flux, Juicebox, Hewgodooko, creature and place names) stay in English; ordinary words inside item names are translated.
- Only the Epic Games Store build v1.5.139 is supported. Another build stops with a message and nothing is changed.

## Tiếng Việt

Bản Việt hóa đầy đủ cho **Crashlands** (Epic Games Store, v1.5.139): menu, cài đặt, tên và mô tả vật phẩm, sinh vật, chỉ số, nhiệm vụ và toàn bộ hội thoại cốt truyện (khoảng 86.000 từ).

**Cách hoạt động.** Crashlands có sẵn một ngôn ngữ thêm là tiếng Trung (zh-CN) dưới dạng tệp văn bản. Bản vá đặt tiếng Việt vào đúng vị trí đó. `Crashlands.exe` và `data.win` không bị sửa. Khi đã cài, tiếng Trung sẽ không còn; gỡ cài đặt sẽ trả lại.

### Cài đặt
1. Đóng Crashlands.
2. Bấm đúp `Install.bat`. Tệp tự tìm thư mục game. Nếu không tìm thấy, chạy: `Install.bat "D:\Đường\Dẫn\Crashlands"`.
3. Tệp kiểm tra phiên bản game bằng mã băm, sao lưu 5 tệp gốc vào thư mục `VietnamesePatch_backup` trong thư mục game, rồi chép tệp tiếng Việt và kiểm tra lại từng tệp.

### Chọn ngôn ngữ
Mở Crashlands, vào **Cài đặt (Settings) > Giao diện (Interface) > Ngôn ngữ (Language)**. Bấm **mũi tên phải một lần** cho đến khi hiện **Tiếng Việt**. Game tự lưu lựa chọn này.

### Gỡ cài đặt
Bấm đúp `Uninstall.bat`. Tệp trả lại các tệp gốc từ `VietnamesePatch_backup` (có kiểm tra mã băm) rồi xóa thư mục sao lưu. Sau đó chọn lại tiếng Anh hoặc tiếng Trung trong Cài đặt.

### Lưu ý
- Dùng chung được với trainer Crashlands: bản vá không đụng tới `winmm.dll` hay tệp trainer.
- Nếu Epic **Verify** hoặc cập nhật khôi phục tệp gốc, hãy chạy lại `Install.bat`.
- Một số chữ nằm trong hình ảnh của game nên giữ nguyên: logo (hiện chữ Trung ở vị trí tiếng Trung), vài biển hiệu và ảnh chờ. Giọng nói và nhạc không đổi.
- Tên riêng bịa ra (Flux, Juicebox, Hewgodooko, tên sinh vật, tên địa danh) giữ tiếng Anh; từ thông thường trong tên vật phẩm được dịch.
- Chỉ hỗ trợ bản Epic Games Store v1.5.139. Bản khác sẽ báo lỗi và không thay đổi gì.
