# Rogue Legacy — Bản Việt Hóa (v1.0.0) / Vietnamese Language Pack

Bản dịch **Tiếng Việt hoàn chỉnh (1.619 chuỗi — 100% giao diện, Lớp Nhân Vật, Đặc Tính Di Truyền, Trang Bị, Cổ Ngữ, Kỹ Năng Lâu Đài, Nhật Ký, Hội Thoại & Kết Thúc)** cho **Rogue Legacy** (`v1.4.1e`, `.NET 4.0 x86` + FNA — Epic Games / Steam / GOG).

Can thiệp **100% lúc chạy (runtime)** qua **`RLModLoader` (`AppDomainManager`) + HarmonyX** — không chỉnh sửa file `.exe` hay các file `.xnb` gốc của game, tương thích song song với **Rogue Legacy Trainer**.

---

## Tính năng

- Thêm tùy chọn **`Tiếng Việt`** trực tiếp vào menu **Options → Language** (kích hoạt sẵn ngay khi cài).
- Dựng **4 bộ bảng font FNA `SpriteFont` lúc chạy** từ **Noto Sans Regular & Bold** (`ViSmall`, `ViRegular`, `ViBold`, `ViLarge`), hỗ trợ trọn vẹn 134 ký tự tiếng Việt có dấu dựng sẵn (`0` ký tự thiếu, `0` lỗi ô vuông `□`, `0` lỗi `MeasureString`).
- Lưu lựa chọn Tiếng Việt an toàn vào `Mods\RogueLegacyVietnamese.cfg` (giữ `GameConfig.ini` gốc luôn hợp lệ kể cả sau khi gỡ mod).
- Hoạt động mượt mà cùng lúc với **Rogue Legacy Trainer (`RogueLegacy-Trainer-v1`)**.

---

## Hướng dẫn Cài đặt (Portable — Dùng được trên mọi máy Windows)

1. Giải nén thư mục `RogueLegacy-Vietnamese-v1` ra một thư mục bất kỳ.
2. Đảm bảo game **Rogue Legacy** đang đóng.
3. Nháy đúp **`Install.bat`** (hoặc chạy `.\install.ps1` bằng PowerShell).
   - Bộ cài tự động tìm thư mục **Rogue Legacy** qua Epic Games, Steam, GOG hoặc các ổ `C:\`–`Z:\`.
   - Nếu cài ở thư mục tùy chỉnh, chạy:
     ```powershell
     .\install.ps1 -GamePath "D:\Games\RogueLegacy"
     ```
4. Mở **Rogue Legacy** — giao diện Tiếng Việt được bật sẵn (có thể đổi qua lại bất kỳ lúc nào trong **Cài đặt → Ngôn ngữ**).

---

## Gỡ cài đặt (Uninstall)

Nháy đúp **`Uninstall.bat`** (hoặc chạy `.\uninstall.ps1`).
- Tự động xóa `Mods\RogueLegacyVietnamese.dll`, font đính kèm và file cấu hình ngôn ngữ.
- Nếu không còn plugin nào khác (như Trainer), tự động gỡ luôn `RLModLoader.dll`, `RogueLegacy.exe.config` và thư mục `Mods\` để trả game về nguyên bản 100%.

---

## Biên dịch lại từ mã nguồn (Source)

Thư mục `source\` chứa đầy đủ `RLModLoader.cs`, `RogueLegacyVietnamese.cs`, bảng dịch `vi.tsv`, `TRANSLATION_GUIDE.md` và `build.ps1`. Giấy phép font Noto Sans đi kèm trong `NotoSans-OFL.txt`.
