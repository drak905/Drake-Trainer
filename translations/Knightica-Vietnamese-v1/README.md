# Knightica — Bản Việt Hóa (v1.0.0) / Vietnamese Language Pack

Bản dịch **Tiếng Việt hoàn chỉnh (1.816 chuỗi — 100% giao diện, Chỉ Huy, Binh Chủng, Vật Phẩm, Phép Thuật, Thế Giới & Bách Khoa)** cho **Knightica** (Unity 2022.3.62f2 Mono x64).

Can thiệp **100% lúc chạy (runtime)** qua **BepInEx 5 + HarmonyX** — không chỉnh sửa file `.exe` hay các gói Addressables gốc của game, tương thích song song với **Knightica Trainer**.

---

## Tính năng

- Thêm ngôn ngữ **`Tiếng Việt` (`vi`)** trực tiếp vào menu **Settings → Language** của game qua `Unity.Localization.Settings.LocalesProvider` và `ITableProvider`.
- Tích hợp sẵn bộ font **Noto Sans SDF** (Regular / Bold / SemiBold / BoldItalic) đầy đủ 134 ký tự có dấu tiếng Việt vào `FontFallbackHandler` và `TMP_Settings` (không lỗi ô vuông `□` ngay cả khi mở menu ngôn ngữ từ Tiếng Anh).
- Lưu lựa chọn Tiếng Việt giữa các lần mở game (`BepInEx\config\com.research.knighticavietnamese.cfg`).
- Hoạt động mượt mà cùng lúc với **Knightica Trainer (`Knightica-Trainer-v1`)**.

---

## Hướng dẫn Cài đặt (Portable — Dùng được trên mọi máy Windows)

1. Giải nén thư mục `Knightica-Vietnamese-v1` ra một thư mục bất kỳ.
2. Đảm bảo game **Knightica** đang đóng.
3. Nháy đúp **`Install.bat`** (hoặc chạy `.\install.ps1` bằng PowerShell).
   - Bộ cài tự động tìm thư mục cài đặt **Knightica** (Epic Games, Steam, GOG hoặc các ổ `C:\`, `D:\`, `E:\`).
   - Nếu cài ở thư mục tùy chỉnh, chạy:
     ```powershell
     .\install.ps1 -GamePath "D:\Games\Knightica"
     ```
4. Mở **Knightica**, vào **Settings → Language**, chọn **`Tiếng Việt`**.

---

## Gỡ cài đặt (Uninstall)

Nháy đúp **`Uninstall.bat`** (hoặc chạy `.\uninstall.ps1`).
- Tự động xóa `BepInEx\plugins\KnighticaVietnamese\` và file cấu hình ngôn ngữ.
- Nếu không còn plugin BepInEx nào khác (như Trainer), tự động gỡ luôn BepInEx để trả game về nguyên bản 100%.

---

## Biên dịch lại từ mã nguồn (Source)

Thư mục `source\` chứa đầy đủ `KnighticaVietnamese.cs`, bảng dịch `vi.tsv`, `TRANSLATION_GUIDE.md` và `build.ps1`. Giấy phép font Noto Sans đi kèm trong `NotoSans-OFL.txt`.
