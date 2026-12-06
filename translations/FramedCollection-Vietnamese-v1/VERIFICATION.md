# FRAMED Collection Vietnamese Pack v1 — Verification Report

## Native Engine Loader Mechanism
- `Win32File::FileExists` (`0x10A7C60`) and `Win32File::ResolveFilePath` (`0x10A7830`) search `../assets/mod/<relPath>` (`0x10A74A0`) prior to `../assets/<lang>/`, `../assets/win/`, and `../assets/base/`.
- No executable patch or proxy DLL is needed; original archives remain completely untouched.

## Visual & Live Inspection
- **Offline asset audit**: Inspected `artifacts\framed\vi\preview_sheet.png` and `artifacts\framed\vi\controls_preview.png` (`2880x1620`) using image viewer — verified clean `BeVietnamPro-Bold` Vietnamese diacritics, uniform cap heights, clean underline gaps (`CÀI ĐẶT`, `ĐIỀU KHIỂN`), centered `CHƠI / TẠM DỪNG`, and intact original logos & controller/keycap illustrations (`0` missing glyphs across 36 PNGs).
- **Live game UI screenshots (`1920x1080` via `glReadPixels`)**:
  - Collection Launcher (`BỘ SƯU TẬP FRAMED`, `CÀI ĐẶT`, `THOÁT`)
  - Settings screen (`CÀI ĐẶT`, `CỬA SỔ`, `ÂM THANH`, `ĐIỀU KHIỂN`, `ĐẶT LẠI TIẾN TRÌNH`, `QUAY LẠI`)
  - FRAMED 1 Chapter Select (`FRAMED`, `MENU CHÍNH`, unlocked pages)
  - Note: `controls_pc.png` (`2880x1620`) was verified on source composite (`controls_preview.png`) and deployed into `assets\mod\ui\controls_pc.png` alongside the other 35 uniformly loaded UI PNGs (`ĐIỀU KHIỂN` sub-screen button click stayed on Settings in automated click capture).
- **Coexistence**: Tested installed alongside `FramedCollection-Trainer-v1` across FRAMED 1 and FRAMED 2 gameplay with zero interference.
