# Turmoil — macOS Trainer v1.0 (in-game Metal menu)

A native **macOS Universal (`arm64` + `x86_64`)** trainer for **Turmoil** (Gamious, Epic Games Store `com.Gamious.Turmoil`, `v3.2.15.1`, Unity `2020.3.47f1` Mono, Metal). The interactive menu renders directly inside the game window via Dear ImGui (`v1.91.9`) on Metal, with **Tiếng Việt** (default) and **English** support.

> **Hướng dẫn nhanh (Tiếng Việt):**
> Giải nén -> **tắt game** -> nhấp đúp **`Install.command`** (hoặc chạy `./install.sh`) -> mở game -> bấm **F9** (hoặc **Cmd+Shift+M** / **Insert**) để mở menu trainer ngay trong game.
> * Menu mặc định hiển thị **Tiếng Việt** (bấm **F11** để chuyển **Tiếng Việt ↔ English**).
> * Phím **F10** được chừa trống cho gói Việt hóa macOS (`UnityPlayer.dylib`) đi kèm.
> * Gỡ cài đặt sạch sẽ: đóng game và chạy **`Uninstall.command`** (hoặc `./uninstall.sh`) — khôi phục nguyên trạng `libmonobdwgc-2.0.dylib.orig` và không đụng tới file save hay `UnityPlayer.dylib`.

Tested on Epic Games Store macOS build `v3.2.15.1`, vanilla `libmonobdwgc-2.0.dylib` SHA-256 `54DE88C4D0CA8BA53D851E367BC07F202DBED6AC4D7F855A4483FBB043681990` (`6,624,432` bytes, Universal `x86_64` + `arm64`; `arm64` verified live on Apple Silicon, `x86_64` slice compiled/linked Universal). Single-player only; `EOSManager` is never modified or bypassed (direct CLI launches without Epic Launcher exit cleanly at ~1.85s via `EOSManager.Login()` after loading `StartupScene` and `MainMenuScene`).

---

## What this game does NOT have (so it is NOT faked)

Turmoil is a 2D oil drilling & resource management simulation. The following concepts **do not exist in this game** and are intentionally omitted rather than faked:

* **No Player HP** — there is no player health bar or combat damage.
* **No Jump** — there is no character jump or platformer locomotion.

Instead, the trainer drives the real game systems (`Turmoil.dll` + `Assembly-CSharp.dll`): spillage & refinery overheat protection, timer freeze (`ExtraTime`), level & town money, free purchases & unit caps, town upgrades/artifacts/stocks, unit/drill & game speed, underground resource ESP, market prices, and fog uncover / max unit tiers.

---

## 1. Install / Cài đặt

1. **Close Turmoil completely.**
2. Unzip `Turmoil-Trainer-macOS-v1.zip` anywhere (keep `install.sh`, `Install.command`, `SHA256SUMS.txt`, and `payload/` together).
3. Double-click **`Install.command`**, or run in Terminal:
   ```bash
   ./install.sh
   # Optional explicit game path:
   ./install.sh "/Users/you/Games/TurmoilJIZtC/Turmoil.app"
   ```
   > If macOS Gatekeeper blocks `Install.command` on first double-click: Right-click → **Open**, or run `xattr -dr com.apple.quarantine . && ./install.sh`.
4. Launch **Turmoil** (from Epic Games Launcher as usual).
5. Press **`F9`** / **`Insert`** / **`Cmd+Shift+M`** to show or hide the in-game menu.

* **Non-destructive proxy:** Replaces `Contents/Frameworks/libmonobdwgc-2.0.dylib` with a Universal re-export proxy (`LC_REEXPORT_DYLIB @loader_path/libmonobdwgc-2.0.dylib.orig` + exported `mono_runtime_invoke` wrapper); the original file is preserved untouched as `libmonobdwgc-2.0.dylib.orig`.
* **Coexists with Vietnamese Pack:** The Trainer proxies `libmonobdwgc-2.0.dylib` while the Phase 2 Vietnamese Language Pack uses `UnityPlayer.dylib`, and `F10` is left unconsumed by the Trainer.

### Uninstall / Gỡ cài đặt

Close **Turmoil** and double-click **`Uninstall.command`** (or run `./uninstall.sh`). It restores `libmonobdwgc-2.0.dylib.orig` -> `libmonobdwgc-2.0.dylib` and removes trainer config/log files without touching your saves or `UnityPlayer.dylib`.

---

## 2. Features & Hotkeys / Tính năng & Phím tắt

Hotkeys react only while the **Turmoil** window is active. While the menu is open, mouse and keyboard input inside the game viewport goes to ImGui (so clicking menu controls does not click-through into pipes or town buildings).

> **MacBook Fn-key tip:** If macOS uses F1–F12 for media/brightness keys, hold **`Fn + F9`** (or use **`Cmd+Shift+M`** anytime without `Fn`).

| Key | Menu Entry (EN / VI) | Effect |
| :--- | :--- | :--- |
| **F1** | God Mode / *Bất tử (Chống tràn, Dừng giờ, Chống quá nhiệt)* | Toggle: disables rig spillage (`RigSpillageChance = 0`, `RigTimer = 30000`), zeroes spillage fines, freezes level end timer via `LevelData.ExtraTime`, prevents refinery overheat/explosion/leaks, grants full `HeatResistance`, and zeroes `RockDrillingCost` / `DrillWaterConsumption` (restorable). |
| **F2** | Add Money +$50,000 / *Cộng +$50,000* | Action: adds `$50,000` to active `Level` (`Level.CheatMoney`) and/or Town `CampaignData.ActivePlayer.Money` and refreshes Town UI. |
| **F3** | Unlimited Money, Free Shop & Unlimited Units / *Tiền vô hạn, Mua $0 & Kho vô hạn* | Toggle: keeps Money >= `$500,000`, Diamonds/Dynamite/OwnedRigs >= `99`, Debt/LoanUnits = `0`, `WagonHerd = 99`, and all Level & Town upgrade/unit prices = `$0` (restorable). |
| **F4** | Unlock Upgrades, Artifacts & 51% Stocks / *Mở Nâng cấp, Cổ vật & 51% Cổ phần* | Action (+ individual menu buttons): unlocks all `Campaign.Upgrades` in `ActivePlayer.OwnedUpgrades`, grants all Artifacts (`MainStreet.CheatArtifacts`), and sets `ActivePlayer.Stocks >= 51`. |
| **F5** | Unit & Drill Speed x2 / *Tốc độ xe & mũi khoan x2* | Toggle + Slider (`1.0x`–`4.0x`): scales Wagons, Dowsers, Moles, Pipe Drilling, Oil/Gas/Water Pumping, and Refinery Speed on `LevelConfig` from cached baseline (restores `1.0x` when OFF). *(Plus menu toggle + slider **Game Speed / Tốc độ game `1.0x`–`5.0x`** controlling `Time.timeScale` & `Time.fixedDeltaTime`, pause-safe.)* |
| **F6** | Show All Underground Resources & Magma ESP / *Hiện toàn bộ tài nguyên ngầm ESP* | Toggle: hides `GroundForegroundScript` fog, activates `Level.CheatShowGround()`, and projects live ESP labels for Oil, Gas, Water, Diamonds, Artifacts, Deep Gems & Magma (`TurmoilHelper.ToWorldPosition` → `levelCamera.WorldToScreenPoint`). |
| **F7** | High Oil & Petrol Market Prices ($2.50+) / *Giá dầu & xăng cao ($2.50+)* | Toggle: boosts `OilPriceIncrement` & `PetrolPriceIncrement` on both companies to `$2.50+` (restorable). |
| **F8** | Uncover All Fog & Max Unit Tiers/Capacities / *Mở sương mù & Tối đa cấp/sức chứa* | Action: calls `Ground.UncoverRange` across the map and maxes `WagonTier`, `Elbow.HasDrill` / `SpeedTier`, `Pipe.Tier`, `Silo.Tier`, and Rig/Silo/Wagon capacities. |
| **F9 / Cmd+Shift+M / Insert** | Menu Toggle | Show / hide the in-game ImGui overlay menu. |
| **F10** | *(Reserved for Vietnamese Pack)* | Intentionally left unconsumed for the Phase 2 Vietnamese Language Pack. |
| **F11** | Language / *Ngôn ngữ Menu* | Toggle trainer UI between **Tiếng Việt** and **English** (saved in `turmoil_trainer.ini`). |
| **F12** | Diagnostics / *Ghi chẩn đoán* | Writes runtime diagnostics to `turmoil_trainer.log` and `turmoil_trainer_selftest.json`. |

---

## 3. Save Backup, Logs & Troubleshooting

* **Save location:** `~/Library/Application Support/com.Gamious.Turmoil/`
  Back up this folder before using F4 town unlocks on an important campaign save.
* **Trainer data & logs:** `~/Library/Application Support/com.Gamious.Turmoil/TurmoilTrainer/` (`turmoil_trainer.log`, `turmoil_trainer.ini`, `turmoil_trainer_ui.ini`, `turmoil_trainer_cmd.txt`, `turmoil_trainer_selftest.json`), overrideable via `TURMOIL_TRAINER_DIR`.
* **Game log:** `~/Library/Logs/Gamious/Turmoil/Player.log`
* **Developer flags & automation:**
  * `TURMOIL_MENU_AUTOOPEN=1` (or `trainer_menu_open.flag` in the trainer data dir) opens the menu on launch.
  * `TURMOIL_TRAINER_SELFTEST=1` emits `turmoil_trainer_selftest.json` automatically once booted.
  * `turmoil_trainer_cmd.txt` accepts one command per line (`F1`..`F9`, `F11`, `F12`, `MENU=1`, `MENU=0`, `SPEED=2.5`, `UNIT_SPEED=2.5`, `GOD=1/0`, `UNLIM=1/0`, `ESP=1/0`, `PRICES=1/0`, `GAME_SPEED=1/0`) and deletes the file after execution.

---

## 4. Architecture & Rebuild from Source

* **Proxy loader (`source/src/tm_trainer_mac.c`)**: Universal (`arm64` + `x86_64`) `libmonobdwgc-2.0.dylib` with `LC_REEXPORT_DYLIB @loader_path/libmonobdwgc-2.0.dylib.orig` and an exported `mono_runtime_invoke` wrapper (`orig_mono_runtime_invoke` forwarded directly with `__thread int t_in_trainer` re-entrancy guard).
* **Game logic (`source/src/tm_game_mac.c`)**: Resolves all Mono classes, fields, and methods by name at runtime from `Assembly-CSharp`, `Turmoil`, `UnityEngine.CoreModule`, and `mscorlib`, intercepting `StartupScreen.Awake`, `GameUpdateManager.Update`, `MainStreet.Update`, `LevelScript.Update`, and `LevelScript.FixedUpdate` on Unity's main thread.
* **Metal + AppKit overlay (`source/src/tm_overlay_mac.mm`)**: Swizzles `CAMetalLayer nextDrawable` plus `MTLCommandBuffer` (`presentDrawable*`, `addScheduledHandler:`, `renderCommandEncoderWithDescriptor:`, `blitCommandEncoder`, and `commit`) and `MTLBlitCommandEncoder copyFromTexture:...` so ImGui renders cleanly onto the swapchain `CAMetalDrawable` across both initial `presentDrawable:` frames and `CVDisplayLink` `addScheduledHandler:` frames (both `framebufferOnly=YES` shader-blit and `NO` blit-copy paths, with early-frame `DrawableProxy` fallback before the first swapchain present), reading `texture.pixelFormat` dynamically, and swizzles `PlayerApplication sendEvent:` on the main thread.
* **Rebuild:**
  ```bash
  cd source
  python3 build.py                   # -> out/libmonobdwgc-2.0.dylib (Universal arm64 + x86_64)
  python3 tools/build_pack.py        # -> updates payload/, SHA256SUMS.txt, and packages/Turmoil-Trainer-macOS-v1.zip
  ```

Credits: [Dear ImGui](https://github.com/ocornut/imgui) v1.91.9 (MIT). *Turmoil* belongs to Gamious; this is an unofficial fan tool containing no game assets.
