# Agent A: A Puzzle in Disguise — macOS Vietnamese Pack v1.0.0

Portable **macOS Universal (`arm64` + `x86_64`)** 100% full-game Vietnamese translation pack for **Agent A: A Puzzle in Disguise** (Yak & Co, Epic Games build `5.6.7.1443.mac`, Unity `6000.3.26f1` IL2CPP).

> **Hướng dẫn nhanh (Tiếng Việt):**
> 1. **Đóng game hoàn toàn**, giải nén `AgentA-Vietnamese-macOS-v1.zip`.
> 2. Nhấp đúp **`Install.command`** (hoặc chạy `./install.sh`) — tự động tìm thư mục `AgentA` và sao lưu `UnityPlayer.dylib` thành `UnityPlayer.dylib.orig`.
> 3. Mở game -> vào **Options → Language** chọn **`Tiếng Việt`**, hoặc bấm **`F10`** / **`Cmd+Shift+V`** bất kỳ lúc nào để chuyển nhanh giữa Tiếng Việt và Tiếng Anh.
> 4. Gỡ cài đặt sạch sẽ: đóng game và chạy **`Uninstall.command`** (hoặc `./uninstall.sh`) — khôi phục nguyên bản `UnityPlayer.dylib` mà không chạm tới save hay Trainer.

---

## What is translated (100% Coverage)

* **All UI, Menus, Chapters, Options & Controls:** `GlobalTextAppMain` (`15` pre-boot alerts) + `GlobalText` (`uiText`, `mission`, `missionNew`, `missionComplete`, `achievementTitle`, `achievementDesc`, `creditsTitles`, `creditsNames`, `inventoryName`, `inventoryCollectedAlert`, `inventorySelected`, `inventoryUsedCorrectly`, `inventoryUsedIncorrectlyDefault`, `inventoryUsedIncorrectlyCustomResponse`).
* **All Scenes, Cutscene Subtitles, Notes, Diaries, Dossiers & Puzzles:** `SceneText` (across `56` scene objects) + `SceneObjectText` (across `1,459` objects covering every room, interactive hotspot, cutscene voice subtitle, journal/lighthouse diary page, computer email, Spy Buy TV slogan, and secret note).
* **Puzzle-Safe Keywords:** Cat collar / computer puzzle tokens (`Onyx` / `ONYX` and `AZESUT`) are preserved verbatim so Chapter 2/5 computer puzzles remain 100% solvable.
* **Crisp Vietnamese Typography:** Replaces partial-diacritic `Oswald` / `Canaro-Book` / `Reckoner` / `Quicksand` / `Desyrel` / `goodfoot` / `Yellowtail` UI fonts with the embedded `Roboto-Regular` & `Roboto-Bold` (`134/134` Vietnamese glyphs) when Vietnamese is active (keeping `AmericanTypewriter`, which also has full `134/134` glyphs), and restores original fonts cleanly when switched back to English.

---

## Installation & Uninstall

1. Close **Agent A** completely.
2. Unzip `AgentA-Vietnamese-macOS-v1.zip` anywhere, keeping `install.sh`, `Install.command`, `SHA256SUMS.txt`, and `payload/` together.
3. Double-click **`Install.command`** or run:
   ```bash
   ./install.sh
   # Or specify the install path explicitly:
   ./install.sh "/Users/you/Games/AgentA"
   ```
   > If Gatekeeper warns on double-click: Right-click `Install.command` → **Open**, or run `xattr -dr com.apple.quarantine . && ./install.sh`.
4. Launch **Agent A** and select **`Tiếng Việt`** in `Options -> Language` (replaces the `Portuguese (Brazil)` slot natively so saves persist cleanly) or press **`F10`** / **`Cmd+Shift+V`** anytime.
5. **Coexists cleanly with Trainer:** The Vietnamese pack proxies `UnityPlayer.dylib`, while `AgentA-Trainer-macOS-v1` proxies `GameAssembly.dylib`. Install or uninstall either in any order.
6. **Uninstall:** Close **Agent A** and run **`Uninstall.command`** (or `./uninstall.sh`).

---

## Tested Build & Rebuild

* **Target build:** Yak & Co Epic Games StandaloneOSX (`5.6.7.1443.mac`, `UnityPlayer.dylib` SHA-256 `13F0235D3D740FEF63DD77BC008A19BF1CAC24C8846DD19F62953430CAC1A9DA`, `GameAssembly.dylib` SHA-256 `58E19704C50B3A2A8268DDF5D576D6C7984CE36CA56F331F7FA84E327A6DFCC5`).
* **Verification notes:** Verified live on Apple Silicon (`arm64`) coexisting with `AgentA-Trainer-macOS-v1` (`9/9` IL2CPP hooks installed, `1,932` unique TSV entries loaded in ~`1ms`, `1,113` `GlobalText` + `GlobalTextAppMain` strings patched live, `Roboto-Regular` / `Roboto-Bold` resolved and EN↔VI font swaps/restores verified, `0` crashes, `0` non-EOS `Player.log` errors). Note: direct CLI launch without Epic Games Launcher halts at `TitleLoginEpic`, so Chapter 1–5 `SceneText`/`SceneObjectText` and `OptionsScreen` flows were verified at asset-extraction and binary-method level; `x86_64` slice is compiled Universal without local Rosetta 2 execution.
* **Logs:** `~/Library/Application Support/co.yakand.epic.agentaapuzzleindisguise/AgentAVietnamese/agenta_vi.log`
* **Rebuild Universal dylib (`arm64` + `x86_64`):**
  ```bash
  cd source
  python3 build.py
  ```
*Core proxy/hook sources are licensed under **AGPL-3.0**. Third-party HDE (`BSD`) retains its original license. **Agent A: A Puzzle in Disguise** belongs to Yak & Co.*
