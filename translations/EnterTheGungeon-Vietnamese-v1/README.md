# Enter the Gungeon - Vietnamese language pack v1 / Bản Việt hóa Enter the Gungeon v1

Game: Enter the Gungeon 2.1.9 (Epic Games build, folder `EnterTheGungeon`, `EtG.exe`). Single-player use. No game file is edited.

## English

**What it does.** Adds a 12th language, **TIẾNG VIỆT**, to the game's language option. About 5,900 texts are translated (menus, dialogue, items, guns, enemies, bosses, synergies, intro). The pack is a BepInEx 5 plugin (`EtGVietnamese.dll`) with its text files and one font (Noto Sans SemiBold, SIL OFL, licence included). It uses the game's unused `RUBEL_TEST` language slot, so saves stay valid.

**Install**
1. Close the game.
2. Run `Install.bat`. It finds the Epic install by itself (Epic manifests, then drive search). If it asks, drag the game folder (the one with `EtG.exe`) into the window.
3. Start the game. Go to **Options > Gameplay > Language** and pick the last entry, **TIẾNG VIỆT** (the language changes as soon as you step to it; press Confirm / Save to keep it).

The installer only works with game version 2.1.9 (it checks `EtG.exe` and `Assembly-CSharp.dll` by hash) and refuses any other build.

**Undo.** Run `Uninstall.bat`. It first saves a copy of your `Slot*.options` files (hash-checked, in `EtGVietnamese_options_backup` inside the game folder) and sets a saved Vietnamese language back to English. Then it removes only this pack's files. The shared BepInEx files are removed only when no other plugin (for example the trainer pack) is left.

**Shared BepInEx.** This pack and the Enter the Gungeon trainer pack use the same BepInEx 5.4.23.3 files. Install order does not matter.

**What stays English.** Names of guns, items, bosses and enemies when a Vietnamese name read badly, "Gungeon", "Gungeoneer", "Ammonomicon", "Hegemony", and a few text that the game builds from sprites. Missing texts fall back to English.

**Notes.** If a text is cut off or overlaps, tell us on which screen. Source code is in `source\`. Font licence: `NotoSans-OFL.txt`.

## Tiếng Việt

**Gói này làm gì.** Thêm ngôn ngữ thứ 12, **TIẾNG VIỆT**, vào mục chọn ngôn ngữ của game. Khoảng 5.900 đoạn văn bản được dịch (menu, hội thoại, vật phẩm, súng, kẻ địch, trùm, hiệp lực, phần mở đầu). Gói là một plugin BepInEx 5 (`EtGVietnamese.dll`) kèm file chữ và một phông duy nhất (Noto Sans SemiBold, giấy phép SIL OFL, có kèm). Gói dùng ô ngôn ngữ thử `RUBEL_TEST` của game nên file lưu vẫn hợp lệ. Không sửa file nào của game.

**Cài đặt**
1. Tắt game.
2. Chạy `Install.bat`. Công cụ tự tìm thư mục cài của Epic. Nếu hỏi, hãy kéo thư mục game (thư mục có `EtG.exe`) vào cửa sổ.
3. Vào game, chọn **Options > Gameplay > Language** rồi chọn mục cuối cùng, **TIẾNG VIỆT** (ngôn ngữ đổi ngay khi chọn; nhấn Xác nhận / Lưu để giữ lại).

Bộ cài chỉ chạy với game bản 2.1.9 (kiểm tra `EtG.exe` và `Assembly-CSharp.dll` bằng mã băm) và từ chối bản khác.

**Gỡ bỏ.** Chạy `Uninstall.bat`. Trước hết nó sao lưu các file `Slot*.options` (có kiểm tra mã băm, trong thư mục `EtGVietnamese_options_backup` của game) và đặt ngôn ngữ đã lưu về tiếng Anh. Sau đó chỉ xóa file của gói này. Các file BepInEx dùng chung chỉ bị xóa khi không còn plugin nào khác (ví dụ gói trainer).

**BepInEx dùng chung.** Gói này và gói trainer Enter the Gungeon dùng chung bộ BepInEx 5.4.23.3. Cài gói nào trước cũng được.

**Phần còn để tiếng Anh.** Tên súng, vật phẩm, trùm và kẻ địch khi tên tiếng Việt nghe không hay; "Gungeon", "Gungeoneer", "Ammonomicon", "Hegemony"; vài đoạn chữ do game ghép từ hình. Chữ chưa dịch sẽ hiện bằng tiếng Anh.

**Ghi chú.** Nếu thấy chữ bị cắt hoặc chồng, hãy báo ở màn hình nào. Mã nguồn nằm trong `source\`. Giấy phép phông: `NotoSans-OFL.txt`.
