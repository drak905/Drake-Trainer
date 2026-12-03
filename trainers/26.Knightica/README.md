# Knightica In-Game Trainer (v1.0.0)

A portable, non-destructive **BepInEx 5 + HarmonyX** in-game trainer and tactical intel overlay for **Knightica** (Unity 2022.3.62f2 Mono x64 — Epic Games / Steam / GOG).

Original game binaries (`Knightica.exe`, `Assembly-CSharp.dll`, assets) remain **100% unmodified on disk**. All hooks run cleanly in memory and coexist seamlessly with the **Knightica Vietnamese Language Pack**.

---

## Features & In-Game Hotkeys

| Hotkey | Feature | Behavior |
| :-: | :--- | :--- |
| **`Insert`** / **`Home`** | **Toggle In-Game Menu** | Shows / hides the draggable trainer overlay (`OnGUI`) with live Commander HP, Gold/Currencies, Shop Level, World/Round, toggle pills, and one-click action buttons. |
| **`F1`** | **God Mode (Toggle)** | Player Commander becomes immortal (`IsImmortal = true`, negative HP deltas blocked) and all Player Army units (`TeamID == 1`) ignore incoming damage and lethal hits. |
| **`F2`** | **Add +10,000 Gold & +50 Rerolls** | Safely adds `+10,000` Gold / Shop Currencies and `+50` Free Rerolls through the game's official `Currency.Add()` API (updates HUD & save data; skips `HealthCurrency` so HP is untouched). |
| **`F3`** | **Unlimited Money & Infinite Items (Toggle)** | Makes all Shop troops, spells, items, XP, and grid tiles always affordable (`CanBuy = true`), prevents currency deduction on purchase, and prevents `PlayerInventory` consumable items from expiring (`IsUsedUp = false`). |
| **`F4`** | **Unlimited Rerolls & Max Board Tiles/Cap (Toggle)** | Free unlimited shop & event rerolls (`ShopData.CanRoll = true`, `_ForcedFree = true`), unlocks all locked grid tiles on the board, and raises maximum unit capacity to `20`. |
| **`F5`** | **Unit & Battle Speed (Cycle `1x` → `2x` → `4x`)** | Multiplies player unit movement speed (`FormationData.SpeedMultiplier`) and game battle time scale (`TimeManager`) while preserving pause (`0x`) and death slow-mo. |
| **`F6`** | **Map Steps, Enemy & Item Intel (Toggle)** | Opens a side intel panel showing the complete `CurrentWorld` roadmap (including hidden steps), active enemy squads/stats, current shop offers, and equipped inventory items. |
| **`F7`** | **One-Hit Kill (Toggle)** | Any enemy unit (`TeamID != 1`) dies instantly on hit. Includes a **"Win Battle Now"** menu button using Knightica's native kill routine. |
| **`F8`** | **Level Up Shop & Troop XP** | Immediately upgrades Shop Roll Level and grants full level-up XP to all active player formations. |
| **`F9`** | **Unlock All Commanders & Codex** | Unlocks all entries in `UnlockableDatabase` and saves progression. |

---

## Quick Installation (Any Windows PC)

1. Extract the `Knightica-Trainer-v1` folder anywhere on your PC.
2. Make sure **Knightica** is closed.
3. Double-click **`Install.bat`** (or **`Install-Trainer.bat`**).
   - The installer automatically finds Knightica across **Epic Games Launcher manifests**, **Steam libraries**, and standard drives (`C:\`, `D:\`, `E:\`).
   - If installed in a custom path, run:
     ```powershell
     .\install.ps1 -GamePath "D:\Games\Knightica"
     ```
4. Launch **Knightica** normally (via Epic Games Launcher, `EOSBootstrapper.exe`, or `Knightica.exe`).
5. Press **`Insert`** (or **`Home`**) to open/close the Trainer Menu, and **`F1`–`F9`** to toggle features.

> **Coexistence with Vietnamese Pack:** Both `Knightica-Trainer-v1` and `Knightica-Vietnamese-v1` share BepInEx 5.4.23.3. Installing either pack preserves existing plugins automatically.

---

## Uninstallation

Double-click **`Uninstall.bat`** (or run `.\uninstall.ps1`).
- Removes `KnighticaTrainer.dll` cleanly.
- If another BepInEx plugin (such as `KnighticaVietnamese`) is installed, keeps the shared BepInEx loader intact; otherwise removes BepInEx and restores any original loader files.

---

## Rebuilding from Source

Full C# source (`Source\KnighticaTrainer.cs`) and build script (`Source\build.ps1`) are included (uses built-in Windows .NET Framework `csc.exe`, no Visual Studio SDK required):

```powershell
cd Source
.\build.ps1 -Game "E:\EpicGames\KnighticavleXT"
```

---

## Troubleshooting

- **Hotkeys don't respond:** Make sure the Knightica game window is focused. Knightica uses Unity's New Input System (`Unity.InputSystem`), which this trainer binds natively via `Keyboard.current`.
- **Epic Games Launcher disables mods:** Our `doorstop_config.ini` sets `ignore_disable_switch = true` so BepInEx loads reliably even when launched through Epic.
- **No currencies shown yet:** Currencies (`Gold`, `Souls`, `Free Rerolls`) initialize when you start or continue a run.

---

*For offline, single-player use and reverse-engineering research.*
