# Down in Bermuda - Trainer v1.0 (in-game menu)

A trainer for **Down in Bermuda** (Yak & Co, Epic Games Store, Windows x64, Unity 6 / IL2CPP). The control menu is drawn **inside the game window**
(Dear ImGui on the game's own Direct3D 11 frame), with an **F-key toggle for every feature**.

> Tóm tắt tiếng Việt: giải nén -> **tắt game** -> chạy **`Install.bat`** -> mở game bằng Epic Games Launcher, vào một file save và bấm **F9** (hoặc **Insert**)
> để mở menu trainer ngay trong game. Menu có thể chuyển sang **Tiếng Việt** (phím **F11** hoặc mục *Cài đặt*). Gỡ cài đặt: **`Uninstall.bat`**.
> **Hãy sao lưu save trước** (xem mục 3): các tính năng ghi vào slot save hiện tại và có thể mở thành tựu Epic.

Tested on the retail build **1.8.5 (635)**, `GameAssembly.dll` SHA-256 `04CC5F6E...A418`. Single-player only; no anti-cheat or DRM is touched,
Epic's login is never bypassed (start the game from the Epic Games Launcher as usual).
No game file is modified: the trainer is a `version.dll` proxy loaded next to `DowninBermuda.exe`; it works through the game's own IL2CPP API.

## What this game does NOT have (so the trainer does not fake it)

Down in Bermuda is a puzzle game. It has **no health, no money / currency and no jump**, so these features **do not exist in this game**:

* god mode  - not in this game (nothing can hurt you)
* add money / unlimited money - not in this game (there is no currency)
* unlimited jump - not in this game (the character does not jump)

The trainer instead drives what the game really has: islands, stars, keys, relics, maps and time.

---

## 1. Install

1. **Close the game.**
2. Unzip this package anywhere.
3. Double-click **`Install.bat`** (finds the game through the Epic launcher data, Steam libraries or common folders; or run
   `powershell -ExecutionPolicy Bypass -File install.ps1 -GameDir "D:\Epic\DownInBermuda"`).
4. Start the game **from the Epic Games Launcher**, open a save slot.
5. Press **F9** (or **Insert**): the trainer menu opens. Press it again to hide it.

Only **one file** is copied: `version.dll` (listed in `DownInBermuda_Trainer_install_manifest.txt`). Re-running the installer is safe. If another mod already
uses `version.dll`, it is saved as `version.dll.orig` and restored by the uninstaller (two `version.dll` proxies cannot run together).
The **Down in Bermuda Vietnamese pack** uses `winmm.dll`, so the two packs can be installed and removed in **any order**.

**Uninstall:** close the game and run **`Uninstall.bat`** (it also deletes the trainer's own log/settings files; saves are never touched).

## 2. Hotkeys and menu

Hotkeys react only while the **game window is in front**. While the menu is open the game does not get your mouse and keyboard.

| Key | Menu entry | What it does |
|---|---|---|
| **F1** | Progress -> Unlock all islands | Calls the game's own `SetWorldUnlocked` for every island. |
| **F2** | Progress -> Reveal star map | Marks every map of every island as collected, so the whole star map is shown. |
| **F3** | Progress -> Fill star gates | Sets the stars of every star gate in the island you are on to the number it needs. |
| **F4** | Progress -> All keys | Collects every key type and sets every island's key count to its total. |
| **F5** | Progress -> All relics | Sets every island's relic count to its total. |
| **F6** | World -> Time x2 | Doubles the game's time scale (toggle; off puts it back to 1). Paused (0) is left alone. |
| **F7** | World -> Item markers | Draws a marker on every star (`*`), relic (`R`), key (`K`), map (`M`) and memory (`Y`) that is not collected yet. |
| **F8** | World -> Gate debug skip | Turns on the game's own `DebugSkipUnlockCheck` on every star gate (toggle). |
| **F9 / Insert** | - | Show / hide the menu. |
| **F11** | Settings -> Language | English <-> Tieng Viet. |
| **F12** | Settings -> Write diagnostics | Writes the game state to `bermuda_trainer.log` (useful for bug reports). |

The top of the menu shows live counters (islands unlocked, keys, relics, maps, time scale). With the menu closed, a strip in the top-left corner lists the
active features, and a message flashes at the top whenever you press a key. Settings (language, UI scale, strip on/off) are saved in `bermuda_trainer.ini`.

## 3. Read this before you use it

* **Back up your save first.** Every Progress button writes into the **current save slot**, like normal play. Saves are here:
  `%USERPROFILE%\AppData\LocalLow\Yak and Co\Down in Bermuda\epic` (and settings in `HKCU\Software\Yak and Co`). Copy that folder to go back.
* **Epic achievements:** unlocking islands, collecting every key / relic / map or filling gates can **unlock Epic Games achievements** on your account
  (the game reports them through the Epic SDK). The trainer cannot take an achievement back.
* The trainer works only **inside a running game with a save loaded**. On the title screen the menu says it is waiting.
* The menu needs the game to render with **Direct3D 11** (the default on every GPU we tested; the game itself refuses Direct3D 12 on some GPUs).
* Antivirus programs sometimes flag any `version.dll` proxy as "DLL hijacking". It is a false positive - full source is in `source\`.

## 4. Troubleshooting

* Log: `bermuda_trainer.log` in the game folder. A healthy start looks like:
  ```
  il2cpp runtime ready
  hook: AppDelegate.Update at ... installed
  overlay: Present hooked at ...
  overlay: ImGui initialised (...)
  ```
* If the game was updated, the installer warns when `GameAssembly.dll` differs. Everything is looked up **by name**, so a patch usually still works;
  anything missing is reported in the log as `missing: ...` and the trainer stays disabled instead of crashing.
* If the game freezes or quits right at start, check that **OneDrive** is running if your saves live there, and try **Uninstall.bat** to confirm the trainer is not the cause.
* Open the menu automatically at start (for screenshots): create an empty file `trainer_menu_open.flag` in the game folder.
* Developer hooks: `trainer_dump.flag` writes a full class dump (`bm_classdump.txt`); `trainer_cmd.txt` (one command per line: `unlock reveal stars keys relics time2 markers gates diag menu`,
  or `invoke <Class> <Method>` to call a no-argument method of the first live object of a game class) is executed once and deleted.
* The island counter in the menu counts the 10 world entries the game defines (`Turtle ... Icy`). In this game version only six of them hold keys, maps and relics (30 relics in total).
* **Item markers:** an item that is outside the picture is shown as a ring pinned to the screen edge, on the side where it is; items in view get a full-size ring with a letter.

## 5. How it works (for modders)

Unity **6000.3.26f1**, IL2CPP metadata v39 (the usual dumpers cannot read it), x64, Direct3D 11. `UnityPlayer.dll` imports `VERSION.dll`, so our `version.dll`
is loaded first; it forwards all 17 exports to the real system DLL and starts the trainer in a thread. The thread waits until the il2cpp runtime is up, then:

* **Game logic** (`source\src\bm_game.c`): everything is looked up **by name** through the il2cpp C API exported by `GameAssembly.dll`
  (`Bermuda.Data.UserData.GameData`, `GameDataContainer`, `WorldStats`, `StarGate`, `Star`/`Relic`/`Key`/`Map`/`Memory`, `UnityEngine.Time`, `Camera`).
  One MinHook detour on `AppDelegate.Update` (found through `MethodInfo.methodPointer`, no hard-coded address) is the per-frame tick on the game's main thread.
  The menu and the hotkey thread only post requests.
* **Overlay** (`source\src\bm_overlay.cpp`): a throw-away D3D11 device gives the address of `IDXGISwapChain::Present`, detoured with MinHook; each frame a Dear ImGui
  frame is drawn on the back buffer. Item markers are projected with `Camera.WorldToScreenPoint`.
* **Rebuild:** `cd source` -> `pip install ziglang==0.13.0.post1` -> `python build.py` -> `out\version.dll`. Third-party sources are in `source\third_party`
  (MinHook, BSD-2-Clause; Dear ImGui v1.91.9, MIT).

## 6. Package contents

```
Install.bat / install.ps1        installer (finds the game, verifies hashes, copies version.dll)
Uninstall.bat / uninstall.ps1    removes the trainer again (restores a foreign version.dll if there was one)
payload\version.dll              the trainer itself
source\                          full source, build.py, MinHook + Dear ImGui sources and licences
SHA256SUMS.txt                   hashes of every file in this package
```

Credits: [MinHook](https://github.com/TsudaKageyu/minhook) (BSD-2-Clause), [Dear ImGui](https://github.com/ocornut/imgui) (MIT).
*Down in Bermuda* belongs to Yak & Co; this is an unofficial fan tool that contains no game assets.
