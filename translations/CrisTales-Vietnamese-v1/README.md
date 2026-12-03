# Cris Tales — Bản Việt Hóa (v1.0.0) / Vietnamese Language Pack

Bản dịch **Tiếng Việt hoàn chỉnh (13.000 chuỗi Articy — 9.951 câu tiếng Anh gốc không trùng lặp — cùng toàn bộ 5 tệp phụ đề phim `.srt`, tổng cộng 13.005 mục)** cho **Cris Tales** (`Cristales.exe`, Unity `2019.4.9f1` Mono x64).

Can thiệp **100% lúc chạy (runtime)** qua **BepInEx 5 + HarmonyX** — không chỉnh sửa file `.exe`, `Assembly-CSharp.dll` hay `resources.assets` gốc của game, và tương thích song song với **Cris Tales Trainer (`CrisTales-Trainer-v1`)**.

---

## Tính năng

- **Tự động bật Tiếng Việt khi vào game**: Khởi chạy mặc định bằng Tiếng Việt qua `ArticyLocalizationManager` (`mLocalizedStrings` overlay) & `SubtitlesController` (`StartSubtitles`), vì bản gốc của Cris Tales không có tab chọn ngôn ngữ trong menu Tùy chọn.
- **Chuyển đổi nhanh `F10` (Live Toggle)**: Nhấn **`F10`** bất kỳ lúc nào trong game để chuyển tức thì **Tiếng Việt ↔ English** và tự động lưu lựa chọn tại `BepInEx\config\com.research.cristalesvietnamese.cfg`.
- **Bộ font Noto Sans SDF tiếng Việt dựng lúc chạy (Runtime)**: Tạo sẵn 4 phong cách `CtVi_Regular`, `CtVi_Bold`, `CtVi_SemiBold`, `CtVi_BoldItalic` (229 glyph/atlas, 0 ký tự thiếu `□`) gắn trực tiếp vào `LocalizationManager.FontsCategory` và danh sách fallback `TMP_Settings`, đồng thời bảo vệ an toàn trước hàm `CleanFonts()` của game.
- **Giữ nguyên 100% biến động & thẻ rich-text**: Toàn bộ thẻ `<color>`, `<i>`, `<b>`, placeholder `{0}`, biến `[StolenItemName]` và tiền tố hệ thống được kiểm tra tự động bằng `verify_vi.py` (0 lỗi).
- **Hoạt động song song cùng Trainer**: Dùng chung BepInEx 5.4.23.3 với `CrisTales-Trainer-v1`.

---

## Hướng dẫn Cài đặt (Portable — Dùng được trên mọi máy Windows)

1. Giải nén thư mục `CrisTales-Vietnamese-v1` vào một thư mục bất kỳ.
2. Đảm bảo **Cris Tales** (`Cristales.exe`) đang đóng.
3. Nháy đúp **`Install.bat`** (hoặc chạy `.\install.ps1` trong PowerShell).
   - Bộ cài tự động tìm Cris Tales qua **Epic Games Launcher v2** (`installations.jsonl`), manifest Epic cũ, **Steam**, **GOG**, và các ổ đĩa `C:\`–`Z:\`.
   - Nếu cài ở thư mục tùy chỉnh, chạy:
     ```powershell
     .\install.ps1 -GamePath "D:\Games\CrisTales"
     ```
4. Mở **Cris Tales** qua **Epic Games Launcher** (hoặc Steam/GOG) và chơi bằng Tiếng Việt! Nhấn **`F10`** nếu muốn chuyển về English bất kỳ lúc nào.

---

## Gỡ cài đặt (Uninstall)

Nháy đúp **`Uninstall.bat`** (hoặc chạy `.\uninstall.ps1`).
- Xóa sạch `BepInEx\plugins\CrisTalesVietnamese\`, manifest cài đặt và file cấu hình ngôn ngữ.
- Nếu còn plugin BepInEx khác (như `CrisTalesTrainer.dll`), giữ lại BepInEx dùng chung; ngược lại gỡ toàn bộ BepInEx để đưa game về nguyên bản 100%.

---

## Biên dịch lại từ mã nguồn (Source)

Thư mục `source\` chứa đầy đủ `CrisTalesVietnamese.cs`, bảng dịch `vi.tsv` (13.005 dòng), `TRANSLATION_GUIDE.md` và `build.ps1`. Giấy phép font Noto Sans đi kèm trong `NotoSans-OFL.txt`.

---

*For offline, single-player use and reverse-engineering research.*
