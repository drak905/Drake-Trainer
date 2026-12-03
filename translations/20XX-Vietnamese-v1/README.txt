20XX - Ban Viet hoa / Vietnamese language patch (v1)
=====================================================
Game: 20XX v1.42.13 EGS (Epic Games Store), Windows.

------------------------------------------------------------
TIẾNG VIỆT
------------------------------------------------------------
Đây là gì?
  Bản Việt hóa cho 20XX: menu, tùy chọn, vật phẩm, thoại, mẹo, kỹ năng, trùm... (khoảng 1.600 đoạn văn, gần 23.000 từ).
  Tên riêng (tên trùm, tên vài vật phẩm, tên nhân vật) được giữ nguyên tiếng Anh.

QUAN TRỌNG - đọc trước khi cài
  * Bản Việt hóa THAY THẾ tiếng Ý (Italiano). Trong game, mục "Tiếng Việt" nằm đúng chỗ của tiếng Ý.
    Các ngôn ngữ khác (English, Português...) không đổi.
  * Patch chỉ thay các tệp dữ liệu (thư mục data và fonts). KHÔNG sửa 20XX.exe, không có DLL, không có mã chạy thêm.
  * Chỉ dùng cho đúng bản v1.42.13 EGS. Bản khác: trình cài đặt sẽ từ chối và không đổi gì.
  * Cần có game bản gốc đã mua. Patch không chứa game.

Cài đặt
  1. Giải nén cả thư mục (hoặc tệp zip) ra một nơi bất kỳ. Đóng game.
  2. Bấm đúp "Install.bat".
     Trình cài tự tìm game (qua Epic Games Launcher hoặc tìm trên ổ đĩa). Nếu không tìm thấy, mở CMD và gõ:
         Install.bat "D:\Duong\Dan\TwentyXX"
  3. Vào game: Settings (Cài đặt) > Language (Ngôn ngữ) > bấm Space để sửa > mũi tên phải đến "Tiếng Việt" > bấm Space.
     Lựa chọn được nhớ cho lần chạy sau.
  Trình cài sao lưu tệp gốc vào thư mục "VietnamesePatch_backup" trong thư mục game, kiểm tra bằng mã băm SHA-256.

Gỡ cài đặt
  * Bấm đúp "Uninstall.bat": trả lại tiếng Ý và toàn bộ tệp gốc (kiểm tra bằng mã băm).
  * Hoặc dùng Epic Games Launcher > 20XX > ... > Verify (Xác minh): Epic tự khôi phục tệp gốc, và Việt hóa sẽ bị gỡ.
    Mỗi lần Epic cập nhật hoặc Verify game, bản Việt hóa có thể bị ghi đè; chạy lại Install.bat là được.

Lưu ý
  * Lỗi hiển thị: vài nhãn dài có thể bị xuống dòng. Báo lỗi kèm ảnh chụp nếu gặp.
  * Phông chữ: các chữ có dấu được ghép từ chính phông Prototype của game và phông mgenplus (Apache 2.0) có sẵn trong thư mục game.
  * Hash: SHA256SUMS.txt liệt kê mã băm mọi tệp trong gói. Mã nguồn công cụ và bản dịch nằm trong thư mục "source".

------------------------------------------------------------
ENGLISH
------------------------------------------------------------
What is this?
  A Vietnamese translation for 20XX: menus, options, item cards, dialogue, tips, skulls, bosses
  (about 1,600 unique texts, about 23,000 words). Proper names (bosses, some items, characters) stay in English.

IMPORTANT - read before installing
  * Vietnamese REPLACES the Italian slot. In game the "Tiếng Việt" entry sits where "Italiano" was.
    All other languages are unchanged.
  * The patch only replaces data files (folders data and fonts). It does NOT modify 20XX.exe, adds no DLL and no code.
  * Only for the exact build v1.42.13 EGS. On any other build the installer refuses and changes nothing.
  * You need your own copy of the game. The patch contains no game.

Install
  1. Unzip the whole folder anywhere. Close the game.
  2. Double-click "Install.bat". It finds the game by the Epic launcher manifest or by searching the drives.
     If it cannot, open a command prompt and run:   Install.bat "D:\Path\To\TwentyXX"
  3. In the game: Settings > Language > press Space to edit > press Right until "Tiếng Việt" > press Space.
     The choice is remembered.
  The installer backs up the original files to "VietnamesePatch_backup" inside the game folder and checks every file by SHA-256.

Uninstall
  * Double-click "Uninstall.bat": the Italian language and all original files come back (hash checked).
  * Or use Epic Games Launcher > 20XX > ... > Verify. Epic restores the original files, which removes the patch.
    A game update or Verify can overwrite the patch; just run Install.bat again.

Notes
  * A few long labels may wrap. Please report with a screenshot.
  * Fonts: accented letters are composed from the game's own Prototype font plus the mgenplus font (Apache 2.0) that ships in the game folder.
  * SHA256SUMS.txt lists the hash of every file in this pack. Tools and translations are in "source".
