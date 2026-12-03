# Rogue Legacy Trainer v1.0.0 — Verification Report

- **Target Binary**: `E:\EpicGames\RogueLegacy\RogueLegacy.exe` (v1.4.1e, `.NET Framework 4.0 x86 / FNA 22.3.0.0`)
- **Original Vanilla SHA-256 Hashes (Verified Unmodified)**:
  - `RogueLegacy.exe`: `FFB72F3AE0E7B6BDE5A7E67590D2AB32EBEBD26BA5982BFE1048B94652BE6103`
  - `DS2DEngine.dll`: `6876040B54C85526C0E8ACE781472334E17113EC2C845D018E2FB5584311F008`
  - `FNA.dll`: `143F5587EA1DFA7BA6EAF74275E5C374467714825AEE42998C0C84A26E73656F`

## 4-Gate Verification Results
- **Gate 1 (Static Contract & Arch)**: `RLModLoader.dll`, `RogueLegacyTrainer.dll`, `RogueLegacyVietnamese.dll` compiled `/platform:x86` (`I386 / Net_4_0`), all 13 target Harmony methods resolved.
- **Gate 2 (Automated Build)**: `roguelegacy-trainer\build.ps1` exited `0` with `0` warnings and `0` errors.
- **Gate 3 & 4 (Live Single-Process Coexistence Smoke + Closed-Loop Delta Run)**:
  - `RLModLoader`: Loaded `RogueLegacyTrainer.dll` and `RogueLegacyVietnamese.dll` before `FNA` game startup.
  - `RogueLegacyTrainer`: `13/13` Harmony hooks `OK`, `overall_status = "PASS_READY_FOR_HUMAN"`:
    - `SUBAGENT-COMBAT-01`: `PASS` (`max_hp: 100`)
    - `SUBAGENT-ECONOMY-02`: `PASS` (`before: 0, add10: 10, restored: 0, blocked: 999999, max_weight: 9999`)
    - `SUBAGENT-MOVEMENT-03`: `PASS` (`base_dj: 0, hook_dj: 99, hook_dash: 99, spd1x: 500.0, spd2x: 1000.0`)
    - `SUBAGENT-MAP-04`: `PASS`
  - Clean exit (`ExitCode = 0`), visual screenshot verified with `[ON]`/`[OFF]` pills, `UNLOCK` alignment, live HUD strip, and Vietnamese TitleScreen active concurrently.
