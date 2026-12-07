# Symphonia Vietnamese Localization Guide

## Glossary
- **Music Fragments**: Mảnh Nhạc
- **Settings**: Cài đặt
- **Controls**: Điều khiển
- **Credits**: Ghi công
- **Paused / Pause**: Tạm dừng
- **Resume**: Tiếp tục
- **Main Menu**: Menu chính
- **Play**: Chơi
- **Quit**: Thoát
- **Illuminated Orchestra**: Dàn Nhạc Ánh Sáng
- **Sleeping Hamlet**: Ngôi Làng Say Ngủ
- **Slumbering Palace**: Cung Điện Ngủ Yên
- **Heart of Symphonia**: Trái Tim Symphonia
- **The Edge of the Realm**: Rìa Cõi Vương Quốc

## Technical Notes
- **Slot Binding**: Uses `Localization.Languages.Spanish` (index `2`), which is blank in vanilla `LocalizationData`. `UIManager.WaitForLocalisationInit`, `UIManager.SetLanguage`, `HorizontalSelection`, `PlaceIndication`, `CollectibleCounterScreen`, and `ControllerScreen` are patched via Harmony to expose `"Tiếng Việt"` as option 3 in Settings -> Language.
- **Font**: Uses Windows OS dynamic font (`Palatino Linotype` primary serif matching Symphonia's classical aesthetic, falling back to `Times New Roman`, `Cambria`, `Segoe UI` — all verified 0 missing glyphs across all 134 Vietnamese diacritic characters).
- **Controls Art**: `UI_ControlsVI_XBox.png` (`1920x1080` RGBA) replaces the 7 localized callout labels on `UI_ControlsENG_XBox.png` using `Palatino Linotype` while keeping all controller artwork and leader lines intact.
- **Names**: Team member names (`Alexis Grand`, `Martin Leprêtre`, `ISART DIGITAL`, `Prisca STALMARSKI`, etc.) are kept in their original spelling.
