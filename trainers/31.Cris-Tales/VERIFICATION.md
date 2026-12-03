# Cris Tales In-Game Trainer & Vietnamese Language Pack — 4-Gate Verification Report

## Target Binary Profile
- **Game**: Cris Tales (`Cristales.exe`, Dreams Uncorporated / SYCK / Modus Games, Epic Games)
- **Engine**: Unity `2019.4.9.5308042` (`2019.4.9f1`) Mono x64
- **Input Backend**: `UnityEngine.InputLegacyModule` + Rewired (`UnityEngine.Input.GetKeyDown` active)
- **Vanilla `Cristales.exe` SHA-256**: `648680A4BE8B1C81CC1C0E1BA64756ABE715E8980EC073AF70F2858D9EDEF6D9` (unchanged)
- **Vanilla `UnityPlayer.dll` SHA-256**: `0D1C5B318C1E77CBB845B77B65E7BCD5BD86248467267E1F02EA5D0E1D10DE2F` (unchanged)
- **Vanilla `Cristales_Data\Managed\Assembly-CSharp.dll` SHA-256**: `DC7B6B220F486ACA03EE5BE35A80F2FD70FC38DAF58FF0C9A56C8EDBDF7C0DEE` (unchanged)

## Gate 1 — Static & Binary Contract Verification
- Decompiled and verified all Harmony target classes, field names, and exact parameter signatures via `ilspycmd`:
  - **Combat**: `RPGUnit.CalculateNetDamageToPlayer`, `RPGUnit.CalculateNetDamageToNPC`, `RPGUnit.Kill`, `RPGUnit.ChangeHPFromAdventureMode`, `StatsManager.ChangeHP` / `ChangeMP`, `SyncroValueManager.SpendSyncroPoints`, `VictoryCheat` (`MoreMountains.Tools.MMEventManager`).
  - **RTE / Encounters**: `RTEManager.NotifyExcellentTimeWindowStarted(int)`, `RTEStandard.IRTEJudge.Judge()`, `BattleTrigger.Step()`, `EndBattleStatsScreen.ShowEndBattleStats`, `RPGUnit.RegisterExpGained`.
  - **Economy & Inventory**: `InventoryManager.ModifyCurrency(int)`, `GetBuyPrice(string, int)`, `BuyWeaponLevelUp(string)`, `SellItem(string, int)`, `DiscardItem(string)`, `RemoveItemFromArticyInventory(string, int)`, `Item.Spend()`.
  - **Movement & World ESP**: `PlayerUnitMovement.SetInputDisplacementDestination`, `MatiasMovement.SetInputDisplacementDestination`, `DragonController.MovementActivated`, `InteractibleChest`, `InteractibleObject`, `ExplorationSceneChanger`.
  - Confirmed 2.5D NavMesh architecture has **no jump mechanic** (`PlayerPhysics` is unused prototype code).
- Verified Vietnamese localization tables (`verify_vi.py`): **13,000** Articy keys (**9,951** unique English strings) + **5** SRT subtitles (`13,005` TSV rows), **0 missing**, **0 tag mismatches**, **0 placeholder mismatches**, **0 bracket mismatches**, **0 key contamination**.

## Gate 2 — Clean Build Verification
- `CrisTalesTrainer.cs` compiled with `csc.exe /langversion:5 /noconfig /nostdlib+ /warn:4` -> `0` errors, `0` warnings (`CrisTalesTrainer.dll`, 36,864 B).
- `CrisTalesVietnamese.cs` (with embedded `vi.tsv`) compiled with `csc.exe /langversion:5 /noconfig /nostdlib+ /warn:4` -> `0` errors, `0` warnings (`CrisTalesVietnamese.dll`, 1,460,736 B).

## Gate 3 & Gate 4 — Live Coexistence Verification (`trainer_selftest.flag` + `vi_selftest.flag`)
- Verified in a single live run of `E:\EpicGames\CrisTales\Cristales.exe` (`BepInEx\LogOutput.log`):
  - **Trainer**: `22/22` Harmony hooks `=> ok`; `Trainer Update() active.`; `trainer_selftest_report.json` = **`PASS_READY_FOR_HUMAN`** (`legacy_input_ok: true`, `SUBAGENT-COMBAT-01: PASS`, `SUBAGENT-ECONOMY-02: PASS` with `live_delta:before=0,add10=10,restore=0,blocked=0`, `SUBAGENT-MOVEMENT-03: PASS`, `SUBAGENT-MAP-04: PASS`).
  - **Vietnamese Pack**: `8/8` Harmony hooks `=> ok`; `4/4` dynamic Noto Sans TMP SDF fonts built cleanly (`CtVi_Regular`, `CtVi_Bold`, `CtVi_SemiBold`, `CtVi_BoldItalic` — `glyphs=229`, `missing_glyph_count = 0`); `Applied Vietnamese overlay to Articy mLocalizedStrings (13000 entries)`; `vi_selftest_report.json` = **`PASS`** (`keys_loaded: 13000`, `subtitles_loaded: 5`, `database_available: true`, `fonts_ok: true`, `patches_ok: true`, `sample_ui: "Có"`).
  - **Visual Screenshot (`trainer_selftest_screenshot.png`)**: Inspected live `ScreenCapture` PNG confirming the `CRIS TALES TRAINER v1.0.0` `OnGUI` overlay renders legibly with buttons, party status strip, and feature toggles cleanly inside `Cristales.exe`.

## Transparent Verification Scope & Remaining Human Checks
- **EOS / Epic Launcher Scope**: Direct CLI launch of `Cristales.exe` stops at `PreloadScene` waiting for Epic Online Services `-AUTH_PASSWORD` authentication from Epic Games Launcher (`Player.log`), and automated URI deep-links from this non-interactive shell did not spawn the game. Per policy, EOS auth is **never bypassed or faked**.
- **Tested Live**: BepInEx preload/chainloader, Trainer (`22/22` hooks) + VI (`8/8` hooks) simultaneous coexistence, `OnGUI` Trainer menu rendering, Legacy Input API compatibility, runtime `InventoryManager` delta & block test, dynamic 4-style Noto Sans SDF generation (`0` missing glyphs), and live `ArticyDatabase.Localization` + `L10nDictionary` Vietnamese overlay (`13,000` strings + `5` SRTs).
- **Requires Launching via Epic Games Launcher for Human Verification**: Main Menu Vietnamese rendering, town/world exploration speed (`F5`) & chest ESP (`F6`) overlay alignment, live combat God Mode (`F1`) / One-Hit Kill (`F7`) / Auto-Perfect RTE (`F8`) / No Encounters (`F9`), shop pricing (`F3`), and `F10` live language toggle in gameplay scenes.
