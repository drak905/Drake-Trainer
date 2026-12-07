# Verification Report - Symphonia-Trainer-v1

- **Target build verified**: Symphonia (GOG `V1.0`, `gameId=2069516170`, `buildId=54533854502806685`, Unity `2019.1.8` Mono x64)
- **Vanilla hashes preserved (`0` modified binaries or assets)**:
  - `Symphonia.exe`: `2DEC7E7C07AA345776A7A3DDF0DBC5776B191045578F0A00D3928677EC546DD5`
  - `UnityPlayer.dll`: `75BDAB7CCEB92CEE0B4624F0614B1A65B0337DC19F2DF8DC8BD284F288F3A603`
  - `Symphonia_Data\Managed\Assembly-CSharp.dll`: `ED4289742ED887E3436FC46003FEDBF0E8408BF6F42017198383803716CC21ED`

## 1. BepInEx 5 & HarmonyX Initialization
- `BepInEx 5.4.23.3` loaded via `winhttp.dll` under `Symphonia.exe -screen-fullscreen 0 -screen-width 1280 -screen-height 720`.
- Built cleanly via VS 2022 Build Tools Roslyn `csc.exe` against the game's Mono BCL (`/nostdlib+`, `0` compiler errors/warnings).
- Quiet non-selftest launch (no `SYMPHONIA_SELFTEST_*` env vars) created `0` stray selftest files and logged clean startup in `BepInEx\LogOutput.log`.

## 2. Live Runtime Feature Verification (`verify_live.py`)
Because the automated test host runs on a locked Windows desktop where hardware `SendInput` cannot route to the foreground window, `UnityEngine.Input` F-key listeners were paired with an opt-in instrumentation bridge (`SYMPHONIA_SELFTEST_CMD` / `SYMPHONIA_SELFTEST_LOG`, dormant when unset) across live scenes alongside `SymphoniaVietnamese.dll`:

- **F1 God Mode / Anti-Hazard (A/B Verified)**:
  - With `F1` ON: invoking `PlayerCharacter.Dead()` blocked death cleanly (`dead=(False->False)`, `blocked=(0->1)`).
  - With `F1` OFF: invoking `PlayerCharacter.Dead()` executed vanilla death (`dead=(False->True)`, `blocked=(1->1)`).
- **F2 Add +25 Music Fragments**:
  - Verified live delta in `Room 1-1`: `frags` incremented `0 -> 25`.
- **F3 Unlimited Fragments & Combo Lock**:
  - Verified `frags=200` (`unlim=True`) floor enforced and combo timer locked.
- **F4 Unlimited Jump & Air Dash**:
  - Verified mid-air in `Room 1-1` (`grounded=False`) via `FixedUpdate` postfix + `JumpDownButton`: cleared `m_HasDashed` (`dashed=False`), triggered mid-air jump (`jr=0->1`, `vy=7.00`).
- **F5 Move Speed Multiplier**:
  - Cycled live across `1.0x (5.0)` -> `2.0x (10.0)` -> `3.0x (15.0)` -> `1.5x (7.5)` -> `OFF (5.0)` -> `2.0x (10.0)`.
- **F6 Items & Secrets ESP**:
  - Verified world-to-screen markers (`esp=15` in `Room 1-1`, `esp=43` in `Room 2-7`, fading `FakeBloc` walls to `alpha=0.25`) + bottom-left status pill (`Room 1-1 | Fragments: 200/200 | Room Left: 6`), automatically suppressed over full-screen menus (`vi_reward.png`).
- **F7 Collect Room Fragments**:
  - Collected `6` active `Collectible` orbs in `Room 1-1` (`F7_COLLECTED=6`, `frags 200 -> 206`).
- **F8 Free Fly / No-Clip Mode**:
  - Verified `FreeFly` enabled (`fly=True`) and `CharacterController2D.Teleport` moved player cleanly (`pos (-232.5, 0.6) -> (-229.5, 2.6)`).
- **F9 Warp to Next Zone**:
  - Initialized inactive `TeleporterSettings.m_fadeEffect` safely and warped from `Room 1-1` into `Room 2-7` (`F9_WARP=True`, `pos=(418.0, 116.6)`).
- **F10 Slow-Motion**:
  - Verified `Time.timeScale` toggled `1.00 -> 0.50 -> 1.00`.
- **F11 / F12 Menu & Language Toggle**:
  - Verified clean menu collapse (`showMenu=False` / `HIDE_ALL`) and live `EN <-> VI` trainer toggle (`menuVi=False -> True`), visually verified in `live_gameplay_esp.png` and `live_trainer_vi.png`.

## 3. Honest Limitations / Untested Paths
- `F1` hazard bounce was verified via `PlayerCharacter.Dead()` A/B hook execution and `Killzone.DeathPlayer()` inspection; touching every specific `Killzone` collider across later rooms was not stepped through manually.
- Live hotkeys during test automation used `SYMPHONIA_SELFTEST_CMD` because hardware `SendInput` is blocked on locked Windows desktop sessions; `UnityEngine.Input.GetKeyDown` polling runs normally in `Update()`.
- `FreeFly` (`F8`) movement direction keys (`WASD`/Arrows/stick) were verified via `CharacterController2D.Teleport` and `PrefixPlayerFixedUpdate` code inspection rather than physical keyboard holds on the locked desktop.
- Steam/other builds with differing `Symphonia.exe` / `Assembly-CSharp.dll` SHA-256 hashes are intentionally refused.

## 4. Coexistence & Packaging Checks
- Verified side-by-side with `Symphonia-Vietnamese-v1` across two-order sandbox coexistence round-trips (`Trainer -> VI -> -Trainer -> -VI` and `VI -> Trainer -> -VI -> -Trainer`), extracted `SHA256SUMS.txt` verification, wrong-build rejection (`exit 1`), standalone `source\build.ps1` rebuild, and auto-detect install into `E:\GOGGalaxy\Symphonia`.
