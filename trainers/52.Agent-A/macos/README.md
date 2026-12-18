# Agent A: A Puzzle in Disguise — macOS Trainer v1.0 (in-game Metal menu)

A native **macOS Universal (`arm64` + `x86_64`)** trainer for **Agent A: A Puzzle in Disguise** (Yak & Co, Epic Games Store build `5.6.7.1443.mac`, Unity `6000.3.26f1` IL2CPP, Metal). The interactive menu renders directly inside the game window via Dear ImGui (`v1.91.9`) on Metal, with **Tiếng Việt** (default) and **English** support.

> **Hướng dẫn nhanh (Tiếng Việt):**
> Giải nén -> **tắt game** -> nhấp đúp **`Install.command`** (hoặc chạy `./install.sh`) -> mở game -> bấm **F9** (hoặc **Cmd+Shift+M** / **Insert**) để mở menu trainer ngay trong game.
> * Menu mặc định hiển thị **Tiếng Việt** (bấm **F11** để chuyển **Tiếng Việt ↔ English**).
> * Phím **F10** được chừa trống cho gói Việt hóa macOS đi kèm.
> * Gỡ cài đặt sạch sẽ: đóng game và chạy **`Uninstall.command`** (hoặc `./uninstall.sh`) — khôi phục nguyên trạng `GameAssembly.dylib.orig` và không đụng tới file save hay `UnityPlayer.dylib`.

Tested on Epic Games Store macOS build `5.6.7.1443.mac`, vanilla `GameAssembly.dylib` SHA-256 `58E19704C50B3A2A8268DDF5D576D6C7984CE36CA56F331F7FA84E327A6DFCC5` (`206,505,040` bytes, Universal `x86_64` + `arm64`; `arm64` verified live on Apple Silicon, `x86_64` slice compiled/linked Universal without local Rosetta 2 execution). Single-player only; Epic login is never bypassed.

---

## What this game does NOT have (so it is NOT faked)

Agent A is a static-camera point-and-click spy puzzle game. The following concepts **do not exist in this game** and are intentionally omitted rather than faked:

* **No God Mode** — there is no player HP, damage, or death.
* **No Add Money / Unlimited Money** — there is no currency, money, or shop.
* **No Unlimited Jump** — there is no jump or free character locomotion.

Instead, the trainer drives the real game systems: speedrun timer, room collectables, required keys/items, room puzzles, doors/portals, video/cutscene skipping, game speed & transition timing, live ESP markers, achievements/missions, and chapter jumps.

---

## 1. Install / Cài đặt

1. **Close Agent A completely.**
2. Unzip `AgentA-Trainer-macOS-v1.zip` anywhere (keep `install.sh`, `Install.command`, `SHA256SUMS.txt`, and `payload/` together).
3. Double-click **`Install.command`**, or run in Terminal:
   ```bash
   ./install.sh
   # Optional explicit game path:
   ./install.sh "/Users/you/Games/AgentA"
   ```
   > If macOS Gatekeeper blocks `Install.command` on first double-click: Right-click → **Open**, or run `xattr -dr com.apple.quarantine . && ./install.sh`.
4. Launch **Agent A** (from Epic Games Launcher as usual).
5. Press **`F9`** / **`Insert`** / **`Cmd+Shift+M`** to show or hide the in-game menu.

* **Non-destructive proxy:** Replaces `Contents/Frameworks/GameAssembly.dylib` with a Universal re-export proxy (`LC_REEXPORT_DYLIB @loader_path/GameAssembly.dylib.orig`); the original file is preserved untouched as `GameAssembly.dylib.orig`.
* **Coexists with Vietnamese Pack:** The Trainer hooks `GameAssembly.dylib` while the Vietnamese Language Pack uses `UnityPlayer.dylib`, and `F10` is left unconsumed by the Trainer.

### Uninstall / Gỡ cài đặt

Close **Agent A** and double-click **`Uninstall.command`** (or run `./uninstall.sh`). It restores `GameAssembly.dylib.orig` -> `GameAssembly.dylib` and removes trainer config/log files without touching your saves or `UnityPlayer.dylib`.

---

## 2. Features & Hotkeys / Tính năng & Phím tắt

Hotkeys react only while the **Agent A** window is active. While the menu is open, mouse and keyboard input inside the game viewport goes to ImGui (so clicking menu controls does not click-through into puzzle objects).

> **MacBook Fn-key tip:** If macOS uses F1–F12 for media/brightness keys, hold **`Fn + F9`** (or use **`Cmd+Shift+M`** anytime without `Fn`).

| Key | Menu Entry (EN / VI) | Effect |
| :--- | :--- | :--- |
| **F1** | Freeze Speedrun Timer / *Đóng băng thời gian Speedrun* | Toggle: locks `GameDataContainer.SetTotalPlaySeconds(0)` and `AppDelegate.set_totalPlayDuration(0.0f)`. |
| **F2** | Collect All Items in Room / *Nhặt mọi vật phẩm trong phòng* | Action: collects all active `Collectable`s in `CurrentScene` (`30 = Collected`) and calls `refreshInventoryCollectables(0)`. |
| **F3** | Give Keys/Items Needed in Room / *Nhận chìa khóa cần trong phòng* | Action: scans `unlocksWithCollectable` on `Collectable`, `Puzzle`, `Portal`, and `Simple` objects in `CurrentScene`, sets `Collected (30)` + `usedCorrectlyCount = 0`, and refreshes inventory. *(Plus menu button **Give All 132 Items / Nhận toàn bộ 132 vật phẩm**, enumerating all 132 non-ignored `CollectableType` values `1..268`.)* |
| **F4** | Solve Puzzles in Room / *Giải xong câu đố trong phòng* | Action: sets active `Puzzle`s to `Completed (40)` and updates scene state (`checkAutoStateChangesInScene`, `sceneObjectsChangedState`). |
| **F5** | Game Speed x2 / *Tăng tốc độ game x2* | Toggle + Slider (`1.0x`–`3.0x`): pause-safe `Time.timeScale` multiplier (`AppCore.Paused` / `0` left untouched). *(Plus menu toggle **Instant Room & Close-Up Transitions / Chuyển cảnh & phóng to tức thì**.)* |
| **F6** | Show All Items, Puzzles & Hotspots ESP / *Hiện mọi Vật phẩm, Câu đố & Điểm tương tác* | Toggle: projects live interactive `Collectable`, `Puzzle`, `Portal`, and `Simple` focus points via `GameCamera.get_cam().WorldToScreenPoint()`, color-coded with localized names and key hints (`GetInventoryName(unlocksWithCollectable)`) when locked. |
| **F7** | Open Doors & Skip Cutscene / *Mở khóa cửa & Bỏ qua cắt cảnh* | Action: opens closed/locked `Portal`s (`Closed (20)` / `Locked (30)` → `Open (40)`) in `CurrentScene` and skips any playing video (`OnYakVideoComplete(true, false)`) or cutscene (`CutsceneEnded(true)`). |
| **F8** | Unlock All 31 Achievements & Missions / *Mở toàn bộ 31 Thành tựu & Nhiệm vụ* | Action: completes `MissionType` `1..13` (`SetMissionState(..., 3)`) and triggers `AchievementCompleted` for `AchievementType` `1..31` inclusive. *(Plus **Jump to Chapter 1–5** buttons in the menu.)* |
| **F9 / Cmd+Shift+M / Insert** | Menu Toggle | Show / hide the in-game ImGui overlay menu. |
| **F10** | *(Reserved for Vietnamese Pack)* | Intentionally left unconsumed for the companion Vietnamese Language Pack. |
| **F11** | Language / *Ngôn ngữ Menu* | Toggle trainer UI between **Tiếng Việt** and **English** (saved in `agenta_trainer.ini`). |
| **F12** | Diagnostics / *Ghi chẩn đoán* | Writes runtime diagnostics to `agenta_trainer.log` and `agenta_trainer_selftest.json`. |

---

## 3. Save Backup, Logs & Troubleshooting

* **Save location:** `~/Library/Application Support/co.yakand.epic.agentaapuzzleindisguise/`
  Copy this folder before testing F8, puzzle/item actions, or chapter jumps if you want to restore your previous progression.
* **Trainer data & logs:** `~/Library/Application Support/co.yakand.epic.agentaapuzzleindisguise/AgentATrainer/` (`agenta_trainer.log`, `agenta_trainer.ini`, `agenta_trainer_ui.ini`, `agenta_trainer_cmd.txt`, `agenta_trainer_selftest.json`), overrideable via `AGENTA_TRAINER_DIR`.
* **Game log:** `~/Library/Logs/Yak _ Co/Agent A/Player.log`
* **Developer flags & automation:**
  * `AGENTA_MENU_AUTOOPEN=1` (or `trainer_menu_open.flag` in the trainer data dir) opens the menu on launch.
  * `AGENTA_TRAINER_SELFTEST=1` emits `agenta_trainer_selftest.json` automatically once booted.
  * `agenta_trainer_cmd.txt` accepts one command per line (`F1`..`F9`, `F11`, `F12`, `MENU=1`, `MENU=0`, `SPEED=2.5`, `INSTANT=1`, `ALL_ITEMS`, `CHAPTER=1..5`) and deletes the file after execution.

---

## 4. Architecture & Rebuild from Source

* **Proxy loader (`source/src/aa_trainer_mac.c`)**: Universal (`arm64` + `x86_64`) `GameAssembly.dylib` with `LC_REEXPORT_DYLIB @loader_path/GameAssembly.dylib.orig`. Resolves IL2CPP C API symbols dynamically via `dlopen`/`dlsym` and waits until Unity's Metal loop and `AppDelegate` are ready.
* **Game logic (`source/src/aa_game_mac.c`)**: Looks up all classes, methods, and fields by name at runtime and swaps `MethodInfo->methodPointer` (`slot[0]`) on `AppDelegate.Update(0)` so all game calls execute safely on Unity's main thread without code-page patching.
* **Metal + AppKit overlay (`source/src/aa_overlay_mac.mm`)**: Swizzles `MTLCommandBuffer` (`presentDrawable:` + `commit`) to inject a Dear ImGui Metal render pass (`MTLLoadActionLoad`), reading `texture.pixelFormat` dynamically, and swizzles `PlayerApplication sendEvent:` on the main thread.
* **Rebuild:**
  ```bash
  cd source
  python3 build.py                   # -> out/GameAssembly.dylib (Universal arm64 + x86_64)
  python3 tools/build_pack.py        # -> updates payload/, SHA256SUMS.txt, and packages/AgentA-Trainer-macOS-v1.zip
  ```

Credits: [Dear ImGui](https://github.com/ocornut/imgui) v1.91.9 (MIT). *Agent A: A Puzzle in Disguise* belongs to Yak & Co; this is an unofficial fan tool containing no game assets.
