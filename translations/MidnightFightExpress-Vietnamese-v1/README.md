# Midnight Fight Express - Vietnamese pack v1 / Bản Việt hóa v1

## English

Adds **Tiếng Việt** as an extra language in Midnight Fight Express (GOG build, Unity 2020.3.32f1, `GameAssembly.dll` SHA-256 `680D78DD639BC7F57E90906501F2AB097DB3EE9B4A707A061CC8FD0AA8B0E9C2`).
No game file is changed and no language is removed. The pack is one `winmm.dll` (a proxy that hooks the game's LocalizationManager) and one text file `MFEVietnamese\strings_vi.tsv` (3,189 strings: menus, HUD, hideout, skills, dialogue).

### Install
1. Close the game.
2. Run `Install.bat`. It finds the game through the GOG registry key, or you can drag the game folder onto `Install.bat`.
3. Start the game. Open **Settings > Language** and pick **Tiếng Việt** (it is the last entry in the list).

If the game's `GameAssembly.dll` is a different build, the installer stops. Use `-Force` only if you know what you are doing.
If another `winmm.dll` is already in the game folder, it is kept as `winmm.dll.orig` and restored on uninstall.

### Uninstall
Run `Uninstall.bat`. It removes only the files listed in `MidnightFightExpress_Vietnamese_install_manifest.txt`. Switch the game back to English first (Settings > Language), because the language choice is stored by the game.

### Trainer
The pack does not touch `version.dll` or `MFETrainer\`, so it can be installed before or after the trainer pack.

### Notes
- Character names and brand names stay in English on purpose.
- Strings that were empty in the English file stay empty.
- If a key is missing in the Vietnamese file, the game shows the English text.
- Third-party: MinHook (BSD 2-clause), see `licenses\`. Source for the DLL and the translation tools is in `source\`.

## Tiếng Việt

Gói này thêm **Tiếng Việt** vào Midnight Fight Express (bản GOG, Unity 2020.3.32f1). Không sửa file nào của game và không xóa ngôn ngữ nào.

### Cài đặt
1. Tắt game.
2. Chạy `Install.bat`. Trình cài tự tìm thư mục game qua registry của GOG, hoặc bạn kéo thả thư mục game lên `Install.bat`.
3. Mở game, vào **Cài đặt (Settings) > Ngôn ngữ (Language)** và chọn **Tiếng Việt** (mục cuối danh sách).

Nếu `GameAssembly.dll` khác bản được hỗ trợ, trình cài sẽ dừng lại.
Nếu trong thư mục game đã có `winmm.dll` khác, nó được giữ thành `winmm.dll.orig` và khôi phục khi gỡ.

### Gỡ cài đặt
Đổi game về English trước (Settings > Language), rồi chạy `Uninstall.bat`. Nó chỉ xóa các file ghi trong `MidnightFightExpress_Vietnamese_install_manifest.txt`.

### Trainer
Gói không đụng tới `version.dll` hay `MFETrainer\`, nên cài trước hay sau trainer đều được.

### Ghi chú
- Tên nhân vật và tên thương hiệu được giữ nguyên tiếng Anh.
- Nếu thiếu một chuỗi, game hiển thị bản tiếng Anh của chuỗi đó.
