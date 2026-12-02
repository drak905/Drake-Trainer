# Death's Gambit: Afterlife — Vietnamese v1 / Việt hóa v1

## English

Adds **Tiếng Việt** as a new language in the game's own language list (Options > Language, last entry).
All 5,302 game texts are translated: menus, items, talents, journals, dialogue, tutorials, map names.

**Not translated (stays English):**
- Voice lines and sounds (3,800+ audio files). Subtitles are Vietnamese, the voices are English.
- Text drawn inside pictures (some title banners, logos, the intro video).
- Internal debug text and the credits names.
- Text drawn by the game's number/stat sprite fonts (damage numbers etc.).

### Install
1. Close the game. Unzip this folder anywhere.
2. Double-click `Install.bat`. It finds the game through the Epic manifest, then `EpicGames\DeathsGambitAfterlifMUr7y` on every drive (C:, D:, E:, F: …). If it cannot, run `Install.bat -GameDir "F:\EpicGames\DeathsGambitAfterlifMUr7y"`.
3. Start the game, open Options > Language, choose **Tiếng Việt** (last entry). The choice is saved. A PC set to Vietnamese starts in Vietnamese by itself.

`Install.bat -WithTrainer` installs Vietnamese **and** Trainer v4 (F1 God, F2 Stamina/Soul/Ammo, F3 Essence bonus, F4 Unlimited jump, F5 One-hit kill (off by default), G +99,999 essence).

### What the installer does with `data.win`
The game keeps all text in one file, `data.win`. The installer reads its SHA-256 and picks the right step:

| data.win now | Install.bat | Install.bat -WithTrainer | Uninstall.bat | Uninstall.bat -Vanilla |
|---|---|---|---|---|
| original (vanilla) | Vietnamese | Vietnamese + trainer | nothing | nothing |
| trainer v4 only | Vietnamese + trainer | Vietnamese + trainer | nothing | original |
| Vietnamese only | nothing | Vietnamese + trainer | original | original |
| Vietnamese + trainer | nothing | nothing | trainer only | original |
| anything else | refuses, changes nothing | | refuses | |

Every step is checked by SHA-256 before it replaces the file, so a failed step leaves your `data.win` untouched. `data.win.VANILLA` (an original copy) is made only while `data.win` is the original; a patched file is never saved as `.VANILLA`.
It also copies `noto_vi.ttf` (Noto Serif, SIL Open Font License) next to the game; Uninstall removes it.

After a game update or Epic "Verify", run `Install.bat` again. Saves are never touched.

## Tiếng Việt

Thêm **Tiếng Việt** vào danh sách ngôn ngữ có sẵn của game (Options > Language, mục cuối cùng).
Đã dịch toàn bộ 5.302 đoạn văn bản: menu, vật phẩm, thiên phú, nhật ký, hội thoại, hướng dẫn, tên bản đồ.

**Không dịch (vẫn là tiếng Anh):**
- Giọng nói và âm thanh (hơn 3.800 tệp). Phụ đề là tiếng Việt, giọng nói vẫn là tiếng Anh.
- Chữ nằm trong hình ảnh (một số biển tên khu vực, logo, video mở đầu).
- Chữ gỡ lỗi nội bộ và tên trong phần credits.
- Chữ do font số/chỉ số của game vẽ (số sát thương…).

### Cài đặt
1. Đóng game. Giải nén thư mục này ở bất kỳ đâu.
2. Bấm đúp `Install.bat`. Công cụ tự tìm game qua Epic, rồi tìm `EpicGames\DeathsGambitAfterlifMUr7y` trên mọi ổ đĩa (C:, D:, E:, F: …). Nếu không tìm thấy, chạy `Install.bat -GameDir "F:\EpicGames\DeathsGambitAfterlifMUr7y"`.
3. Vào game, mở Options > Language, chọn **Tiếng Việt** (mục cuối). Lựa chọn được lưu lại. Máy cài Windows tiếng Việt sẽ tự vào tiếng Việt.

`Install.bat -WithTrainer` cài **cả** bản Việt hóa và Trainer v4 (F1 bất tử, F2 thể lực/linh hồn/đạn, F3 thưởng tinh chất, F4 nhảy vô hạn, F5 một đòn giết (mặc định tắt), G +99.999 tinh chất).

### Gỡ cài đặt
`Uninstall.bat` gỡ bản Việt hóa và giữ lại trainer nếu có. `Uninstall.bat -Vanilla` đưa `data.win` về bản gốc. Tiến trình lưu (save) không bị chạm tới.

Sau khi game cập nhật hoặc bấm "Verify" trong Epic, hãy chạy lại `Install.bat`.

---
Font / Phông chữ: Noto Serif Regular, © The Noto Project Authors, SIL Open Font License 1.1 (see `OFL.txt`).
