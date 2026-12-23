# ScourgeBringer - Gói tiếng Việt v1

Gói tiếng Việt cho **ScourgeBringer** trên Windows. Gói thay 4 tệp nội dung (catalog ngôn ngữ và 3 atlas giao diện có chữ vẽ sẵn) và bật sẵn tiếng Việt trong `settings.ini`; không sửa `ScourgeBringer.exe`, DLL, phông chữ hay tệp lưu game.

---

## Tiếng Việt

### Gói này làm gì

- Thay nội dung ô ngôn ngữ **Italiano** bằng bản dịch tiếng Việt. Trong game, danh sách ngôn ngữ hiện **Tiếng Việt** thay cho Italiano.
- Dịch toàn bộ **1.268 dòng chữ** của game: giao diện, vật phẩm, vũ khí, kỹ năng, phước lành, kẻ địch, hội thoại và cốt truyện.
- Thay **23 nhãn vẽ sẵn** trong `Content\common_2.xnb` bằng font pixel tiếng Việt sắc nét nằm gọn trong đúng ô sprite gốc (không cắt chữ, không tràn khung, giữ nguyên logo/nền/huy hiệu quảng bá).
- Thay **9 nhãn vẽ sẵn** trong `Content\common_3.xnb` (sơ đồ điều khiển); 2 nhãn `BẮN` dùng font pixel để tách rõ dấu `˘` và `´`.
- Thay **11 nhãn** trong `Content\feedback.xnb` (lớp phủ góp ý mở bằng F1); căn lại vị trí `NHẤN [F1] ĐỂ GỬI GÓP Ý` để không chạm viền trắng nút `VIẾT GÓP Ý MỚI`.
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
- Chữ tiếng Việt trong `common_2.xnb` (và 2 nhãn `BẮN` trong `common_3.xnb`) được dựng bằng font pixel riêng (`source/tools/pixel-font.js`) khớp đúng từng ô sprite gốc (`y0..y1`, `x0..x1`), không bị cắt dấu hay tràn ngang. Các nhãn còn lại trong `common_3.xnb` và `feedback.xnb` dựng bằng GDI (Tahoma có hinting). Logo, tranh nền và huy hiệu quảng bá dùng chung trong atlas được giữ nguyên.
- Định dạng catalog `IT`: GZip chứa `int32` phiên bản (9), rồi từng phần `int32` mã phần + `int32` số mục, mỗi mục `int32` id + độ dài ULEB128 + chuỗi UTF-8.
- Toàn bộ bản dịch, layout atlas và công cụ dựng lại nằm trong thư mục `source\`; không cần cho việc cài đặt.

#### Hash

| Tệp | Bản gốc (VANILLA) | Bản vá |
|---|---|---|
| `Content\Localizations\IT` / `payload\IT` | `7CBF807CFB9719E42EF25B6252CF79C347A4DD24E5C3F22B523E89D8CA085F43` | `7A9943C0D983622AC8AB463B96686A8383E5B406101DE3458FBD21C3552DA740` |
| `Content\common_2.xnb` / `payload\common_2.xnb` | `932B28BF03A72CE79D5987EC1143168A6FDB33AABAEFF3E30088DE64814E77C5` | `154953A0D2E3DDD2DB04028BA395ED0338DE3F55160078CA3F631C0D15A2247F` |
| `Content\common_3.xnb` / `payload\common_3.xnb` | `A46E709EBEFDE8A87B9251535850289AE64D264068113568196716794BC34E42` | `C5F2E75B098D729827214551D52A97D34A6AA9A0CF224D315013A586001D99E0` |
| `Content\feedback.xnb` / `payload\feedback.xnb` | `A9A75DCCFC7D3F9C7EE6F70168788725BE25921ACAF6FFC34A01820C2B670240` | `A7BFC30764F7A10ED13C42AED6B533A4A3AC77219E6FA0EA48C2BA44F7C7EF24` |

- `payload\IT` dài 23.456 byte; catalog sau khi giải nén GZip (chưa nén) có SHA-256 `C83DA48AD3E32F39C4DCCB8A79C5BA26A07F7B26E1ABC6828A56C447B797E335`; catalog `Content\Localizations\EN` gốc có SHA-256 `AE13850C98B66C20797AB2D15639059A1157988B42A4501E9390C4CFCB103F9E`.
- Danh sách đầy đủ mọi tệp trong gói: `SHA256SUMS.txt`; hash từng payload và bản gốc: `patch.json`.

#### Đã kiểm tra / chưa kiểm tra

Đã kiểm tra:
- Dịch đủ 1.268/1.268 mục, đúng số mục từng phần (104, 89, 62, 263, 90, 104, 298, 129, 129); các mục giữ nguyên số liệu, ký hiệu và xuống dòng. Đã rà lại các mục trùng tiếng Anh và các chuỗi dài.
- Mã hóa rồi giải mã catalog cho ra đúng từng byte; 98 ký tự tiếng Việt khác nhau đều có metric và điểm ảnh thật trong `highdef.fnt` / `highdef_00.xnb`.
- Bộ kiểm thử tự động `verify-pack.js` (51/51 pass): cả 23/23 nhãn `common_2.xnb` nằm gọn tuyệt đối trong đúng khung sprite gốc (`overflowPixels = 0`), `save-and-exit` đúng `y=1792..1802`, `press-any-button` đúng `y=132..139`, 2 nhãn `BẮN` trong `common_3.xnb` dùng font pixel tách dấu, cả 5 nút cắt trắng trong `feedback.xnb` giữ nguyên viền trắng >= 1px và `NHẤN` cách nút `VIẾT GÓP Ý MỚI` đủ khoảng hở.
- Bộ kiểm thử trình cài `verify-installer.ps1` (11/11 pass): nhận diện chính xác biến môi trường `SCOURGEBRINGER_DIR`, giữ nguyên `settings_original_language=EN` / `settings_original_hdfont=False` từ `.VANILLA` khi cài lại/nâng cấp, gỡ khôi phục đúng byte-exact cả 4 tệp và `settings.ini`.
- Cài nâng cấp thực tế lên `D:\EpicGames\Scourgebringer` thành công; giữ nguyên các bản sao lưu `*.VANILLA` gốc.

Chưa kiểm tra trực tiếp sau bản sửa atlas pixel:
- Ảnh chụp trực tiếp trước đây (bản GDI cũ) xác nhận phần chữ catalog (Settings: `Ngôn ngữ = Tiếng Việt`, các thẻ và tùy chọn) hiển thị tốt, nhưng bản GDI cũ từng bị cắt chữ/dấu ở `common_2.xnb` (`THOÁT`, `TIẾP TỤC`, `LƯU VÀ THOÁT`). Bản sửa font pixel đã pass 51/51 test tự động và kiểm tra bằng ảnh xem trước phóng to, **cần chụp lại trực tiếp trong game** sau khi cấp quyền Epic Online Services (khi mở trực tiếp `ScourgeBringer.exe`, game mở tab `epicgames.com / Request for permission` và đợi ở màn hình tải có vòng xoay hồng).
- Màn hình **sơ đồ điều khiển** (`common_3.xnb`) và **lớp phủ góp ý F1** (`feedback.xnb`) chưa được chụp trực tiếp trong game.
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
- Automated checks pass: `verify-pack.js` (51/51: all 23 `common_2.xnb` pixel-font labels fit strictly inside their exact vanilla sprite boxes with `overflowPixels = 0`; `save-and-exit` fixed to `y=1792..1802`; `press-any-button` fixed to `y=132..139`; both `BẮN` labels in `common_3.xnb` use crisp pixel glyphs with separated breve+acute; all 5 `feedback.xnb` cutouts keep a solid white >= 1 px border and `NHẤN` clears `btn-write`) and `verify-installer.ps1` (11/11: `SCOURGEBRINGER_DIR` typo fixed, `.VANILLA` settings originals preserved on reinstall/upgrade, byte-exact restore on uninstall).
- Upgraded the real install (`D:\EpicGames\Scourgebringer`) cleanly with the original `*.VANILLA` backups preserved.

Not yet live-captured after the pixel-font fix:
- Earlier live captures (with the legacy GDI atlas build) confirmed the catalog text in Settings (`Ngôn ngữ = Tiếng Việt`, tabs, options) rendered cleanly, while exposing clipping in the old GDI `common_2.xnb` labels (`THOÁT`, `TIẾP TỤC`, `LƯU VÀ THOÁT`). The pixel-font fix is verified offline (51/51 automated tests + zoomed previews) and awaits fresh live screenshots once Epic Online Services permission is approved (launching `ScourgeBringer.exe` directly opens `epicgames.com / Request for permission` behind the game window and waits on the pink spinner).
- The **controls diagram** (`common_3.xnb`) and **F1 feedback overlay** (`feedback.xnb`) have not been live-captured yet.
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
