# Mark of the Deep: Vietnamese Language Pack (Gói tiếng Việt) v1.0.0

An unofficial Vietnamese translation of **Mark of the Deep** (Mad Mimic, Epic Games Store, game version 2.3.6,
Unreal Engine 5.6.1). It is one small add-on file, `pakchunk99-Windows_P.pak` (1.3 MB). **The game's own files
(the 16 `pakchunk*-Windows.pak` files and the `.exe`) and your save files are never changed.** Uninstall removes
the pack completely.

- **No UE4SS, no DLL, no mod loader.** The pack works alone. It can sit next to the Mark of the Deep trainer.
- Translated: every line of the game's text table (3,221 entries, about 240,000 characters): menus, options,
  HUD, tutorials, quests, journals (people, Old Folk, wildlife, areas), trinkets, tablets, NPC dialogue,
  subtitles, credits, demo and GDC leftovers.
- Fonts: the game's serif font (Cardo) had no glyphs for 64 Vietnamese letters (for example `ấ ầ ẩ ẫ ậ ế ề ể ễ ệ ố ồ ổ ỗ ộ ớ ờ ở ỡ ợ ứ ừ ử ữ ự ơ ư`). The pack ships a copy of
  the font with those letters added (SIL Open Font License, renamed "Cardo VI"). Tone marks render, no boxes.

---

## Install

1. **Close the game.**
2. Unzip the package anywhere.
3. Double-click **`Install.bat`**.
   - It finds the Epic Games install by itself (launcher manifests, then the usual Epic folders on every drive).
   - If it cannot, it asks for the game folder (the folder that contains `MarkOfTheDeep.exe` and `.egstore`).
     You can also run: `Install.bat -GameDir "E:\EpicGames\MarkoftheDeepFLAf5"`
4. Start the game from the Epic Games launcher. Keep **Options > Gameplay > Language = English**. The pack
   replaces the English text with Vietnamese.

The installer copies one file to `<game>\MarkOfTheDeep\Content\Paks\pakchunk99-Windows_P.pak`, checks it by
SHA-256 and writes `MOTD_Vietnamese_install.json` next to it. If another file with the same name is already there,
it is kept as `pakchunk99-Windows_P.pak.bak_<time>` and restored on uninstall.

## Uninstall (undo)

1. Close the game.
2. Double-click **`Uninstall.bat`**.

It deletes the pack's pak and its install record, and restores a previous `pakchunk99` file if there was one.
Nothing else was changed, so the game goes back to English.
Manual way: delete `pakchunk99-Windows_P.pak` and `MOTD_Vietnamese_install.json` from `...\MarkOfTheDeep\Content\Paks`.

---

## What stays in English

- **Voices and sound** (they are FMOD sound banks). The pack is text only.
- **Words drawn inside pictures or movies**: the `MARK OF THE DEEP` logo, art with baked letters, the intro/outro videos if they carry text.
- **Names**: people, ship and crew names (Rookie, Okiros, Angry Mermaid, Leviathan...), and key or button names (Space, Shift, Left Mouse Button...).
- **The language dropdown** still shows `English` (that is the setting you keep).
- Strings from Unreal Engine itself (`Engine` and online-service texts, such as some system pop-ups) are not part of the game's text table.
- The map labels and a few small labels use the engine font Roboto, which has all Vietnamese letters; they look slightly different from the serif text.

## Epic Games notes

- The Epic launcher **does not need to be repaired** for this pack. The pack only adds a file; "Verify" checks the game's own files and does not read it.
- A **game update** can remove extra files in the Paks folder or change the text. If the game goes back to English after an update, run `Install.bat` again. If the update changes the text table, some new lines stay English until the pack is updated.
- If you move the game ("Locate existing install" in the launcher), run `Uninstall.bat` first or move the pak with the folder.
- Tested with game version **2.3.6**, shipping exe SHA-256 `AAC3F02DA980C8C17B709AB725994CA94DD04E560AFC67E20167761C7CA5EDF7`. The game was started directly from `MarkOfTheDeep-Win64-Shipping.exe`; starting from the launcher uses the same files.
- The game language must be **English** (`Language=en-US` in `%LOCALAPPDATA%\MarkOfTheDeep\Saved\Config\Windows\GameUserSettings.ini`). The installer only warns if it is another language. It never edits that file.

## Known limits

- Machine-assisted translation by a model, checked by script for every `{placeholder}`, `<tag>`, `[tag]` and line break. Some wording may be unnatural; names and place names follow `source/translation/GUIDE.md`.
- Checked live: splash, main menu, settings, gameplay options, save slots, pause menu, inventory, map, journal, quest log, credits, in-world tutorial text. **Not checked live:** NPC dialogue boxes, tablets reading, boss and area-title banners, shrine and shop screens, the Coliseum mode, and the end of the game. Long lines in those places could be cut off or wrap badly.
- Vietnamese is longer than English by about 15 to 30 percent, so tight buttons may look crowded.
- The tutorial text object that uses the baked "Cardo-Bold Renderer" font (`BP_TextTutorial`) was not seen with tone marks beyond the `ĐỂ TẤN CÔNG` hint.

---

## For developers (source/)

```
source/original-en-MarkOfTheDeep.locres   the game's own English text table (v3, 3,221 entries)
source/translation/all_en.json            2,945 unique English texts with namespace/key
source/translation/in, out                51 chunks: English in, Vietnamese out
source/translation/GUIDE.md               rules and glossary
source/tools/locres3.py                   reads/writes UE5 locres v3 (keeps all hashes, rewrites only strings)
source/tools/build_font.py                adds the 64 missing letters to Cardo
source/tools/assemble.py, check_chunk.py  build + parity check (markup, placeholders, line breaks)
```

Pak contents (mount `../../../`, pak version 11, no compression):

```
MarkOfTheDeep/Content/Localization/MarkOfTheDeep/en/MarkOfTheDeep.locres       Vietnamese text in the English slot
MarkOfTheDeep/Content/__Project/Art/Widgets/HUD/Textures/_FONT/Cardo-Bold.ufont      font + Vietnamese letters
MarkOfTheDeep/Content/__Project/Art/Widgets/HUD/Textures/_FONT/Cardo-Regular.ufont   font + Vietnamese letters
```

Build the pak with `repak pack --version V11 <folder>` and name it `pakchunk99-Windows_P`. The scripts in `source/tools` have
absolute paths from the author's PC; edit them before use.

## Credits and licenses

- **Cardo** © 2002-2011 David J. Perry, SIL Open Font License 1.1 (http://scripts.sil.org/OFL). The font in this pack is a modified copy with extra glyphs, renamed "Cardo VI".
- **repak** (Apache-2.0 / MIT) was used to build the pak.
- Mark of the Deep © Mad Mimic. This is an unofficial fan translation for personal, single-player use.

---

## Tóm tắt tiếng Việt

Gói tiếng Việt không chính thức cho **Mark of the Deep** (bản Epic Games, phiên bản 2.3.6). Gói chỉ thêm **một tệp**
`pakchunk99-Windows_P.pak` (1,3 MB). **Không sửa tệp game nào** (16 tệp pak gốc, tệp .exe), không đụng tới file lưu.
Không cần UE4SS hay DLL; dùng chung được với trainer.

- **Đã dịch:** toàn bộ chữ trong bảng văn bản của game (3.221 mục, khoảng 240.000 ký tự): menu, tùy chọn, HUD, hướng dẫn,
  nhiệm vụ, nhật ký, bùa vật, bia đá, hội thoại NPC, phụ đề, đội ngũ.
- **Font:** font Cardo gốc thiếu 64 chữ Việt (`ấ ầ ế ề ố ồ ớ ờ ứ ừ ơ ư`...). Gói kèm bản Cardo đã thêm các chữ này (giấy phép OFL, đổi tên "Cardo VI"), dấu thanh hiện đầy đủ.

**Cài đặt:** đóng game → chạy **`Install.bat`** (tự tìm thư mục Epic; nếu không thấy sẽ hỏi, hoặc
`Install.bat -GameDir "E:\EpicGames\MarkoftheDeepFLAf5"`) → mở game từ Epic Games, giữ **Ngôn ngữ = English**.

**Gỡ bỏ:** đóng game → chạy **`Uninstall.bat`**. Hoặc xóa tay `pakchunk99-Windows_P.pak` và `MOTD_Vietnamese_install.json` trong `...\MarkOfTheDeep\Content\Paks`.

**Vẫn là tiếng Anh:** giọng nói và âm thanh; chữ nằm trong hình ảnh hoặc video (logo MARK OF THE DEEP); tên nhân vật và tên phím; ô chọn
ngôn ngữ vẫn ghi "English"; vài chuỗi hệ thống của Unreal Engine.

**Lưu ý Epic:** gói chỉ thêm một tệp nên không cần "Sửa chữa/Verify". Nếu game cập nhật và quay lại tiếng Anh, chạy lại `Install.bat`.
Chưa kiểm tra trực tiếp: hộp thoại NPC, đọc bia đá, tiêu đề boss/khu vực, cửa hàng, chế độ Coliseum, phần kết game. Bản dịch có hỗ trợ máy, có thể còn câu chưa tự nhiên.
