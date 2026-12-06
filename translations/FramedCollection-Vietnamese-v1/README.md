# FRAMED Collection — Vietnamese Language Pack v1 / Gói Tiếng Việt v1

Native-priority Vietnamese PC UI localization (**36 PNG textures**) for **FRAMED Collection** (`GOG buildId 59864470185306663`). Zero DLLs and zero vanilla file edits are required: `Framed.exe`'s built-in `Win32File::ResolveFilePath` (`0x10A7830`) automatically loads `assets\mod\ui\...` ahead of all vanilla asset folders (`assets\en\`, `assets\win\`, `assets\base\`).

Coexists completely independently with `FramedCollection-Trainer-v1`.

## Coverage / Phạm vi dịch thuật

- **Collection Launcher (`BỘ SƯU TẬP FRAMED`)**: `FRAMED`, `FRAMED 2`, `CÀI ĐẶT`, `THOÁT`
- **FRAMED 1 & 2 Menus**: `CHƠI`, `TIẾP TỤC`, `TRÒ CHƠI MỚI`, `CHỌN MÀN`, `CHƠI NGAY`, `TẠM DỪNG`, `CHẾ ĐỘ CHƠI`, `XÓA TIẾN TRÌNH`, `ĐẶT LẠI TIẾN TRÌNH`
- **Settings & Audio/Window Controls (`CÀI ĐẶT`)**: `CỬA SỔ`, `MÀN HÌNH`, `ÂM THANH`, `ĐIỀU KHIỂN`, `TÍN DỤNG / TÁC GIẢ`, `QUAY LẠI`, `MENU CHÍNH`, `CHỨNG THƯ`, `GIẤY PHÉP`
- **PC Controls Guide (`ĐIỀU KHIỂN`, `controls_pc.png` 2880x1620)**: Localized hints (`NHẤN ĐỂ PHÁT`, `KÉO KHUNG ĐỂ DI CHUYỂN`, `NHẤN ĐỂ BẮT ĐẦU`, `DỪNG / TIẾP TỤC`, `TUA NHANH`, `CHỌN / CHẤP NHẬN`) while keeping original keycap & controller artwork intact.
- Rendered with **Be Vietnam Pro Bold** (`SIL Open Font License 1.1`, see `BeVietnamPro-OFL.txt`).

## Install / Cài đặt

1. Extract this archive anywhere.
2. Double-click **`Install.bat`** (auto-detects `FRAMED Collection` via GOG ID `1974250642` / common paths, or drag the game folder onto `Install.bat`).
   - Scriptable install:
     `powershell -NoProfile -ExecutionPolicy Bypass -File .\Install.ps1 -GameDir "E:\GOGGalaxy\FRAMED Collection" -Quiet`
3. Launch the game normally.

## Uninstall / Gỡ cài đặt

- Double-click **`Uninstall.bat`** to remove all 36 `assets\mod\ui\` textures and `FramedVietnamese_install_manifest.txt`, leaving all vanilla files intact.
