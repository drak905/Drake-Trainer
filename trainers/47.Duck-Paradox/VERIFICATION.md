# Verification Report - DuckParadox-Trainer-v1

- **Target build verified**: Duck Paradox (GOG `1.0.0.2`, `gameId=1816031813`, `buildId=57983711867172359`, Unity `2021.1.12f1` Mono x64)
- **Vanilla hashes preserved (`0` modified binaries or assets)**:
  - `Duck Paradox.exe`: `6521B27D46583A9BADF3CA9E1B0EB551CFE066E0ABDE08CAD8F5DD3FDC006E71`
  - `UnityPlayer.dll`: `6B84CB2B34E1148A683F39C544B71B7F6FE740BE8BB28770BAEFFD6DCE2D28A2`
  - `Duck Paradox_Data\Managed\Assembly-CSharp.dll`: `4364441179337B26AC99CC9E2B770C5EF7882361976C2FCD66F5C024A0274CC7`

## 1. BepInEx 5 & HarmonyX Initialization
- `BepInEx 5.4.23.3` loaded via `winhttp.dll` under `Duck Paradox.exe -screen-fullscreen 0 -screen-width 1280 -screen-height 720`.
- Built cleanly via VS 2022 Build Tools Roslyn `csc.exe` against the game's Mono BCL (`/nostdlib+`, `0` compiler errors/warnings).

## 2. Live Runtime Feature Verification
Because the automated verification host runs on a locked Windows desktop where hardware `SendInput` events cannot be routed into the foreground window, `Unity.InputSystem` and `UnityEngine.Input` F-key listeners were paired with an opt-in instrumentation trigger (`DP_SELFTEST_CMD` / `DP_SELFTEST_LOG`, dormant when unset) across live scenes alongside `DuckParadoxVietnamese.dll`:

- **F1 God Mode (No Damage)**:
  - In `Level_world1_phase1_1`: calling `Player.TakeDamage(1)` with `F1` ON blocked damage cleanly (`lives 3->3`, `godBlocked 0->1`).
  - In `Level_X Survival Mode`: continuous hazard protection (`godModeShield` active, `blocked=287->288`).
- **F2 Add +10k Pts / +5 Lives / Fuel & TM Charge**:
  - In `Level_world1_phase1_1`: `lives 3->8`.
  - In `Level_X Survival Mode`: `pts=(99999->109999)` rendered live on top-right Survival score HUD (`"ĐIỂM 109999"`).
- **F3 Unlimited Fuel, Lives & Pts**:
  - Blocked `Player.ConsumeFuel(50)` (`fuel 100->100`), kept fuel full (`100/100`), maintains Survival score floor `>= 99,999`, Lives `>= 9`, shield, special laser/explosive charges `>= 9`, zero Pocket Duckinator cooldown.
- **F4 Unlimited Jump & Air Dash**:
  - `extraJumps=99`, blocked mid-air depletion during `ExecuteInputJump` (`jumpResets 0->2`), maintains dash charges and `RiftSlash.groundCharge` without writing permanent save upgrades.
- **F5 Move Speed Multiplier**:
  - Cycled live cleanly from `baseMove=330.0` -> `2.0x (660.0)` -> `3.0x (990.0)` -> `1.5x (495.0)` -> `OFF (330.0)` across `PlayerModeDefault` and `PlayerModeDuck`.
- **F6 Show Items & Secrets ESP**:
  - Projected live markers (`esp=8` in `phase1_1`, `esp=6` in `phase2_1`) for `Duck`, `Duckling`, `TimeMachine`, `LevelPortal`, `Shield`, pickups, `KronoBit`, and `SecretPathBlock`, and faded `HideTilemap` secret walls (`alpha=0.22f`).
- **F7 One-Hit Kill (Boss Verified Live)**:
  - In `Level_world2_BOSS` (`EL REY PATOTECA`): `BossHealth.ApplyDamage` reduced boss HP immediately (`COMBAT_RESULT enemies=0 eOhk=False bosses=1 bOhk=True f10=0 ohkCount=1`).
- **F8 Full Heal, Shield & Fuel**:
  - Tested restoring a forcibly broken shield (`True -> False -> True`) alongside full fuel & lives restore.
- **F9 Charge Time Machine Instantly**:
  - Triggered `TimeMachine.ChargeTimeMachine()` (`tmCharged=True`), updating indicator text (`"Sẵn sàng!"` in Vietnamese pack).
- **F11 / F12 Menu & Layout Coexistence**:
  - Default panel positioned at top-right `y=200` (cleanly clearing top-right `VÒNG LẶP / MÀN / ĐIỂM` HUD counters), draggable, clickable, collapsible (`F11` / `Insert`), and switchable `EN <-> VI` (`F12`). Visually inspected in `clean_menu_thumb.png`, `vi_menu.png`, `vi_menu_trainer_vi.png`, `live_hub_coexist.png`, `live_world1_coexist.png`, `live_combat_coexist.png`, `live_survival_coexist.png`, and `live_boss_coexist.png`.

## 3. Honest Limitations / Untested Paths
- Regular non-boss `Enemy` wave instances were `0` at the tested scene spawn timings (`enemies=0`), so **F7** and **F10** against live regular `Enemy` objects rely on hook/method-level verification (`Enemy.TakeDamage(int, Vector3?)`), whereas **F7** was verified live on `BossHealth`.
- Live hotkeys during test automation used `DP_SELFTEST_CMD` because hardware `SendInput` is blocked on locked Windows desktop sessions; `Unity.InputSystem` and `UnityEngine.Input` F-key paths are standard polling in `Update()`.
- Steam/Epic builds with differing `Duck Paradox.exe` / `Assembly-CSharp.dll` SHA-256 hashes are intentionally refused.

## 4. Coexistence & Packaging Checks
- Verified running side-by-side with `DuckParadox-Vietnamese-v1` and verified in an automated sandbox two-order install/uninstall matrix (`Trainer -> VI -> -Trainer -> -VI` and `VI -> Trainer -> -VI -> -Trainer`: `0` leftover files, vanilla SHA-256 hashes intact).
