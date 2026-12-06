# The Smurfs 2 - The Prisoner of the Green Stone: Vietnamese Language Pack (Gói Tiếng Việt) v1.0.0

Unofficial Vietnamese localization pack for **The Smurfs 2 - The Prisoner of the Green Stone** (OSome Studio / Microids, GOG build `1.03.01`, Unreal Engine 4.27). Distributed as a standalone, non-destructive add-on pak: `pakchunk99-WindowsNoEditor_P.pak` (287 KB).

- **Zero UE4SS / DLL dependency**: Works standalone with vanilla files. Coexists cleanly alongside **Smurfs 2 Trainer v1.0.0** in either install order.
- **Zero vanilla edits**: Original `pakchunk*-WindowsNoEditor.pak` files, executables, and save games are untouched. Uninstall deletes the override pak cleanly.
- **Complete text coverage**: All **2,764 entries** (`2,397` unique non-empty strings across 5 namespaces in `Game.locres` `en`) translated into natural Vietnamese (`Langs/EN = "Tiếng Việt"`).
- **Full Vietnamese font**: Stages **Be Vietnam Pro Bold** (`SIL OFL 1.1`, 527 glyphs covering every Latin + Vietnamese diacritic) directly as the UE 4.27 UI font (`SMURFS-CHEWY.ufont`, `FredokaOne-Regular.ufont`) with zero tofu/boxes.

[Tóm tắt Tiếng Việt bên dưới](#tiếng-việt)

---

## Install

1. Close **The Smurfs 2** if running.
2. Unzip `Smurfs2-Vietnamese-v1.zip` anywhere.
3. Double-click **`Install.bat`**.
   - Auto-detects the GOG Galaxy install (`gameId 1906012961`), Epic manifests, and common library folders on all fixed drives.
   - Or drag your game folder onto `Install.bat` / run: `Install.bat -GameDir "E:\GOGGalaxy\The Smurfs 2 - The Prisoner of the Green Stone"`
4. Launch the game and keep **Options -> Ngôn Ngữ -> Mặc Định** (Default) or **Tiếng Việt** (`English` slot).

What the installer does: copies `pakchunk99-WindowsNoEditor_P.pak` into `SM2\Content\Paks\`, verifies its SHA-256 hash, backs up any pre-existing `pakchunk99-WindowsNoEditor_P.pak`, and writes `Smurfs2_Vietnamese_install.json`.

## Uninstall

1. Close the game.
2. Double-click **`Uninstall.bat`**. It removes `pakchunk99-WindowsNoEditor_P.pak` and `Smurfs2_Vietnamese_install.json` (and restores any backed-up pak). Manual removal: delete those two files from `SM2\Content\Paks\`.

## What Stays in English / Known Limits

- **Voices & video**: Dialogue speech (`FMOD`) remains in its original audio language; UI banners/textures baked into images or videos (`THE SMURFS 2` logo) stay unchanged.
- **Unlocalized Blueprint strings**: A couple of static Blueprint widget labels not wired through `Game.locres` (observed live: `"Options"` header/tab and `"Return"` footer prompt) remain in English.
- **Screen checks**: Tested live on Title Screen (`Nhấn [Space] để Xì Trum!`), Main Menu (`Chơi Mới`, `Tải`, `Đội Ngũ Thực Hiện`, `Thoát`), Save Slots (`Chọn Tệp Lưu`, `Ô lưu 1`, `Ô Trống`), Settings/Language (`Trợ Năng`, `Ngôn Ngữ`, `Điều Khiển`, `Hình Ảnh`, `Mặc Định`, `Đặt lại`), Loading Screen (`Trái Tim Khu Rừng`, lore text), and 3D gameplay quest/upgrade banners & cutscene dialogue (`Tí Khéo Tay: Alô, Tí Bão Tố à? Cậu nghe thấy bọn tớ nói không?`). Shop/upgrade trees, Codex pages, Co-op/Challenge menus, and mid/late-game chapters were verified by `check_chunk.py` script parity checks (`0` errors) rather than opened screen-by-screen.
- Machine-assisted translation checked by script for every `{variable}`, `<markup>`, hotkey icon token, and line break.

## Source & Credits

- `source\original-en-Game.locres`: Base UE4.27 `en` localization table (`ver 3`, 2,764 entries).
- `source\tools\{locres3.py, mkchunks.py, check_chunk.py, assemble.py}`: Extraction, parity validation, and repak scripts.
- `source\translation\{TRANSLATION_GUIDE.md, all_en.json, out\c00..c13.json}`: Full glossary and 14 validated translation chunks.
- **Font**: Be Vietnam Pro Bold (`BeVietnamPro-OFL.txt`, SIL Open Font License 1.1).
- Packed with `repak` (v11 Zlib, mount point `../../../`).

---

## Tiếng Việt

Gói Việt hóa cho game **The Smurfs 2 - The Prisoner of the Green Stone** (bản GOG `1.03.01`, UE 4.27). Chỉ gồm 1 tệp vá không xâm lấn `pakchunk99-WindowsNoEditor_P.pak`, **không cần UE4SS**, không sửa `.exe` hay `.pak` gốc, không ảnh hưởng file save và dùng chung được với Trainer theo bất kỳ thứ tự cài nào.

- **Dịch đầy đủ**: Toàn bộ **2.764 dòng** (`2.397` chuỗi duy nhất) từ bảng ngôn ngữ gốc (menu, hướng dẫn, hội thoại, kỹ năng, vật phẩm, cốt truyện, phụ đề).
- **Font hiển thị chuẩn**: Dùng font **Be Vietnam Pro Bold** đầy đủ dấu tiếng Việt (`ă â đ ê ô ơ ư` và thanh điệu), không bị lỗi ô vuông.
- **Lưu ý**: Trong **Options -> Ngôn Ngữ**, giữ tùy chọn **Mặc Định** (hoặc **Tiếng Việt**). Một số nhãn cứng nằm trong Blueprint không qua bảng dịch (ví dụ chữ `"Options"` và `"Return"` ở góc dưới) vẫn giữ tiếng Anh.

### Cài đặt & Gỡ bỏ

1. Tắt game, giải nén toàn bộ gói tin.
2. Chạy **`Install.bat`** để tự cài vào thư mục game (hoặc kéo thả thư mục chứa `SM2.exe` vào `Install.bat`).
3. Để gỡ bỏ và khôi phục tiếng Anh nguyên bản, tắt game và chạy **`Uninstall.bat`**.
