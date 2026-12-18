# Turmoil — macOS Vietnamese Pack v1.0.0

Portable **macOS Universal (`arm64` + `x86_64`)** 100% full-game Vietnamese translation pack for **Turmoil** (`com.Gamious.Turmoil`, Gamious v3.2.15.1, Unity `2020.3.47f1` Mono).

> **Hướng dẫn nhanh (Tiếng Việt):**
> 1. **Đóng game hoàn toàn**, giải nén `Turmoil-Vietnamese-macOS-v1.zip`.
> 2. Nhấp đúp **`Install.command`** (hoặc chạy `./install.sh`) — tự động tìm `Turmoil.app` và sao lưu `UnityPlayer.dylib` thành `UnityPlayer.dylib.orig`.
> 3. Mở **Turmoil** — **Tiếng Việt** được kích hoạt sẵn, đồng thời xuất hiện thành nút thứ 16 (**`Tiếng Việt`**) ngay trong màn hình Chọn ngôn ngữ, hoặc bấm **`F10`** / **`Cmd+Shift+V`** bất kỳ lúc nào để chuyển nhanh Tiếng Việt ↔ English.
> 4. Gỡ cài đặt sạch sẽ: đóng game và chạy **`Uninstall.command`** (hoặc `./uninstall.sh`) — khôi phục nguyên bản `UnityPlayer.dylib` mà không chạm tới file save hay Trainer.

---

## What is translated (100% Coverage)

* **100% Full-Game Text (`2,011` entries / `17,614+` English words):**
  * All `2,008` non-empty keys from `LocalizationLanguage` `English` (menus, options, tutorials, Mayor's tips, newspaper/narrative dialogs, Saloon offers & minigames, Factory/Workshop/Bank/Stock Exchange upgrades, Credits, Multiplayer, Weekly Challenges, Oilympics, *The Heat Is On* DLC, and *Deeper Underground* DLC).
  * Plus all `3` hardcoded UI strings (`DepthReached` checkpoint/depth goal labels and `CreditsScreen` `QA & Game design`).
* **Native 16th `Tiếng Việt` Option in Language Settings:** Clones a symmetric 16th `ToggleButton` into the 4×4 `LanguageSettingsMenu.AllLanguages` grid and stores preference separately in `PlayerPrefs("TurmoilVI.Enabled")` so uninstalling never leaves a missing-language key behind.
* **Crisp Uniform-Weight Typography:** Replaces static 32-glyph Western fonts (`duality SDF`, `Rio Oro SDF`, `rancho SDF`, `barbaro SDF`, `LiberationSans SDF`, `OpenDyslexic3 SDF`) and legacy `Rio Oro` `UI.Text` tooltips with bundled **Spectral Regular & Bold** (SIL OFL 1.1, `2048×2048` `56pt` `SDFAA` dynamic `TMP_FontAsset`, pre-warmed `134/134` Vietnamese diacritics) while preserving CJK/Cyrillic language selector buttons intact and cleanly restoring originals on English switch.

---

## Installation & Uninstall

1. Close **Turmoil** completely.
2. Unzip `Turmoil-Vietnamese-macOS-v1.zip` anywhere, keeping `install.sh`, `Install.command`, `SHA256SUMS.txt`, and `payload/` together.
3. Double-click **`Install.command`** or run:
   ```bash
   ./install.sh
   # Or specify the install folder explicitly:
   ./install.sh "/Users/you/Games/TurmoilJIZtC"
   ```
   > If Gatekeeper warns on double-click: Right-click `Install.command` → **Open**, or run `xattr -dr com.apple.quarantine . && ./install.sh`.
4. Launch **Turmoil** through Epic Games Launcher. Press **`F10`** / **`Cmd+Shift+V`** anytime or select **`Tiếng Việt`** in Language Settings.
5. **Coexists cleanly with Trainer:** The Vietnamese pack proxies `UnityPlayer.dylib` and hooks Mono inside `libmonobdwgc-2.0.dylib.orig` (or `libmonobdwgc-2.0.dylib` when vanilla), while `Turmoil-Trainer-macOS-v1` proxies `libmonobdwgc-2.0.dylib`. Install or uninstall either in any order.
6. **Uninstall:** Close **Turmoil** and run **`Uninstall.command`** (or `./uninstall.sh`).

---

## Tested Build & Rebuild

* **Target build:** Gamious Epic Games StandaloneOSX (`3.2.15.1`, `UnityPlayer.dylib` SHA-256 `D2C797BBE958FA9AD56161A6BED729C3965603343719051B1D63A22A02992194`, `libmonobdwgc-2.0.dylib` SHA-256 `54DE88C4D0CA8BA53D851E367BC07F202DBED6AC4D7F855A4483FBB043681990`).
* **Verification notes:** Verified live on Apple Silicon (`arm64`) coexisting with `Turmoil-Trainer-macOS-v1` (`mono_runtime_invoke` + `mono_runtime_invoke_array` hooks installed on `libmonobdwgc-2.0.dylib.orig`, `2,011` TSV entries loaded in ~`1ms`, `Spectral-Regular` + `Spectral-Bold` dynamic `TMP_FontAsset`s built with `134/134` VI glyphs, `LanguageSettings` registered in `StartupScene` & `MainMenuScene`, 16th `Tiếng Việt` button cloned into `LanguageSettingsMenu.AllLanguages` (`btns=16`), `1,251` font swaps / `1,252` restores / `2` hardcoded UI fixes verified, `0` crashes, `0` non-EOS `Player.log` errors). Direct CLI launch without Epic Games Launcher exits at `~1.85s` via `EOSManager.Login()`, so interactive Town/Level/DLC screens require launching via Epic Games Launcher; `x86_64` slice is compiled Universal without local Rosetta 2 execution.
* **Logs:** `~/Library/Application Support/com.Gamious.Turmoil/TurmoilVietnamese/turmoil_vi.log`
* **Rebuild Universal dylib (`arm64` + `x86_64`):**
  ```bash
  cd source
  python3 build.py
  ```
*Core proxy/hook sources are licensed under **AGPL-3.0**. Bundled `Spectral` fonts use the **SIL Open Font License 1.1** (`OFL-Spectral.txt`), and third-party HDE retains its BSD license. **Turmoil** belongs to Gamious.*
