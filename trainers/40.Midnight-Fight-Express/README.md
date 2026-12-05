# Midnight Fight Express - Trainer v1.0 (in-game menu)

A trainer for **Midnight Fight Express** (Jacob Dzwinel, GOG build, Windows x64, Unity 2020.3 / IL2CPP). The menu is drawn **inside the game window**
(Dear ImGui on the game's own Direct3D 11 frame), with an **F-key toggle for every feature**.

> Tóm tắt tiếng Việt: giải nén -> **tắt game** -> chạy **`Install.bat`** (hoặc kéo thư mục game thả lên `Install.bat`) -> mở game, vào một màn chơi và bấm **F9**
> (hoặc **Insert**) để mở menu trainer ngay trong game. Menu có thể chuyển sang **Tiếng Việt** (phím **F11** hoặc mục *Cài đặt*). Gỡ cài đặt: **`Uninstall.bat`**.
> **Hãy sao lưu save trước** (xem mục 3). Game **không có nút nhảy**, nên không có tính năng "nhảy vô hạn"; thay vào đó có "không chết khi rơi + thể lực vô hạn".

Tested on the GOG build with `GameAssembly.dll` SHA-256 `680D78DD...E9C2` (GOG game id 2024445598). Single-player only; no anti-cheat or DRM is touched.
**GOG Galaxy is not needed to be closed or started by the trainer**: the game starts the same way it did before (in our tests Galaxy was running).
No game file is modified: the trainer is a `version.dll` proxy loaded next to `MidnightFightExpress.exe`; it works through the game's own IL2CPP API.

## Tested / not tested

Tested in the game (new game, tutorial level; also together with the Vietnamese pack, 5 of 5 hooks): the F9 menu, **F1** (Immortal on), **F2** (+10,000 money),
**F3** (money 1,500 -> 999,999), **F4** (`BlockHeightDeath` 0 -> 1 -> 0), **F5** (all three speed modes measured), **F7** (rage 0 -> 100), **F11** (VI/EN menu), **F12**.
**Not tested in the game:** **F8** (unlimited ammo, weapons don't break), **one-hit kill** and whether **F1** blocks real enemy hits. The first level has no
reachable enemy or gun before the tutorial ends. These hooks installed (8 of 8) but have not fired yet. **F6**: the flags are set (`1111`), but the game's `FindAllFocusElements` call
throws an error outside Focus mode (the trainer stops calling it after 3 tries), and no highlight was seen on screen in the tutorial. Treat F6 as unproven.
Not tested: playing with GOG Galaxy closed.

## What this game does NOT have (so the trainer does not fake it)

* **Jump.** The game has no jump button (the README of the game says so), so "unlimited jump" does not exist. F4 gives the nearest useful thing: **no fall death + unlimited stamina**.
* **A map.** The game has no map. F6 turns on the game's own *Focus* highlight for pickups, weapons and characters so that they are shown without holding the Focus key.
* **Items / inventory.** The pickups are weapons. F8 means **unlimited ammo + weapons that do not break**.

---

## 1. Install

1. **Close the game.**
2. Unzip this package anywhere.
3. Double-click **`Install.bat`**. It finds the game through the GOG registry key (`HKLM\SOFTWARE\WOW6432Node\GOG.com\Games\2024445598`) or common folders.
   If it does not find it, **drag the game folder onto `Install.bat`**, or run
   `powershell -ExecutionPolicy Bypass -File install.ps1 -GameDir "D:\GOG Games\Midnight Fight Express"`.
4. Start the game (from GOG Galaxy or `MidnightFightExpress.exe`), open or start a game.
5. Press **F9** (or **Insert**): the trainer menu opens. Press it again to hide it.

Only **one file** is copied: `version.dll` (listed in `MidnightFightExpress_Trainer_install_manifest.txt`); the trainer then writes its log and settings into the
folder `MFETrainer\` next to it. Re-running the installer is safe. If another mod already uses `version.dll`, it is saved as `version.dll.orig` and restored by the
uninstaller (two `version.dll` proxies cannot run together). The installer checks the hash of `GameAssembly.dll` and warns when the game was updated.
The **Midnight Fight Express Vietnamese pack** uses `winmm.dll` and the folder `MFEVietnamese\`, so the two packs can be installed and removed in **any order**.

**Uninstall:** close the game and run **`Uninstall.bat`** (it also deletes the trainer's own log/settings files in `MFETrainer\`; saves are never touched).

## 2. Hotkeys and menu

Hotkeys react only while the **game window is in front** and **Alt is not held**. While the menu is open the game does not get your mouse and keyboard.

| Key | Menu entry | What it does |
|---|---|---|
| **F1** | God mode | The **player** takes no damage (the damage functions of the player are skipped, and `Immortal` is switched on). Enemies are not affected. Toggle. |
| **F2** | +10,000 money | Adds 10,000 to your money (the menu also has a **+10 skill points** button). |
| **F3** | Unlimited money | Keeps your money at 999,999 or more (toggle). |
| **F4** | No fall death + unlimited stamina | Switches the game's own `BlockHeightDeath` on (falling from a height does not kill) and keeps stamina full (toggle). |
| **F5** | Speed x2 | See "Speed" below (toggle). |
| **F6** | Show pickups / weapons / characters | Turns on the game's Focus highlight for pickups, weapons and characters (toggle). |
| **F7** | Full heal + rage | Sets health, energy (rage) and stamina to their maximum. |
| **F8** | Unlimited ammo + weapons don't break | The player's guns do not lose ammo and the held weapon keeps its durability (toggle). |
| **F9 / Insert** | - | Show / hide the menu. |
| **F11** | Settings -> Language | English <-> Tieng Viet. |
| **F12** | Settings -> Write diagnostics | Writes the game state to `MFETrainer\mfe_trainer.log` (useful for bug reports). |
| - | One-hit kill | In the menu only, **off by default**: the player's hits kill any enemy at once. |

With the menu closed, a strip in the top-left corner lists the active features, and a message flashes at the top whenever you press a key.
Settings (language, UI scale, strip on/off) are saved in `MFETrainer\mfe_trainer.ini`.

**Speed.** Tried in this order: the game's own speed boost (`GiveAdditionalSpeedBoost`), the player's animator speed, then `Time.timeScale`. In our walking test the game's boost
gave no measurable gain (about 3.5-4.6 units/s, same as normal), the animator speed gave about 6.3 units/s (x1.8, only the player, attacks are faster too) and `Time.timeScale`
gave about 7.0 units/s (x2, enemies are faster too). **The default is the animator speed.** You can change it in `MFETrainer\mfe_trainer.ini`:
```
[trainer]
speed_mode=3
```
(0 = default animator, 1 = game boost, 2 = animator, 3 = time scale).

## 3. Read this before you use it

* **Back up your save first.** The game keeps its saves through the GOG Galaxy SDK here:
  `%LOCALAPPDATA%\GOG.com\Galaxy\Applications\55542494943017777\Storage\Shared\Files\MFE*.dat` (also `Gameplay\` and `RemoteConfigCache\` next to `Storage\`).
  Settings of the engine are in `HKCU\Software\JacobDzwinel` and the engine log is in `%USERPROFILE%\AppData\LocalLow\JacobDzwinel`. Copy these to go back.
* **Achievements and leaderboards:** the game's own README warns that GOG Galaxy achievements and leaderboards can be affected by cheats. The trainer never calls
  the game's achievement reset / complete-level / unlock-all functions, but money, health and speed changes can still change what you earn. It cannot take anything back.
* The trainer works only **inside a level** for health, stamina, speed, ammo and highlights; money works as soon as a profile is loaded.
* The menu needs the game to render with **Direct3D 11** (the default).
* Antivirus programs sometimes flag any `version.dll` proxy as "DLL hijacking". It is a false positive - full source is in `source\`.

## 4. Troubleshooting

* Log: `MFETrainer\mfe_trainer.log` in the game folder. A healthy start looks like:
  ```
  hooks installed: 8 of 8 (missing=0)
  overlay: Present hooked at ...
  overlay: ImGui initialised (...)
  ```
* If the game was updated, the installer warns when `GameAssembly.dll` differs. Everything is looked up **by name**, so a patch usually still works;
  anything missing is reported in the log as `missing: ...` and the trainer stays disabled instead of crashing.
* Open the menu automatically at start (for screenshots): create an empty file `MFETrainer\trainer_menu_open.flag`.
* Developer hooks: `MFETrainer\trainer_cmd.txt` (one command per line: `money skill heal diag god umoney safe speed show ammo ohk menu`, `speedmode N`, `speedlog 1|0`,
  `count <Class> [Namespace]`, `where`) is executed once and deleted. `MFETrainer\trainer_dump.flag` writes a class dump.
* After a feature is used for the first time, the log has a line starting with `selftest:` that shows what the game reported back; `F12` adds hook counters.

## 5. How it works (for modders)

Unity **2020.3.32f1**, IL2CPP, x64, Direct3D 11. The game loads `version.dll`; ours is loaded first, forwards its exports to the real system DLL and starts the trainer in a thread.
The thread waits until the il2cpp runtime is up, then:

* **Game logic** (`source\src\mfe_game.c`): everything is looked up **by name** through the il2cpp C API exported by `GameAssembly.dll`
  (`GameController`, `Players.Stats` money, `Gameplay.Player.PlayerStatus` / `PlayerMovement`, `PlayerWeapons`, `ShootingWeapon`, `UnityEngine.Time`).
  A MinHook detour on `RewiredInputController.Update` is the per-frame tick on the main thread. Other detours: `PlayerStatus.Damage` (two forms), `DamageNoVisuals`,
  `DecreaseStamina`, `ShootingWeapon.DecreaseAmmo`, `PlayerWeapons.Hit`, `CharacterStatus.Damage`.
* **Overlay** (`source\src\mfe_overlay.cpp`): a throw-away D3D11 device gives the address of `IDXGISwapChain::Present`, detoured with MinHook; each frame a Dear ImGui frame is drawn.
* **Rebuild:** `cd source` -> `pip install ziglang==0.13.0.post1` -> `python build.py` -> `out\version.dll`. Third-party sources are in `source\third_party`
  (MinHook, BSD-2-Clause; Dear ImGui, MIT).

## 6. Package contents

```
Install.bat / install.ps1        installer (finds the game, verifies hashes, copies version.dll)
Uninstall.bat / uninstall.ps1    removes the trainer again (restores a foreign version.dll if there was one)
payload\version.dll              the trainer itself
source\                          full source, build.py, MinHook + Dear ImGui sources and licences
SHA256SUMS.txt                   hashes of every file in this package
```

Credits: [MinHook](https://github.com/TsudaKageyu/minhook) (BSD-2-Clause), [Dear ImGui](https://github.com/ocornut/imgui) (MIT).
*Midnight Fight Express* belongs to Jacob Dzwinel / Humble Games; this is an unofficial fan tool that contains no game assets.
