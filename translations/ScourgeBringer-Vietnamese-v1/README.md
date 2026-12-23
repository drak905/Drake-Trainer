# ScourgeBringer - Gói tiếng Việt v1

Gói tiếng Việt cho **ScourgeBringer** trên Windows. Gói thay 4 tệp nội dung (catalog ngôn ngữ và 3 atlas giao diện có chữ vẽ sẵn) và bật sẵn tiếng Việt trong `settings.ini`; không sửa `ScourgeBringer.exe`, DLL, phông chữ hay tệp lưu game.

---

## Tiếng Việt

### Gói này làm gì

- Thay nội dung ô ngôn ngữ **Italiano** bằng bản dịch tiếng Việt. Trong game, danh sách ngôn ngữ hiện **Tiếng Việt** thay cho Italiano.
- Dịch toàn bộ **1.268 dòng chữ** của game: giao diện, vật phẩm, vũ khí, kỹ năng, phước lành, kẻ địch, hội thoại và cốt truyện.
- Thay **23 nhãn vẽ sẵn** trong `Content\common_2.xnb`: menu chính (CHƠI MỚI, TIẾP TỤC, CÀI ĐẶT, TÁC GIẢ, THOÁT), menu tạm dừng (TIẾP TỤC, CHƠI LẠI, VỀ MÀN HÌNH CHÍNH, LƯU VÀ THOÁT...), nhãn trong game (BẢN ĐỒ, CÂY KỸ NĂNG, BÀN THỜ MÁU, THỬ LUYỆN SẼ TIẾP DIỄN..., RỄ HỖN MANG), tên các cõi (CÂY NGÂN VANG, CÕI CHƯA BIẾT, CỬA NGÕ CHẰNG CHỊT, PHÁO ĐÀI TĨNH LẶNG, HỐ HOANG TÀN, NHỮNG BỨC TƯỜNG SỐNG, THẾ GIỚI CŨ, MIỀN BÊN KIA) và NHẤN BẤT KỲ NÚT NÀO.
- Thay **9 nhãn vẽ sẵn** trong `Content\common_3.xnb` (sơ đồ điều khiển): ĐIỀU KHIỂN, LƯỚT, CHÉM, ĐẬP, BẮN (2 chỗ), CHẠY, NHẢY, TIẾP TỤC.
- Thay **11 nhãn** trong `Content\feedback.xnb` (lớp phủ góp ý mở bằng F1): QUAY LẠI GAME, VIẾT GÓP Ý MỚI, GÓP Ý TRƯỚC ĐÓ, GỬI (2 chỗ), NHẤN, ĐỂ GỬI GÓP Ý, GÓP Ý ĐƯỢC ẨN DANH, VÀ CHIA SẺ TRÊN DISCORD, GÓP Ý MỚI, GÓP Ý TRƯỚC ĐÓ (tiêu đề lớn).
- Mỗi tệp gốc được sao lưu thành `*.VANILLA` ngay cạnh tệp gốc. Khi gỡ, cả 4 tệp được khôi phục **đúng từng byte**.
- `settings.ini` được sao lưu thành `settings.ini.ScourgeBringerVI.VANILLA` và đặt `Language=IT`, `HDFont=True` để nạp tiếng Việt bằng phông High definition (đủ dấu). Khi gỡ, `settings.ini` được khôi phục.
- Không đụng đến tệp lưu (`0.sav`) hay thành tựu.

> Game chỉ có danh sách ngôn ngữ cố định nên không thể chèn thêm mã ngôn ngữ mới. Bản vá dùng lại ô Italiano; các ngôn ngữ khác không bị ảnh hưởng.

### Yêu cầu

- Windows 10/11, có sẵn Windows PowerShell 5.1.
- Bản game PC có `Content\Localizations\IT` và 3 tệp `Content\common_2.xnb`, `Content\common_3.xnb`, `Content\feedback.xnb`.
- Nên dùng bản game có 4 tệp gốc trùng SHA-256 trong bảng **Hash** bên dưới (cùng giá trị trong `patch.json`).
- Đóng game trước khi cài hoặc gỡ.

### Cài đặt

1. Giải nén gói này ra một thư mục bất kỳ.
2. Đóng game.
3. Chạy **`Install.bat`**.
4. Nếu trình cài không tự tìm thấy game, chạy:
   ```powershell
   powershell -NoProfile -ExecutionPolicy Bypass -File .\install.ps1 -GameDir "D:\EpicGames\Scourgebringer"
   ```
   Cũng có thể kéo thư mục game thả lên `Install.bat`.
5. Mở game. Trình cài đã đặt `Language=IT` (Tiếng Việt) và `HDFont=True`; nếu cần, vào **Cài đặt → Ngôn ngữ**, chọn **Tiếng Việt**.

Trình cài tự tìm game trong Epic Games, Steam, GOG và các đường dẫn phổ biến. Trước khi ghi, nó kiểm tra `patch.json`, SHA-256 của cả 4 tệp payload, cả 4 tệp đích và các bản sao lưu. Nếu một tệp không đúng bản gốc mong đợi, trình cài dừng và **không thay đổi gì**. Dùng `-NoSettings` nếu muốn tự đổi ngôn ngữ trong game; chỉ dùng `-Force` khi chấp nhận rủi ro với tệp đã bị sửa.

**Nâng cấp từ bản vá cũ:** cứ chạy `Install.bat` của gói này trên bản cài cũ (bản chỉ thay `IT` và `common_2.xnb`). Trình cài đọc `ScourgeBringerVI.install.json`, nhận ra các tệp do bản cũ cài qua `*_installed_sha256`, giữ nguyên bản gốc `*.VANILLA` và thay tiếp các tệp còn thiếu hoặc đã cũ.

### Chọn ngôn ngữ trong game

- Vào **Cài đặt → Ngôn ngữ**, chọn **Tiếng Việt** (ô trước đây là Italiano).
- Giữ **Hiển thị chữ** ở **Độ nét cao** (trình cài đã bật `HDFont=True`). Phông High definition có đủ 98 ký tự tiếng Việt; phông Dạng pixel thì không.

### Gỡ cài đặt

1. Đóng game.
2. Chạy **`Uninstall.bat`**.
3. Trình gỡ khôi phục `IT.VANILLA`, `common_2.xnb.VANILLA`, `common_3.xnb.VANILLA`, `feedback.xnb.VANILLA` về đúng tên gốc, kiểm tra lại SHA-256 của từng tệp, rồi khôi phục `settings.ini` nếu tệp này vẫn còn `Language=IT` và `HDFont=True`. Bản sao lưu và `ScourgeBringerVI.install.json` được xóa sau khi khôi phục thành công.

Nếu tệp trong game đã bị thay bởi bản khác (ví dụ sau khi game cập nhật), trình gỡ để nguyên tệp đó và ghi chú; nếu thiếu bản sao lưu, hãy dùng **Verify / Repair** của Epic, Steam hoặc GOG để tải lại tệp gốc. Nếu bạn đã đổi `settings.ini` sau khi cài, trình gỡ không ghi đè cài đặt mới và giữ lại bản sao lưu.

### Dùng trên máy khác

Chép nguyên thư mục gói sang máy khác rồi chạy `Install.bat`. Không cần cài Python, Node.js, .NET SDK hay Cheat Engine; máy chỉ cần Windows PowerShell có sẵn.

### Sự cố

| Hiện tượng | Cách xử lý |
|---|---|
| Không tìm thấy game | Truyền đường dẫn bằng `-GameDir "D:\..."` hoặc kéo thư mục game lên `Install.bat`. |
| `payload\... does not match patch.json` | Gói bị thiếu/hỏng khi giải nén. Giải nén lại đầy đủ từ ZIP. |
| `... is not the expected original` / lệch SHA-256 | Game đã cập nhật hoặc tệp đã bị mod. Chạy Verify/Repair của Epic/Steam/GOG rồi cài lại; chỉ dùng `-Force` nếu chấp nhận rủi ro. |
| `backup ... does not match the expected original file` | Bản sao lưu `*.VANILLA` không phải bản gốc. Khôi phục game bằng Verify/Repair. |
| Game vẫn hiện tiếng Ý/tiếng Anh | Vào **Cài đặt → Ngôn ngữ** và chọn **Tiếng Việt**. |
| Chữ bị thiếu dấu | Đổi **Hiển thị chữ** sang **Độ nét cao**. |
| Lỗi "ScourgeBringer is running" | Đóng hẳn game rồi chạy lại. |

### Chi tiết kỹ thuật

- Tệp được thay và bản sao lưu (cùng thư mục):
  - `Content\Localizations\IT` ← `IT.VANILLA`
  - `Content\common_2.xnb` ← `common_2.xnb.VANILLA`
  - `Content\common_3.xnb` ← `common_3.xnb.VANILLA`
  - `Content\feedback.xnb` ← `feedback.xnb.VANILLA`
- Cấu hình: `%USERPROFILE%\AppData\LocalLow\Flying Oak Games\ScourgeBringer\settings.ini` (đặt `Language=IT`, `HDFont=True`); sao lưu `settings.ini.ScourgeBringerVI.VANILLA` cùng thư mục.
- Ghi nhận cài đặt: `Content\Localizations\ScourgeBringerVI.install.json`, gồm:
  - `pack`, `installed_at`, `slot`
  - `target`, `backup`, `original_sha256`, `installed_sha256` (cho `IT`)
  - `common2_*`, `common3_*`, `feedback_*` (mỗi nhóm gồm `_target`, `_backup`, `_original_sha256`, `_installed_sha256`)
  - `settings_path`, `settings_backup`, `settings_original_language`, `settings_original_hdfont`
- `common_2.xnb` và `common_3.xnb` là texture 2048x2048; `feedback.xnb` là texture 256x64. Cả ba được giải nén (LZ4), sửa đúng vùng chữ, nén lại và ghi XNB; giải mã lại khớp từng byte với ảnh xem trước.
- Chữ tiếng Việt trong atlas được dựng bằng GDI (Tahoma có hinting) ở kích thước nhỏ để dấu rõ, sau đó ghép vào texture gốc. Logo, tranh nền và huy hiệu quảng bá dùng chung trong atlas được giữ nguyên.
- Định dạng catalog `IT`: GZip chứa `int32` phiên bản (9), rồi từng phần `int32` mã phần + `int32` số mục, mỗi mục `int32` id + độ dài ULEB128 + chuỗi UTF-8.
- Toàn bộ bản dịch, layout atlas và công cụ dựng lại nằm trong thư mục `source\`; không cần cho việc cài đặt.

#### Hash

| Tệp | Bản gốc (VANILLA) | Bản vá |
|---|---|---|
| `Content\Localizations\IT` / `payload\IT` | `7CBF807CFB9719E42EF25B6252CF79C347A4DD24E5C3F22B523E89D8CA085F43` | `7A9943C0D983622AC8AB463B96686A8383E5B406101DE3458FBD21C3552DA740` |
| `Content\common_2.xnb` / `payload\common_2.xnb` | `932B28BF03A72CE79D5987EC1143168A6FDB33AABAEFF3E30088DE64814E77C5` | `D457841C89D6801C2410A0EE85B7E1894A39BE7011F0E5E54849E1135A444719` |
| `Content\common_3.xnb` / `payload\common_3.xnb` | `A46E709EBEFDE8A87B9251535850289AE64D264068113568196716794BC34E42` | `85E60AFE7A9CAB94F3D9314F9C7E1E24AEA675229BD458B38AA3A1C8933DD9A6` |
| `Content\feedback.xnb` / `payload\feedback.xnb` | `A9A75DCCFC7D3F9C7EE6F70168788725BE25921ACAF6FFC34A01820C2B670240` | `CD7C59C229E5C42297EBB404FA1A9EE14144821ED8E19538161CE8AF0C3E80B2` |

- `payload\IT` dài 23.456 byte; catalog sau khi giải nén GZip (chưa nén) có SHA-256 `C83DA48AD3E32F39C4DCCB8A79C5BA26A07F7B26E1ABC6828A56C447B797E335`; catalog `Content\Localizations\EN` gốc có SHA-256 `AE13850C98B66C20797AB2D15639059A1157988B42A4501E9390C4CFCB103F9E`.
- Danh sách đầy đủ mọi tệp trong gói: `SHA256SUMS.txt`; hash từng payload và bản gốc: `patch.json`.

#### Đã kiểm tra / chưa kiểm tra

Đã kiểm tra:
- Dịch đủ 1.268/1.268 mục, đúng số mục từng phần (104, 89, 62, 263, 90, 104, 298, 129, 129); các mục giữ nguyên số liệu, ký hiệu và xuống dòng. Đã rà lại các mục trùng tiếng Anh và các chuỗi dài.
- Mã hóa rồi giải mã catalog cho ra đúng từng byte; 98 ký tự tiếng Việt khác nhau đều có metric và điểm ảnh thật trong `highdef.fnt` / `highdef_00.xnb`.
- 4 tệp trong `payload\` đều mở/giải mã được; 23 + 9 + 11 nhãn trong 3 atlas đã được kiểm tra bằng ảnh xem trước phóng to, không thấy cắt chữ hay mất dấu; các hình ảnh và biểu tượng khác của atlas được giữ nguyên. Rà soát OCR các texture còn lại không thấy chữ vẽ sẵn nào khác.
- Cài, cài lại, gỡ trên bản sao game: cả 4 tệp và `settings.ini` trở về đúng hash gốc. Nâng cấp thực tế từ bản 9 nhãn cũ lên bản này thành công, giữ nguyên bản gốc `*.VANILLA`.
- Chạy game thật với bản vá và chụp màn hình trực tiếp: menu chính (TIẾP TỤC, CÀI ĐẶT, TÁC GIẢ, THOÁT), menu tạm dừng tại Cây Ngân Vang (TIẾP TỤC, CÀI ĐẶT, LƯU VÀ THOÁT), màn hình Cài đặt (CÀI ĐẶT; các thẻ Trò chơi, Đồ họa, Âm thanh, Điều khiển, Trợ năng; Ngôn ngữ = Tiếng Việt; ESC Quay lại), màn hình Continue/tải và khu Cây Ngân Vang đều hiện tiếng Việt. Các chuỗi từ catalog như `KEBAB SÊN`, `Cửa Ngõ Chằng Chịt`, `Tiếng Việt` được nạp trong tiến trình.

Chưa kiểm tra trực tiếp trong game:
- Màn hình **sơ đồ điều khiển** (`common_3.xnb`) và **lớp phủ góp ý F1** (`feedback.xnb`) chưa chụp được trong game đang chạy: sau phiên kiểm tra đầu, game treo ở màn hình tải khi khởi động lại. Hai atlas này mới được kiểm tra ở mức tệp XNB, pixel và ảnh xem trước phóng to. Nếu thấy sai, hãy báo kèm ảnh.
- Chưa chạy trọn một màn chiến đấu thực tế (mới vào tới khu Cây Ngân Vang) và chưa rà soát bằng mắt mọi màn chơi.
- Các bản game khác phiên bản có thể có hash gốc khác; trình cài sẽ dừng nếu không dùng `-Force`.
- Một vài nhãn giao diện rất hẹp có thể bị tràn chữ vì tiếng Việt dài hơn; hãy báo kèm ảnh.

---

## English

A Vietnamese language pack for **ScourgeBringer** on Windows. It replaces four content files (the localization catalog and three UI atlases with baked-in text) and enables Vietnamese in `settings.ini`; `ScourgeBringer.exe`, DLLs, fonts and save files are untouched.

### What it does

- Vietnamese replaces the **Italiano** slot and appears as **Tiếng Việt** in the language list.
- All **1,268 game strings** are translated: UI, items, weapons, skills, blessings, enemies, dialogue and story.
- **23 baked labels** in `Content\common_2.xnb` (main menu, pause menu, in-game menus, realm names, press-any-button), **9 labels** in `Content\common_3.xnb` (controls diagram) and **11 labels** in `Content\feedback.xnb` (F1 feedback overlay) are replaced with Vietnamese.
- Each original is backed up next to it as `*.VANILLA` and restored byte-for-byte by the uninstaller:
  - `Content\Localizations\IT` → `IT.VANILLA`
  - `Content\common_2.xnb` → `common_2.xnb.VANILLA`
  - `Content\common_3.xnb` → `common_3.xnb.VANILLA`
  - `Content\feedback.xnb` → `feedback.xnb.VANILLA`
- `settings.ini` is backed up as `settings.ini.ScourgeBringerVI.VANILLA`, then set to `Language=IT` and `HDFont=True` (the High definition font has all Vietnamese glyphs). Uninstall restores it.
- No save file (`0.sav`) or achievement data is changed.

### Install

1. Extract the pack anywhere.
2. Close the game.
3. Run **`Install.bat`**.
4. If the game is not found:
   ```powershell
   powershell -NoProfile -ExecutionPolicy Bypass -File .\install.ps1 -GameDir "D:\EpicGames\Scourgebringer"
   ```
   You can also drag the game folder onto `Install.bat`.
5. Start the game. The installer already sets `Language=IT` (Tiếng Việt) and `HDFont=True`; if needed, open **Cài đặt → Ngôn ngữ** and choose **Tiếng Việt**.

The installer auto-detects Epic Games, Steam, GOG and common folders. Before writing anything it checks `patch.json`, the SHA-256 of all four payload files, all four target files and existing backups; if any target is not the expected original, it stops without changing anything. Use `-NoSettings` to leave game settings alone, and `-Force` only if you accept the risk with a modified target file.

**Upgrading from an older pack:** run this pack's `Install.bat` over the previous install (the 9-label version that only replaced `IT` and `common_2.xnb`). It reads `ScourgeBringerVI.install.json`, recognises files installed by the previous pack through `*_installed_sha256`, keeps the original `*.VANILLA` backups and replaces only the missing or outdated files.

### In-game notes

- Open **Cài đặt → Ngôn ngữ** and choose **Tiếng Việt** (the former Italiano slot).
- Keep **Hiển thị chữ** on **Độ nét cao** (`HDFont=True`). The High definition font covers all 98 Vietnamese characters; Dạng pixel does not.

### Uninstall

Close the game and run **`Uninstall.bat`**. It restores the four `.VANILLA` backups, verifies each restored SHA-256, then restores `settings.ini` if it still has `Language=IT` and `HDFont=True`; backups and `ScourgeBringerVI.install.json` are removed. Files that no longer match what the pack installed are left untouched with a note. If backups are missing, use Epic/Steam/GOG Verify or Repair. If you changed `settings.ini` after install, the uninstaller keeps your new settings and leaves the backup in place.

### Portable use

Copy the whole folder to another Windows PC and run `Install.bat`. No Python, Node.js, .NET SDK or Cheat Engine is needed; built-in Windows PowerShell 5.1 is enough.

### Verified / not verified

Verified:
- All 1,268/1,268 entries are translated with the original section counts; numbers, symbols and line breaks are preserved. Identical-to-English entries and long strings were audited.
- Catalog encode/decode round-trips byte-for-byte; all 98 distinct Vietnamese characters have metrics and real pixels in `highdef.fnt` / `highdef_00.xnb`.
- All four payload files decode; the 23 + 9 + 11 atlas labels were inspected in enlarged previews with no clipping or lost diacritics, and the untouched atlas art and icons are preserved. An OCR audit of the other textures found no further baked labels.
- Install, reinstall and uninstall on a scratch copy; all four files and `settings.ini` returned to their original hashes. A real upgrade from the previous 9-label pack succeeded and kept the original `*.VANILLA` backups.
- Live game capture with the patch: main menu (TIẾP TỤC, CÀI ĐẶT, TÁC GIẢ, THOÁT), pause menu in Cây Ngân Vang (TIẾP TỤC, CÀI ĐẶT, LƯU VÀ THOÁT), the Settings screen (CÀI ĐẶT; tabs Trò chơi, Đồ họa, Âm thanh, Điều khiển, Trợ năng; Ngôn ngữ = Tiếng Việt; ESC Quay lại), the Continue/loading screen and the Cây Ngân Vang hub are all Vietnamese. Catalog strings such as `KEBAB SÊN`, `Cửa Ngõ Chằng Chịt` and `Tiếng Việt` were present in the running process.

Not verified live:
- The **controls diagram** screen (`common_3.xnb`) and the **F1 feedback overlay** (`feedback.xnb`) were not captured in the running game: after the first live session, relaunching hung on the loading screen. Both atlases are verified at XNB/pixel/preview level only. If something looks wrong, please report it with a screenshot.
- A full combat run was not played (the live test reached the Cây Ngân Vang hub only), and not every screen was checked by eye.
- Other game builds may have different original hashes; the installer stops unless `-Force` is used.
- Very narrow UI labels may overflow with longer Vietnamese text; report it with a screenshot.

### Files changed

- `Content\Localizations\IT`, backup `Content\Localizations\IT.VANILLA`
- `Content\common_2.xnb`, backup `Content\common_2.xnb.VANILLA`
- `Content\common_3.xnb`, backup `Content\common_3.xnb.VANILLA`
- `Content\feedback.xnb`, backup `Content\feedback.xnb.VANILLA`
- `%USERPROFILE%\AppData\LocalLow\Flying Oak Games\ScourgeBringer\settings.ini` (`Language=IT`, `HDFont=True`), backup `settings.ini.ScourgeBringerVI.VANILLA`
- Install record: `Content\Localizations\ScourgeBringerVI.install.json`

Full hashes are in `patch.json` and `SHA256SUMS.txt`; the original/patched table is in the Hash section above.
