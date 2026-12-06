# Verification Report - DuckParadox-Vietnamese-v1

- **Target build verified**: Duck Paradox (GOG `1.0.0.2`, `gameId=1816031813`, `buildId=57983711867172359`, Unity `2021.1.12f1` Mono x64)
- **Translation payload**: `BepInEx\plugins\DuckParadoxVietnamese.dll` + `BepInEx\plugins\DuckParadoxVI\{vi.tsv, BeVietnamPro-Bold.ttf}` (`315 / 315` keys extracted from `sharedassets0.assets` `LanguageDictionary`, `0` original game files altered).

## 1. Automated Text & Font Checks
- `check_vi.py` validated all `315 / 315` translated keys across `STG_`, `GUI_`, `GMP_`, `HUB_`, `STS_`, `CTR_`, `SLD_`, `UPG_`, `QUO_`, `CDT_`, and `globalChars`: `0` missing placeholders, tag mismatches, or control-char errors -> `vi.tsv` (`18,183` bytes).
- Runtime TMP SDF font (`BeVietnamPro-Bold.ttf`, SIL OFL 1.1) compiled via `TMP_FontAsset.CreateFontAsset(..., 64, 6, GlyphRenderMode.SDFAA, 1024, 1024)` with `HideFlags.HideAndDontSave`: `527` glyphs pre-populated, `0` missing characters across all ASCII and Vietnamese precomposed characters.
- Hooked `LocalizationService.Awake` (injects 11th slot index `10`, persists `PlayerPrefs` `Lang >= 10` & auto-selects Vietnamese on first launch via config toggle), `LocalizationFontCollection.GetFontAsset` (`_lang == 10`), `SettingsController.PrevLanguage` / `NextLanguage` (`0..10`), and `TimeMachine.ChargeTimeMachine` (`"Sẵn sàng!"`).

## 2. Live Runtime Coexistence Screenshots (`PrintWindow`)
Verified running inside `E:\GOGGalaxy\Duck Paradox` alongside `DuckParadoxTrainer.dll`:
- `vi_menu.png` & `vi_menu_trainer_vi.png`: Main Menu (`CHƠI`, `TÙY CHỌN`, `THOÁT`, `GÓP Ý TƯỞNG`) and F12 Vietnamese trainer menu showing crisp diacritics and zero layout clipping.
- `vi_options.png`: Options screen (`TÙY CHỌN`, `ÂM THANH`, `Nhạc Nền`, `Âm Thanh FX`, `ĐỒ HỌA`, `Toàn Màn Hình: TẮT`, `NGÔN NGỮ`, `Đang Chọn: TIẾNG VIỆT`, `XÓA DỮ LIỆU NGƯỜI CHƠI`, `ĐỘI NGŨ THỰC HIỆN`, `QUAY LẠI`) — zero overlap after shortening `STG_SFX` to `"Âm Thanh FX"`.
- `live_hub_coexist.png`: Hub (`NĂNG LƯỢNG 100`).
- `live_world1_coexist.png` & `live_combat_coexist.png`: Stage (`VÒNG LẶP 0 / MÀN / 00:03`, `HOÀN THÀNH`) and upgrade picker (`VỊT KHỔNG LỒ: Đạn to hơn`, `QUẠC CÔNG KÍCH: Bắn nhanh hơn`).
- `live_survival_coexist.png`: Survival mode (`ĐIỂM 109999`).
- `live_boss_coexist.png`: Boss arena (`EL REY PATOTECA`, `"ĐƯA QUARK TRỞ VỀ!"`).
- **Unlocalized items seen**: Game title logo graphic (`DUCK PARADOX`), numeric version strings, and proper nouns intentionally kept (`Quark`, `Kronit`, boss titles, item puns such as `PATO GONZALEZ`) stay original; full late-world cutscenes and credits roll were not stepped through end-to-end.

## 3. Portable Installer & Sandbox Matrix
Verified in automated sandbox coexistence tests across both install orders (`Trainer -> VI -> -Trainer -> -VI` and `VI -> Trainer -> -VI -> -Trainer`: `0` leftover files, vanilla SHA-256 hashes unchanged).
