# Ghi chú reverse engineering - ScourgeBringer

## Môi trường

- Game: **ScourgeBringer** (PC/Windows), thư mục thử nghiệm `D:\EpicGames\Scourgebringer`.
- `ScourgeBringer.exe` SHA-256: `3660F18519C85828F7A080A3570917E3EDEDE0B2C263649C84352B3EF4314ABD`.
- Tham chiếu kỹ thuật: Drake-Trainer `trainers/23.Scourgebringer` xác nhận đây là **Native AOT 64-bit**, không có CLR/Mono runtime.

## Nhận diện engine

- `ScourgeBringer.exe` là PE x64, đi kèm `SDL2.dll`, `fmod.dll`, `fmodstudio.dll`, `EOSSDK.dll`.
- Nội dung nằm trong `Content\*.xnb` và các catalog không đuôi.
- Chuỗi trong binary cho thấy `MonoGame.Framework`, `SpriteFontReader`, `BMFont`, `Content/Localizations/`, `LocalizationResources`, `_enabledLanguages`, `ChangeLanguage`, `GetNextLanguage`, `GetPrevLanguage`.
- Kết luận: game dùng **MonoGame/FNA-style engine**, nội dung XNB, font BMFont, không phải Unity/Unreal.

## Định dạng file ngôn ngữ

Mỗi file trong `Content\Localizations\` (EN, SP, JP, ...) là một **GZip** chứa catalog nhị phân:

```
int32 version = 9
lặp lại:
    int32 sectionId
    int32 entryCount
    lặp lại entryCount lần:
        int32 id
        ULEB128 byteLength
        UTF-8 text[byteLength]
```

- 9 phần, tổng cộng **1.268 mục**.
- Số mục từng phần: `104, 89, 62, 263, 90, 104, 298, 129, 129`.
- Không có placeholder `{0}`; cần giữ nguyên số, `%`, `<3`, `BLAST.32`, tên riêng và ký tự xuống dòng.
- Công cụ `tools/loc-tool.js` giải mã/ghi lại chính xác từng byte (đã kiểm tra round-trip).
- `tools/build-package.js` ghi GZip theo đúng header của .NET `GZipStream` trên Windows (XFL=4, OS=0) và kiểm tra hash payload với `patch.json`.

## Lựa chọn ngôn ngữ

- Game có **danh sách mã ngôn ngữ cố định**; thêm file mã mới (ví dụ `VI`) không được nạp vào danh sách.
- Đã kiểm chứng: đặt `Language=IT` trong `settings.ini` và thay file `IT` bằng catalog thử nghiệm thì các chuỗi đánh dấu được nạp vào bộ nhớ tiến trình.
- Vì vậy bản vá dùng **ô Italiano** và đổi tên hiển thị bên trong catalog thành **Tiếng Việt**.

## settings.ini

Đường dẫn thực tế:

`%USERPROFILE%\AppData\LocalLow\Flying Oak Games\ScourgeBringer\settings.ini`

Các khóa liên quan:

```ini
Language=IT
HDFont=True
```

- `HDFont=False` dùng font Pixelated; font này thiếu nhiều ký tự tiếng Việt.
- `HDFont=True` dùng font High definition; font này có đủ ký tự tiếng Việt.
- Bản cài đặt sao lưu `settings.ini` thành `settings.ini.ScourgeBringerVI.VANILLA`, đặt hai giá trị trên, và khôi phục khi gỡ (chỉ khi `settings.ini` vẫn còn đúng hai giá trị này).

## Font

- `Content\Fonts\highdef.fnt`: BMFont nhị phân, 2.784 glyph, atlas 2048x1024.
- `Content\Fonts\highdef_00.xnb`: XNB nén LZ4, giải nén được texture 2048x1024, dữ liệu 32-bit.
- Đã giải nén atlas và kiểm tra từng hình chữ nhật: **98/98 ký tự tiếng Việt khác nhau** đều có metric và có điểm ảnh thật.
- `pixelated.fnt` chỉ có 502 glyph và thiếu 58 ký tự tiếng Việt dựng sẵn; vì vậy bản vá bật High definition thay vì sửa font pixel.

## Chữ vẽ sẵn trong các atlas

Game không lấy toàn bộ chữ giao diện từ catalog: nhiều nhãn được vẽ sẵn thành ảnh trong atlas XNB. Khi dùng ô `IT`, game hiển thị hàng tiếng Ý (hoặc vùng chữ tiếng Anh dùng chung) của atlas, nên phải vá thêm các atlas này.

### `Content\common_2.xnb` - 23 nhãn

- Atlas texture 2048x2048 chứa logo, tranh nền, sprite trang trí và các hàng chữ của nhiều ngôn ngữ.
- Hàng tiếng Ý nằm ở y khoảng 1088-1098 (menu chính, menu tạm dừng, nhãn trong game), 1792-1803 (LƯU VÀ THOÁT), 1440-1451 (tên các cõi); riêng NHẤN BẤT KỲ NÚT NÀO ở vùng (487,132)-(575,142).
- 23 nhãn được thay (layout trong `source/baked-menu-vi.json`):
  - Menu chính: CHƠI MỚI, TIẾP TỤC, CÀI ĐẶT, TÁC GIẢ, THOÁT.
  - Menu tạm dừng: TIẾP TỤC (resume), CHƠI LẠI, VỀ MÀN HÌNH CHÍNH, LƯU VÀ THOÁT.
  - Nhãn trong game: BẢN ĐỒ, CÂY KỸ NĂNG, BÀN THỜ MÁU, THỬ LUYỆN SẼ TIẾP DIỄN..., RỄ HỖN MANG.
  - Tên cõi: CÂY NGÂN VANG, CÕI CHƯA BIẾT, CỬA NGÕ CHẰNG CHỊT, PHÁO ĐÀI TĨNH LẶNG, HỐ HOANG TÀN, NHỮNG BỨC TƯỜNG SỐNG, THẾ GIỚI CŨ, MIỀN BÊN KIA.
  - KHÁC: NHẤN BẤT KỲ NÚT NÀO.
- Cách vá: xóa đúng ô chữ Ý (nới 1 px), dựng chữ tiếng Việt bằng GDI có hinting (Tahoma) qua `tools/render-gdi-words.ps1`, ghép vào texture, nén lại LZ4 và ghi XNB.
- Logo game/nhà phát hành, tranh nền và huy hiệu quảng bá dùng chung (không thuộc hàng chữ theo ngôn ngữ) được giữ nguyên.

### `Content\common_3.xnb` - 9 nhãn

- Atlas texture 2048x2048 chứa sơ đồ điều khiển tay cầm; nhãn tiếng Ý nằm quanh vùng (1177,733)-(1362,886).
- 9 nhãn được thay (layout trong `source/controls-vi.json`): ĐIỀU KHIỂN (tiêu đề, đậm), LƯỚT, CHÉM, ĐẬP, BẮN (trên), CHẠY, NHẢY, BẮN (dưới), TIẾP TỤC (nút).
- Màu chữ lấy theo màu gốc: cam `[255,173,59]` cho nhãn trên nền tối, tím `[31,24,51]` cho chữ trên nút TIẾP TỤC; nút được nới rộng để chứa chữ dài hơn.
- Cùng quy trình GDI + LZ4 + kiểm tra round-trip như `common_2.xnb`.

### `Content\feedback.xnb` - 11 nhãn

- Atlas nhỏ 256x64, là một **mặt nạ trắng phẳng** (4 màu, alpha nhị phân): nền trong suốt, hình/nét trắng, chữ trên nút là lỗ khoét (alpha = 0).
- 11 nhãn của lớp phủ góp ý (mở bằng F1) được thay (layout trong `source/feedback-vi.json`): QUAY LẠI GAME, VIẾT GÓP Ý MỚI, GÓP Ý TRƯỚC ĐÓ, GỬI (2 nút), NHẤN, ĐỂ GỬI GÓP Ý, GÓP Ý ĐƯỢC ẨN DANH, VÀ CHIA SẺ TRÊN DISCORD, GÓP Ý MỚI, GÓP Ý TRƯỚC ĐÓ (tiêu đề lớn).
- Cách vá:
  - Nút và chữ trên nút (`cutout`/`send`): tô trắng lại vùng nút rồi khoét lỗ chữ mới (`alpha = 255 - gdiAlpha`).
  - Dòng thông tin và tiêu đề lớn (`text`/`title`): xóa vùng cũ, vẽ lại nét trắng từ glyph GDI.
  - Phím F1 (keycap) được cắt nguyên khối từ vị trí cũ và dán sang vị trí mới; mặt cười, biểu tượng Discord và biểu tượng điều hướng được giữ nguyên.
- Kiểm tra round-trip XNB và đối chiếu số pixel thay đổi; xem trước phóng đại `work\textures\feedback-vi-full-6x.png`, `feedback-vi-left-8x.png`, `feedback-vi-right-8x.png`.

### Rà soát các texture khác

- Đã giải nén toàn bộ `Content\*.xnb` dạng texture và chạy OCR (`work\ocr-textures.txt`, `work\ocr-common2-tiles.txt`, `work\ocr-common2-opaque-boxes.txt`).
- Các atlas `common_0`, `common_1`, `common_4`..`common_14` và `background_*` chỉ chứa sprite, icon, số và hình nền; không thấy thêm nhãn chữ vẽ sẵn nào ngoài `common_2`, `common_3`, `feedback`.
- Đây là rà soát tự động bằng OCR, không thay thế việc kiểm tra bằng mắt mọi cảnh; người chơi nếu thấy chữ lạ còn sót thì nên báo kèm ảnh.

## Thiết kế bản vá

- Thay 4 tệp nội dung:
  - `Content\Localizations\IT` (sao lưu `IT.VANILLA`)
  - `Content\common_2.xnb` (sao lưu `common_2.xnb.VANILLA`)
  - `Content\common_3.xnb` (sao lưu `common_3.xnb.VANILLA`)
  - `Content\feedback.xnb` (sao lưu `feedback.xnb.VANILLA`)
- `settings.ini` được sao lưu `settings.ini.ScourgeBringerVI.VANILLA` và đặt `Language=IT`, `HDFont=True`.
- Không sửa `ScourgeBringer.exe`, DLL, font hay file lưu `0.sav`.
- Ghi manifest `Content\Localizations\ScourgeBringerVI.install.json` gồm:
  - `pack`, `installed_at`, `slot`
  - `target`, `backup`, `original_sha256`, `installed_sha256` (cho `IT`)
  - `common2_target`, `common2_backup`, `common2_original_sha256`, `common2_installed_sha256`
  - `common3_*` và `feedback_*` tương tự
  - `settings_path`, `settings_backup`, `settings_original_language`, `settings_original_hdfont`
- Trình cài kiểm tra toàn bộ payload, tệp đích và bản sao lưu trước khi ghi; tự nhận diện bản vá cũ qua `*_installed_sha256` trong manifest để nâng cấp tại chỗ mà không mất bản gốc `*.VANILLA`.
- Trình gỡ khôi phục từng tệp, kiểm tra hash bản gốc, rồi khôi phục `settings.ini` nếu vẫn đúng giá trị đã đặt; xóa bản sao lưu và manifest.

## Hash

| Tệp | SHA-256 |
|---|---|
| `Content\Localizations\IT` gốc (VANILLA) | `7CBF807CFB9719E42EF25B6252CF79C347A4DD24E5C3F22B523E89D8CA085F43` |
| `payload\IT` (bản Việt) | `7A9943C0D983622AC8AB463B96686A8383E5B406101DE3458FBD21C3552DA740` |
| Catalog `VI` sau giải nén GZip | `C83DA48AD3E32F39C4DCCB8A79C5BA26A07F7B26E1ABC6828A56C447B797E335` |
| `Content\Localizations\EN` gốc | `AE13850C98B66C20797AB2D15639059A1157988B42A4501E9390C4CFCB103F9E` |
| `Content\common_2.xnb` gốc (VANILLA) | `932B28BF03A72CE79D5987EC1143168A6FDB33AABAEFF3E30088DE64814E77C5` |
| `payload\common_2.xnb` (bản Việt) | `D457841C89D6801C2410A0EE85B7E1894A39BE7011F0E5E54849E1135A444719` |
| `Content\common_3.xnb` gốc (VANILLA) | `A46E709EBEFDE8A87B9251535850289AE64D264068113568196716794BC34E42` |
| `payload\common_3.xnb` (bản Việt) | `85E60AFE7A9CAB94F3D9314F9C7E1E24AEA675229BD458B38AA3A1C8933DD9A6` |
| `Content\feedback.xnb` gốc (VANILLA) | `A9A75DCCFC7D3F9C7EE6F70168788725BE25921ACAF6FFC34A01820C2B670240` |
| `payload\feedback.xnb` (bản Việt) | `CD7C59C229E5C42297EBB404FA1A9EE14144821ED8E19538161CE8AF0C3E80B2` |

## Kiểm chứng

- Catalog giải mã/ghi lại khớp từng byte; 1.268/1.268 mục dịch, đúng số mục từng phần, đúng số dòng xuống và số liệu. Đã rà 169 mục trùng tiếng Anh và 2 chuỗi dài còn tiếng Anh; tất cả đều được rà soát và chấp nhận (tên riêng, ký hiệu hoặc chuỗi không cần dịch).
- Chạy game với `Language=IT`, `HDFont=True`: tìm thấy `KEBAB SÊN`, `Cửa Ngõ Chằng Chịt` và `Tiếng Việt` trong bộ nhớ tiến trình (UTF-16).
- 4 payload đều mở/giải mã được; atlas sửa xong round-trip đúng từng byte; ảnh xem trước phóng to của 23 + 9 + 11 nhãn không thấy cắt chữ hay mất dấu.
- Cài mới, cài lại (idempotent), gỡ trên bản sao game (`work\test-game`, `work\test-profile`): cả 4 tệp và `settings.ini` trở về đúng hash gốc (kể cả byte-exact).
- Nâng cấp trên bản cài thật từ bản 9 nhãn cũ: 4 tệp cài đặt khớp payload, 4 bản `*.VANILLA` khớp bản gốc, manifest đủ 4 mục.
- Kiểm tra trực tiếp trong game thật (chụp màn hình bằng `work\live-shot.ps1`, điều khiển bằng `work\live-keys.ps1` với scan code thật và toạ độ vật lý DPI-aware):
  - Menu chính: TIẾP TỤC, CÀI ĐẶT, TÁC GIẢ, THOÁT; dòng quảng bá "Tham gia Discord của chúng tôi".
  - Menu tạm dừng tại Cây Ngân Vang: TIẾP TỤC, CÀI ĐẶT, LƯU VÀ THOÁT.
  - Màn hình Cài đặt: tiêu đề CÀI ĐẶT, các thẻ Trò chơi / Đồ họa / Âm thanh / Điều khiển / Trợ năng, Ngôn ngữ = Tiếng Việt, các dòng tiếng Việt, ESC Quay lại.
  - Màn hình Continue/tải và khu Cây Ngân Vang hiện tiếng Việt; di chuyển bằng phím D hoạt động.
- Lưu ý: khi kiểm tra bằng Continue trên hồ sơ thật, game tự động lưu nên thời gian sửa đổi của `0.sav` thay đổi (kích thước vẫn 599 byte); bản thân trình cài/trình gỡ không đọc hay ghi tệp lưu.
- Chưa chụp được trực tiếp màn hình sơ đồ điều khiển (`common_3.xnb`) và lớp phủ góp ý F1 (`feedback.xnb`): sau phiên kiểm tra đầu, các lần khởi động lại game bị treo ở màn hình tải (có icon xoay nhỏ). Hai atlas này được kiểm chứng ở mức XNB/pixel/ảnh xem trước.
- Chưa chạy trọn một màn chiến đấu thực tế và chưa kiểm tra các bản game khác phiên bản.
