# Verification Report — Dungeon Clawler Trainer v1.0.0 & Vietnamese Pack v1.0.0

Date: 2026-12-23
Target build: **Dungeon Clawler** (Epic Games Store, `Stray Fawn Studio`, Unity `6000.0.58f2` Mono x64)
- `Dungeon Clawler.exe` SHA-256: `DE4791C7768342425FE292AC53E7FB05D18877C628FE884D79D6B7310EF91C1B`
- `DungeonClawler.dll` SHA-256: `1C85302725C55C26C93006EA9BE6490C25E8C594434D9B5E5103BD5FF739816A`
- `L2Localization.dll` SHA-256: `7B700DAE76947A2629C01B66D12DBD6F37B82455058E13B5024B8D6A7EF7BDFF`
- Original file integrity after install & live tests: **100% UNCHANGED** (`EXE match: True`, `DLL match: True`).

## Gate 1 — Static & Binary Contract Verification
- Engine triage confirmed Unity `6000.0.58f2` Mono x64 (`DungeonClawler.dll` + `L2Localization.dll` I2 Localization + `Unity.TextMeshPro.dll`).
- Inspected IL of all target hooks with `Mono.Cecil.dll`:
  - `Gameplay.Combatants.Combatant::GetAttacked`
  - `Gameplay.Fighters.Fighter::Die` (returns `IEnumerator` -> Prefix returns non-null empty coroutine when God Mode active)
  - `Gameplay.ClawMachine::IncreaseRoundCount`, `_roundCounter`, `_remainingClawTime`, `AddRandomItems`, `CancelTurn`
  - `Gameplay.Game::HasCurrency`, `RemoveCurrency`, `AddCurrency`, `CalculateGameSpeed`
  - `Gameplay.Claws.Claw::MoveRight`, `MoveLeft`
  - `Gameplay.Items.PickupItem::Data`
  - `Gameplay.Rooms.Map::_nodes`, `MapNode::Data`
  - `Platforms.Settings.PlatformSettings::ApplySettings`
  - `UI.OptionsMenu+LanguageSetting::ToString`
- Verified `vi_strings.tsv`: **1,437 / 1,437** terms translated, `0` missing keys, `0` `{[...]}`/`<...>` placeholder/tag mismatches, `0` newline mismatches.

## Gate 2 — Automated Build Verification
- `DungeonClawlerTrainer.dll` compiled cleanly via `source\build.ps1` (`csc.exe` x64, 0 warnings/errors).
- `DungeonClawlerVietnamese.dll` compiled cleanly via `source\build.ps1` (`csc.exe` x64, 0 warnings/errors).

## Gate 3 — Combined Runtime Smoke & Reflection Invariant Probe
Executed `Dungeon Clawler.exe` with `TRAINER_SELFTEST=1` and both plugins loaded under BepInEx `5.4.23.3` + Doorstop `4.4.0`:
- `overall_status`: **`PASS_READY_FOR_HUMAN`**
- `unity_version`: `6000.0.58f2`
- `screen`: `1920x1080`
- Reflection checks:
  - `ClawMachine._roundCounter`: `true`
  - `ClawMachine._remainingClawTime`: `true`
  - `PickupItem.Data`: `true`
  - `Map._nodes`: `true`
- BepInEx log confirmed:
  - `Dungeon Clawler Trainer v1.0.0 loaded & Harmony patches applied.`
  - `Loaded 1437 Vietnamese translation entries.`
  - `Injected Vietnamese ('vi') into I2 Localization (1437 translated terms).`
  - `Switched active game language to Vietnamese (vi).`
  - Zero Harmony/plugin exceptions.

## Honest Limitation
- Launching `Dungeon Clawler.exe` directly from CLI without an active Epic Games Launcher session causes the Epic sign-in dialog to appear over the main menu after the intro video (~14s). Launch through **Epic Games Launcher** for normal gameplay and live interactive testing of in-run combat/claw-machine features.
