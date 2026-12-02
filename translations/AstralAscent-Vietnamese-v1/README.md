# Astral Ascent - Vietnamese language pack v1

Game: Astral Ascent 2.7.6 (Epic, folder `AstralAscentuVPSi`). Single-player use.

## English

### What it does
Replaces the game's English text file `dictionary_localisation_english.json` with a Vietnamese translation of all 13,808 text entries
(dialogue, hero barks, spells, Auras, perks, Gambits, menus, credits titles, tutorials, endings).
The original file is kept as `dictionary_localisation_english.json.VANILLA`. The game exe, the saves and the trainer (`winmm.dll`, F10) are not touched.

### Install
1. Close the game.
2. Run `Install.bat`. It finds the game through the Epic manifest, then in `EpicGames\AstralAscentuVPSi` on every drive (E:, F:, ...). Or run
   `powershell -ExecutionPolicy Bypass -File install.ps1 -GameDir "F:\EpicGames\AstralAscentuVPSi"`.
3. Start the game (from the Epic launcher). Open **Options > Gameplay > Text Language** and choose **English**
   (if the game is already set to English you are done; in Vietnamese the menu reads "Lối Chơi > Ngôn Ngữ Văn Bản").
   The English slot now shows Vietnamese. (The game's language list is built into the exe, so there is no new "Tiếng Việt" entry. The language can be switched during play and applies from the next room.)

### Uninstall
Run `Uninstall.bat`. It puts the original English file back (only if the file is still this pack's file) and removes the `.VANILLA` copy.

### After a game update or Epic "Verify"
Epic restores the English file. Run `Install.bat` again. If the game version changed (the exe is not 2.7.6), new texts of that version are not translated.

### What stays English
- Voice acting (English voice lines).
- Text inside pictures and in the exe (developer/debug strings).
- Side files that are not language files: `array_arsenal.json`, `dictionary_spellbook.json`, `description_dictionary.json`, `gamecredits.json` (names), `array_botanist.json`.
  They hold developer notes, formulas and names; the game's own other languages do not translate them either.
- Names of heroes, Zodiacs and people stay as in the original (Ayla, Kiran, Taurus, ...).
- Not tested in a live game session on this PC (the game needs the Epic launcher, which does not know the new install folder yet). Texts may run longer than in English; please report any text that is cut off.

### Check the files
`SHA256SUMS.txt` lists the hash of every file in the pack. Translation sources, glossary and checker are in `source\`.

## Tiếng Việt

### Gói này làm gì
Thay file chữ tiếng Anh của game `dictionary_localisation_english.json` bằng bản dịch tiếng Việt của toàn bộ 13.808 dòng chữ
(hội thoại, câu nói của nhân vật, phép thuật, Aura, kỹ năng, Gambit, menu, tiêu đề phần credits, hướng dẫn, đoạn kết).
File gốc được giữ lại thành `dictionary_localisation_english.json.VANILLA`. File chạy game, file lưu (save) và trainer (`winmm.dll`, phím F10) không bị động tới.

### Cài đặt
1. Tắt game.
2. Chạy `Install.bat`. Gói tự tìm game qua Epic, rồi tìm thư mục `EpicGames\AstralAscentuVPSi` trên mọi ổ đĩa (E:, F:, ...). Hoặc chạy
   `powershell -ExecutionPolicy Bypass -File install.ps1 -GameDir "F:\EpicGames\AstralAscentuVPSi"`.
3. Mở game (từ Epic launcher). Vào **Options > Gameplay > Text Language** và chọn **English**
   (nếu game đang để English thì xong; khi đã là tiếng Việt, menu hiện "Lối Chơi > Ngôn Ngữ Văn Bản").
   Mục English lúc này hiện tiếng Việt. (Danh sách ngôn ngữ nằm trong file exe của game nên không có mục "Tiếng Việt" mới. Có thể đổi ngôn ngữ khi đang chơi, chữ đổi từ phòng kế tiếp.)

### Gỡ cài đặt
Chạy `Uninstall.bat`. Gói trả lại file tiếng Anh gốc (chỉ khi file hiện tại vẫn là file của gói này) và xóa bản `.VANILLA`.

### Sau khi game cập nhật hoặc Epic "Verify"
Epic sẽ trả file tiếng Anh về như cũ. Chạy lại `Install.bat`. Nếu phiên bản game đổi (exe không phải 2.7.6), các chữ mới của phiên bản đó chưa được dịch.

### Phần còn là tiếng Anh
- Giọng lồng tiếng (voice) vẫn là tiếng Anh.
- Chữ nằm trong hình ảnh và trong file exe (chữ dành cho nhà phát triển).
- Các file phụ không phải file ngôn ngữ: `array_arsenal.json`, `dictionary_spellbook.json`, `description_dictionary.json`, `gamecredits.json` (tên người), `array_botanist.json`.
  Đó là ghi chú của nhà phát triển, công thức và tên riêng; các ngôn ngữ khác của game cũng không dịch chúng.
- Tên nhân vật, Zodiac và tên riêng giữ nguyên như bản gốc (Ayla, Kiran, Taurus, ...).
- Chưa thử trong một phiên chơi thật trên máy này (game cần Epic launcher, mà launcher chưa biết thư mục cài mới). Chữ tiếng Việt thường dài hơn tiếng Anh; nếu thấy chữ bị cắt, hãy báo lại.

### Kiểm tra file
`SHA256SUMS.txt` ghi mã băm của từng file trong gói. Nguồn bản dịch, bảng thuật ngữ và công cụ kiểm tra nằm trong thư mục `source\`.
