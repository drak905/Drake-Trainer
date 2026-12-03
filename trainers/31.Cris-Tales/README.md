# Cris Tales In-Game Trainer (v1.0.0)

A portable, non-destructive **BepInEx 5 + HarmonyX** in-game trainer and chest/item intel overlay for **Cris Tales** (Unity `2019.4.9f1` Mono x64 — Epic Games / Steam / GOG).

Original game files (`Cristales.exe`, `UnityPlayer.dll`, `Assembly-CSharp.dll`, assets) remain **100% unmodified on disk**. All hooks run cleanly in memory and coexist seamlessly with the **Cris Tales Vietnamese Language Pack** (`CrisTales-Vietnamese-v1`).

---

## Features & In-Game Hotkeys

| Hotkey | Feature | Behavior |
| :-: | :--- | :--- |
| **`Insert`** / **`Home`** | **Toggle In-Game Menu** | Shows / hides the draggable trainer overlay (`OnGUI`) with live party HP, Marbles balance, Syncro bar counter, reward multiplier, toggle buttons, and action buttons. |
| **`F1`** | **God Mode (Party Invincible)** | Blocks incoming damage (`CalculateNetDamageToPlayer = 0`), adventure HP loss, player `StatsManager.ChangeHP` decrements, and lethal player `RPGUnit.Kill` calls; heals the party when enabled. |
| **`F2`** | **Add +50,000 Marbles** | Adds `+50,000` Marbles (`+10k` / `+100k` also available as menu buttons) through `InventoryManager.ModifyCurrency()` so HUD counters and Articy `Global_Inventory_Data.Gold` stay in sync. |
| **`F3`** | **Unlimited Money & Items (Toggle)** | Prevents negative currency deductions, sets store buy prices to `0` (`GetBuyPrice = 0`), keeps weapon-upgrade costs non-destructive, and prevents `BattleItem` consumables from decreasing on use/discard (`SellItem` still works normally when selling for cash). |
| **`F4`** | **Infinite MP & Max Syncro (Toggle)** | Blocks negative `StatsManager.ChangeMP` on player units and keeps the Syncro gauge charged (`SyncroValueManager`). |
| **`F5`** | **Character Move Speed (`1x` → `2x` → `3x`)** | Multiplies player NavMesh exploration speed (`PlayerUnitMovement`, `MatiasMovement`) and Dragon flight speed (`DragonController`). |
| **`F6`** | **Show All Chests & Items on Map (Toggle)** | Draws in-world ESP labels/distances over chests (`[CHEST]` / `[OPENED]`), interactables, and exits (`ExplorationSceneChanger`), plus opens a side intel panel listing all scene chests, interactables, and doors with distances. |
| **`F7`** | **One-Hit Kill (Enemies Only)** | Amplifies non-capture damage dealt to NPCs (`CalculateNetDamageToNPC`) to `maxHP + 99999`. |
| **`F8`** | **Auto Perfect Attack & Parry (Toggle)** | Triggers `RTEManager` excellent timing windows and upgrades non-`NONE` `RTEStandard.Judge()` results to `RTEResult.EXCELLENT`. |
| **`F9`** | **No Random Encounters (Toggle)** | Bypasses `BattleTrigger.Step()` encounter accumulation while exploring. |
| **Menu Buttons** | **Utility Actions** | **Full Heal Party**, **Instant Win Battle** (via `VictoryCheat` event), **Rewards Multiplier** (`1x` → `2x` → `5x` EXP & Marbles), and **+10 Owned Items** (adds +10 to owned consumables). |

> **Gameplay Note on Jumping:** *Cris Tales* is a 2.5D NavMesh JRPG with **no active player jump mechanic** (`PlayerPhysics` is unused prototype code). Use **`F5` Move Speed (`1x`–`3x`)** and **`F9` No Random Encounters** for fast exploration traversal.

---

## Quick Installation (Any Windows PC)

1. Extract the `CrisTales-Trainer-v1` folder anywhere on your PC.
2. Make sure **Cris Tales** (`Cristales.exe`) is closed.
3. Double-click **`Install.bat`** (or **`Install-Trainer.bat`**).
   - Automatically detects Cris Tales across **Epic Games Launcher v2** (`installations.jsonl`), legacy Epic manifests, **Steam** libraries, **GOG**, and standard drives (`C:\`–`Z:\`).
   - For a custom install directory, run:
     ```powershell
     .\install.ps1 -GamePath "D:\Games\CrisTales"
     ```
4. Launch **Cris Tales** normally through **Epic Games Launcher** (or Steam/GOG).
5. Press **`Insert`** (or **`Home`**) in-game to toggle the Trainer Menu, and **`F1`–`F9`** for hotkeys.

> **Coexistence with Vietnamese Pack:** Both `CrisTales-Trainer-v1` and `CrisTales-Vietnamese-v1` share BepInEx `5.4.23.3`. Installing or uninstalling either package preserves the other plugin cleanly.

---

## Uninstallation

Double-click **`Uninstall.bat`** (or run `.\uninstall.ps1`).
- Removes `CrisTalesTrainer.dll`, its install manifest, and config cleanly.
- If another BepInEx plugin (such as `CrisTalesVietnamese`) is still installed, keeps the shared BepInEx loader intact; otherwise removes BepInEx and restores any original backed-up loader files.

---

## Rebuilding from Source

Full C# source (`Source\CrisTalesTrainer.cs`) and build script (`Source\build.ps1`) are included (compiles with built-in Windows .NET Framework `csc.exe` `/langversion:5`, zero Visual Studio SDK required):

```powershell
cd Source
.\build.ps1 -Game "E:\EpicGames\CrisTales"
```

---

## Troubleshooting

- **Epic Games offline launch pauses at splash / Preload:** Cris Tales uses Epic Online Services (`EOSSDKComponent.Login`) at boot and waits for Epic Launcher's `-AUTH_PASSWORD` token before entering `MainMenu`. Always start Cris Tales from **Epic Games Launcher** for normal play.
- **Epic Launcher disables mods:** Bundled `doorstop_config.ini` sets `ignore_disable_switch = true` and `BepInEx.cfg` sets `HideManagerGameObject = true` for clean injection.
- **Hotkeys don't trigger:** Click inside the Cris Tales window so it has focus. Note that **`F2`** and **`F4`** require an initialized save/inventory session (`InventoryManager` / `PartyManager`).

---

*For offline, single-player use and reverse-engineering research.*
