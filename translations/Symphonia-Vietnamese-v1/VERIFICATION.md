# Verification Report - Symphonia-Vietnamese-v1

- **Target build verified**: Symphonia (GOG `V1.0`, `gameId=2069516170`, `buildId=54533854502806685`, Unity `2019.1.8` Mono x64)
- **Translation payload**: `BepInEx\plugins\SymphoniaVietnamese.dll` + `BepInEx\plugins\SymphoniaVI\{vi.tsv, UI_ControlsVI_XBox.png}` (`52 / 52` keys from `LocalizationData` + `5` `PlaceIndicationData` zones + `5` noble rank tiers + `UI_ControlsVI_XBox.png`, `0` original game files altered).

## 1. Automated Text & Font Checks
- `check_vi.py` validated all `52 / 52` translated entries from `LocalizationData`: `0` missing keys, blank entries, unescaped control chars, or glossary mismatches -> `vi.tsv`.
- Runtime dynamic font `Font.CreateDynamicFontFromOSFont(["Palatino Linotype", "Times New Roman", "Cambria", "Segoe UI", "Arial"], 40)` verified with `fontTools` (`Palatino Linotype`, `Times New Roman`, `Cambria`, `Segoe UI` all `0` missing glyphs across 134 Vietnamese diacritics).
- `UIManager.WaitForLocalisationInit`, `UIManager.SetLanguage`, `Localization_EventManager.ChangeLanguage`, `HorizontalSelection`, `PlaceIndication.UpdateText`, `CollectibleCounterScreen.OnEnable`, and `ControllerScreen.OnEnable` patched cleanly without `ArgumentOutOfRangeException`.

## 2. Live Runtime Coexistence Screenshots (`verify_live.py`)
Verified running inside `E:\GOGGalaxy\Symphonia` alongside `SymphoniaTrainer.dll`:
- `clean_menu_thumb.png` & `vi_mainmenu.png`: Main Menu (`Chơi`, `Cài đặt`, `Ghi công`, `Thoát`), crisp typography, zero clipping.
- `vi_settings_clean.png` & `vi_settings.png`: Settings (`Cài đặt`, `Ngôn ngữ: Tiếng Việt`, `Âm nhạc`, `Hiệu ứng âm thanh`, `Rung màn hình: Bật`, `Rung tay cầm: Bật`), highlight dots widen cleanly around Vietnamese strings.
- `vi_controls_clean.png` & `vi_controls.png`: Controls diagram (`Điều khiển`, `Đâm vĩ`, `Di chuyển`, `Tạm dừng`, `Chơi vĩ cầm`, `Nhảy`) rendered from `UI_ControlsVI_XBox.png` (`1920x1080` RGBA).
- `vi_credits.png`: Credits (`Ghi công`) scaled cleanly inside the lyre banner.
- `vi_pause.png`: Pause screen (`Tạm dừng`, `Tiếp tục`, `Cài đặt`, `Điều khiển`, `Chọn màn`, `Menu chính`).
- `vi_reward.png`: Collectible screen (`Mảnh Nhạc đã thu thập`, `153 / 200`), ESP cleanly hidden behind menus.
- Dynamic language cycling `SET_LANG 1 -> 0 -> 2` verified without crash (`origLang=2` locked against `WaitForLocalisationInit`).
- **Unlocalized items / Limits**: Title logo graphic (`Symphonia`), scrolling `UI_CreditNames` score graphic, and team member personal names stay as original; translation is machine-assisted; `PlaceIndication` zone banners and late-game credits roll were not triggered manually in separate screenshots (hooked via `PlaceIndication.UpdateText` & `Localization_TextComponent`).

## 3. Portable Installer & Sandbox Matrix
Verified in automated sandbox coexistence tests across both install orders (`Trainer -> VI -> -Trainer -> -VI` and `VI -> Trainer -> -VI -> -Trainer`), extracted `SHA256SUMS.txt` verification, wrong-build rejection (`exit 1`), standalone `source\build.ps1` rebuild, and auto-detect install into `E:\GOGGalaxy\Symphonia`.
