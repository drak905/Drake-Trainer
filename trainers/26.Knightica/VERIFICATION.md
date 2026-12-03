# Knightica In-Game Trainer & Vietnamese Language Pack — 4-Gate Verification Report

## Target Binary Profile
- **Game**: Knightica (Mad Mango Games, Epic Games)
- **Engine**: Unity `2022.3.62f2` Mono x64
- **Input System**: New Unity Input System (`activeInputHandler = 1`, `Unity.InputSystem.Keyboard.current`)
- **Vanilla `Knightica.exe` SHA256**: `4266A9BC20EA2A70E9C9F61AB9A4891AAAEBB9876BEF21773801195D77C3EC6D` (unchanged)
- **Vanilla `Assembly-CSharp.dll` SHA256**: `A8C1DDAE4AC210F68AEDADECFFF50AADF456B9BB7B92E0FF7BEFA755AA9B6483` (unchanged)

## Gate 1 — Static & Binary Contract Verification
- Verified all Harmony target classes and parameter lists via `ilspycmd` & `Mono.Cecil`:
  - `PlayerCommanderHolder.ChangeHP(int, bool, bool)` & `Init`
  - `Health.TakeAttack(IAttackInfos)`, `Health.TakeLethalAttack(IAttackInfos)`, `Health.ChangeHealth(double, bool)`
  - `Currency.Add(int)`, `Currency.CanBuy(int)`, `HealthCurrency.Add(int)`, `HealthCurrency.CanBuy(int)`
  - `ShopData.CanBuy(int)`, `ShopData.CanRoll()`, `ShopData.Roll(bool, bool, bool, bool, bool, Action)`
  - `WorldStepRollButton.CanBuy()`, `ItemData.CheckUsedUp()`, `ItemData.set_IsUsedUp(bool)`
  - `UnlockableGridController.CanUnlockTiles()`, `BoardData.CurrentMaxUnitCount`, `BoardData.CurrentMaxUnitCountCharac`
  - `FormationData.SpeedMultiplier`, `TimeManager.INTERNALSetTimeScale(float, bool)`
- Confirmed zero references to `UnityEngine.InputLegacyModule` in either compiled plugin (`hasLegacyInput = False`).
- Verified Vietnamese translation coverage (`verify_vi.py`): **1,816/1,816** entries across 6 tables (`UI`: 362, `Commanders`: 121, `Worlds`: 36, `Troops`: 346, `Codex`: 263, `Items`: 688), **0 missing**, **0 tag mismatches**, **0 placeholder mismatches**.

## Gate 2 — Automated Build & ABI Verification
- Compiled `KnighticaTrainer.cs` with `csc.exe /langversion:5 /noconfig /nostdlib+` → `0` errors, `0` warnings.
- Compiled `KnighticaVietnamese.cs` (with embedded `vi.tsv`) with `csc.exe /langversion:5 /noconfig /nostdlib+` → `0` errors, `0` warnings.

## Gate 3 & Gate 4 — Single-Process Live Coexistence Verification (`TRAINER_SELFTEST=1`, `VI_SELFTEST=1`)
- All **21/21 Trainer hooks** and **8/8 Vietnamese hooks** patched `=> ok` in `BepInEx\LogOutput.log`.
- `trainer_selftest_report.json`: **`PASS_READY_FOR_HUMAN`**
  - `SUBAGENT-COMBAT-01`: `PASS` (`commander_found = true`)
  - `SUBAGENT-ECONOMY-02`: `PASS` (`id=Gold,before=0,add10=10,restore=0,blocked=0,canBuy=True`)
  - `SUBAGENT-BOARD-03`: `PASS` (`shop_found = true`, `board_found = true`)
  - `SUBAGENT-SPEED-04`: `PASS` (`ts2x = 2`, `ts1x = 1`)
  - `SUBAGENT-MAP-05`: `PASS` (`unlockables_count = 108`)
- `vi_selftest_report.json`: **`PASS`**
  - `locale_registered = true`, `dropdown_has_tieng_viet = true`, `tables_loaded = 6/6`, `fonts_ok = true`, `missing_glyph_count = 0` (`KnVi_{Regular,Bold,SemiBold,BoldItalic}` 134/134 glyphs), `sample_ui = "Chơi"`, `sample_item = "Nhân Bản"`.
- Visual inspection of live in-game screenshots (`trainer_selftest_screenshot.png` and `vi_main_menu.png`) confirmed crisp Noto Sans Vietnamese diacritics (no `□` boxes) and clean OnGUI Trainer overlay rendering simultaneously.
