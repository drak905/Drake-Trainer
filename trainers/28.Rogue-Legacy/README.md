# Rogue Legacy In-Game Trainer (v1.0.0)

A portable, non-destructive **.NET 4.0 `AppDomainManager` + HarmonyX** in-game trainer and chest/item ESP overlay for **Rogue Legacy** (FNA / XNA 4.0 `.NET 4.0 x86` — Epic Games `v1.4.1e`, Steam, GOG).

Original game binaries (`RogueLegacy.exe`, `DS2DEngine.dll`, `FNA.dll`, assets) remain **100% unmodified on disk**. All hooks execute cleanly in memory via `RLModLoader` (`RogueLegacy.exe.config`) and coexist seamlessly with the **Rogue Legacy Vietnamese Language Pack**.

---

## Features & In-Game Hotkeys

| Hotkey | Feature | Behavior |
| :-: | :--- | :--- |
| **`Insert`** / **`Home`** | **Toggle In-Game Menu** | Opens/closes the draggable mouse-operable overlay with live HP, MP, Gold, Area, Speed readout, clickable toggles, and quick action buttons. |
| **`F1`** | **God Mode (Toggle)** | Intercepts `PlayerObj.HitPlayer` to block enemy/hazard/projectile damage & knockback cleanly (without triggering one-hit kill) and maintains `CurrentHealth = MaxHealth`. |
| **`F2`** | **Add +50,000 Gold** | Adds `+50,000` Gold to `Game.PlayerStats.Gold` (capped at `999,999,999`) and refreshes active HUD/shop displays (`PlayerHUDObj`, `BlacksmithScreen`, `EnchantressScreen`, `SkillScreen`). |
| **`F3`** | **Unlimited Money, Mana & Carry Weight (Toggle)** | Blocks all gold spend deductions in `PlayerStats.set_Gold` (floor `999,999`), refills `CurrentMana = MaxMana` every frame, and sets `PlayerObj.MaxWeight = 9999` so any equipment loadout fits. |
| **`F4`** | **Unlimited Jump & Air Dash (Toggle)** | Grants `99` Double Jumps & Air Dashes (`TotalDoubleJumps`, `TotalAirDashes`) and resets `m_doubleJumpCount` & `m_airDashCount` continuously. |
| **`F5`** | **Character Move Speed (`1x` → `2x` → `3x`)** | Scales `PlayerObj.TotalMovementSpeed` cleanly without distorting physics delta-time. |
| **`F6`** | **Show All Map Items & World ESP (Toggle)** | Reveals all rooms, unopened chests, fairy chests, bonus icons, and live enemies across both minimap & fullscreen `MapScreen`, plus draws world-space bounding boxes/labels around chests & active drops (`[GOLD]`, `[HP]`, `[MP]`, `[STAT]`). |
| **`F7`** | **One-Hit Kill (Toggle)** | Forces `damage = 9999999` inside `EnemyObj.HitEnemy` for player-sourced attacks. |
| **`F8`** | **Unlock All Blueprints & Runes** | Marks all Blueprints (`5x15`) and Runes (`5x11`) as purchased in `PlayerStats`. |
| **`F9`** | **Unlock All Rune Abilities (Toggle)** | Toggles `LevelEV.UNLOCK_ALL_ABILITIES` (`5` stacks of every rune ability). |
| **Menu Buttons** | **Quick Actions** | **`Full Heal`**, **`Max Manor`** (levels all Manor Castle Skills via `SkillSystem.LevelUpTrait`), **`Kill Room`** (clears current room enemies), and **`Force Save`**. |

---

## Quick Installation (Any Windows PC)

1. Extract `RogueLegacy-Trainer-v1` anywhere on your PC.
2. Make sure **Rogue Legacy** is closed.
3. Double-click **`Install.bat`** (or **`Install-Trainer.bat`**).
   - Auto-detects Rogue Legacy across **Epic Games Launcher manifests**, **Steam**, **GOG**, and drives `C:\`–`Z:\`.
   - For a custom install path, run:
     ```powershell
     .\install.ps1 -GamePath "D:\Games\RogueLegacy"
     ```
4. Launch **Rogue Legacy** normally.
5. Press **`Insert`** / **`Home`** to toggle the menu, and **`F1`–`F9`** to toggle cheats.

> **Coexistence with Vietnamese Pack:** Both `RogueLegacy-Trainer-v1` and `RogueLegacy-Vietnamese-v1` share `RLModLoader` (`Mods\Core\0Harmony.dll`). Installing or uninstalling either pack automatically preserves the other.

---

## Uninstallation

Double-click **`Uninstall.bat`** (or run `.\uninstall.ps1`).
- Removes `Mods\RogueLegacyTrainer.dll` and its asset folder cleanly.
- Keeps `RLModLoader.dll`, `RogueLegacy.exe.config`, and `Mods\Core\` if another mod (such as `RogueLegacyVietnamese.dll`) is still installed; otherwise removes everything and restores any prior files from `_TrainerBackup_*`.

---

## Rebuilding from Source

Full C# source (`Source\RLModLoader.cs`, `Source\RogueLegacyTrainer.cs`) and `Source\build.ps1` are included (uses built-in Windows `.NET Framework 4.0` `csc.exe` `/platform:x86`):

```powershell
cd Source
.\build.ps1 -Game "E:\EpicGames\RogueLegacy"
```

---

*For offline, single-player use and reverse-engineering research.*
