# Down in Bermuda - macOS Trainer v1.0 (in-game Metal menu)

A native **macOS Universal (`arm64` + `x86_64`)** trainer for **Down in Bermuda** (Yak & Co, Epic Games Store, macOS, Unity 6 / IL2CPP / Metal). The control menu is drawn **inside the game window** (Dear ImGui on Unity's Metal frame), with hotkeys for every feature.

> Tóm tắt tiếng Việt: giải nén -> **tắt game** -> chạy **`Install.command`** (hoặc `./install.sh`) -> mở game bằng Epic Games Launcher, vào một file save và bấm **F9** (hoặc **Cmd+Shift+M** / **Insert**) để mở menu trainer ngay trong game. Menu có thể chuyển sang **Tiếng Việt** (phím **F11** hoặc mục *Cài đặt*). Gỡ cài đặt: **`Uninstall.command`** (hoặc `./uninstall.sh`).
> **Hãy sao lưu save trước** (xem mục 3): các tính năng ghi vào slot save hiện tại và có thể mở thành tựu Epic.

Tested on the macOS retail build **1.8.5 (633)**, `GameAssembly.dylib` SHA-256 `AC9078A8...FE62`. Single-player only; Epic's login is never bypassed (start the game from the Epic Games Launcher as usual).

## What this game does NOT have (so the trainer does not fake it)

Down in Bermuda is a puzzle game. It has **no health, no money / currency and no jump**, so these features **do not exist in this game**:

* god mode - not in this game (nothing can hurt you)
* add money / unlimited money - not in this game (there is no currency)
* unlimited jump - not in this game (the character does not jump)

The trainer instead drives what the game really has: islands, stars, keys, relics, maps and time.

---

## 1. Install

1. **Close the game.**
2. Unzip `DownInBermuda-Trainer-macOS-v1.zip` anywhere.
3. Double-click **`Install.command`** (or in Terminal run `./install.sh` — auto-detects the game from Epic Games Launcher v2 data, Steam libraries, `~/Games`, or `/Applications`; or pass the path explicitly: `./install.sh "/Users/you/Games/DownInBermuda"`).
   > If macOS Gatekeeper blocks `Install.command` on first double-click: right-click -> **Open**, or run `xattr -dr com.apple.quarantine . && ./install.sh` inside the unzipped folder.
4. Start the game **from the Epic Games Launcher**, open a save slot.
5. Press **F9** (or **Cmd+Shift+M** / **Insert**): the trainer menu opens. Press it again to hide it.

Only `Contents/Frameworks/GameAssembly.dylib` is replaced with a re-exporting proxy (`LC_REEXPORT_DYLIB` -> `@loader_path/GameAssembly.dylib.orig`); the original `GameAssembly.dylib` is preserved untouched as `GameAssembly.dylib.orig`.

**Uninstall:** close the game and run **`Uninstall.command`** (or `./uninstall.sh`). It restores `GameAssembly.dylib.orig` and removes trainer log/settings files; saves are never touched.

---

## 2. Hotkeys and menu

Hotkeys react only while the **game window is active**. While the menu is open, mouse and keyboard input inside the game viewport goes to ImGui instead of the game (window titlebar dragging and `Cmd+Q` / `Cmd+H` still work).

> **MacBook Fn-key tip:** If macOS is set to use F1–F12 for media/brightness keys, hold **`Fn + F9`** (or use **`Cmd+Shift+M`** anytime without `Fn`).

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
| **F9 / Cmd+Shift+M / Insert** | - | Show / hide the menu. |
| **F11** | Settings -> Language | English <-> Tiếng Việt. |
| **F12** | Settings -> Write diagnostics | Writes the game state to `bermuda_trainer.log`. |

---

## 3. Read this before you use it

* **Back up your save first.** Every Progress button writes into the **current save slot**, like normal play. macOS saves live here:
  `~/Library/Application Support/co.yakand.epic.downinbermuda/`
  Copy that folder before testing if you want to roll back.
* **Epic achievements:** unlocking islands, collecting every key / relic / map or filling gates can **unlock Epic Games achievements** on your account.
* The trainer works only **inside a running game with a save loaded**. On the title screen the menu says it is waiting.

---

## 4. Troubleshooting & Developer Hooks

* **Log location:** `bermuda_trainer.log` inside the game folder (or `~/Library/Application Support/DownInBermudaTrainer/bermuda_trainer.log` if the game folder is read-only).
* A healthy start shows:
  ```
  overlay: Metal hooked ...
  overlay: AppKit sendEvent: hooked on PlayerApplication
  overlay: ImGui initialised (...)
  il2cpp runtime ready
  hook: AppDelegate.Update at ... installed
  ```
* **Open menu on launch:** create an empty `trainer_menu_open.flag` in the game directory (or set `BM_MENU_AUTOOPEN=1`).
* **Class dump & command file:** `trainer_dump.flag` writes `bm_classdump.txt` and `bm_engine_dump.txt`; `trainer_cmd.txt` (one command per line: `unlock reveal stars keys relics time2 markers gates diag menu`, or `invoke <Class> <Method>`) is executed once and deleted.

---

## 5. How it works & Rebuild

* **Proxy loader (`source/src/bm_trainer_mac.c`)**: Built as a Universal (`arm64` + `x86_64`) `GameAssembly.dylib` with `LC_REEXPORT_DYLIB` pointing to `@loader_path/GameAssembly.dylib.orig`. It waits for Unity to finish initializing Metal & IL2CPP, resolves all 43 `il2cpp_*` C API symbols from `GameAssembly.dylib.orig` via `dlopen`/`dlsym`, and attaches its thread.
* **Game logic (`source/src/bm_game_mac.c`)**: Looks up all game classes, fields, and methods by name at runtime and hooks `AppDelegate.Update` by atomically swapping `MethodInfo->methodPointer` (`slot[0]`).
* **Metal + AppKit overlay (`source/src/bm_overlay_mac.mm`)**: Swizzles `MTLCommandBuffer` (`presentDrawable:` + `commit`) to inject a Dear ImGui Metal render pass (`MTLLoadActionLoad`) before submission, and swizzles `PlayerApplication sendEvent:` on the main thread for hotkeys and input isolation.
* **Rebuild**:
  ```bash
  cd source
  python3 build.py                   # -> out/GameAssembly.dylib (Universal arm64 + x86_64)
  python3 tools/build_pack.py        # -> updates payload/, SHA256SUMS.txt, and packages/DownInBermuda-Trainer-macOS-v1.zip
  ```

Credits: [Dear ImGui](https://github.com/ocornut/imgui) v1.91.9 (MIT). *Down in Bermuda* belongs to Yak & Co; this is an unofficial fan tool containing no game assets.
