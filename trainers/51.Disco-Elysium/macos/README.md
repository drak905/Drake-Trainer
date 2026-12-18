# Disco Elysium: The Final Cut — macOS Trainer v1.0.1

Native **macOS Universal (`arm64` + `x86_64`)** in-game trainer for **Disco Elysium: The Final Cut** (ZA/UM, StandaloneOSX Epic Games Store build `1725997824`, Unity `2020.3.12f1`, IL2CPP, Metal). The interactive menu renders directly inside the game window via Dear ImGui (`v1.91.9`) on Metal, with hotkeys for every feature and full **Tiếng Việt / English** support.

> **Hướng dẫn nhanh (Tiếng Việt):**
> Giải nén -> **tắt game** -> nhấp đúp **`Install.command`** (hoặc chạy `./install.sh`) -> mở game -> bấm **F9** (hoặc **Cmd+Shift+M** / **Insert**) để mở menu trainer ngay trong game.
> * Menu mặc định hiển thị **Tiếng Việt** (bấm **F11** để đổi nhanh **Tiếng Việt ↔ English**).
> * Gỡ cài đặt sạch sẽ: đóng game và chạy **`Uninstall.command`** (hoặc `./uninstall.sh`) — khôi phục nguyên trạng `GameAssembly.dylib.orig` và không đụng tới save hay gói Việt hóa.

## What this game does NOT have (so it is NOT faked)

* **No Jump**: Disco Elysium is a dialogue-driven isometric CRPG with no jump action or vertical platforming. Unlimited jump does not exist in this game and is intentionally omitted rather than faked.

---

## 1. Installation / Cài đặt

1. **Close Disco Elysium completely.**
2. Download and unzip `DiscoElysium-Trainer-macOS-v1.zip` anywhere (keep `install.sh`, `Install.command`, `SHA256SUMS.txt`, and `payload/` together).
3. Double-click **`Install.command`**, or run in Terminal:
   ```bash
   ./install.sh
   # Optional explicit game path (accepts either folder or disco.app):
   ./install.sh "/Users/you/Games/DiscoElysium"
   ```
   > If macOS Gatekeeper warns on first double-click: Right-click `Install.command` → **Open**, or run `xattr -dr com.apple.quarantine . && ./install.sh`.
4. Launch **Disco Elysium** (from Epic Games Launcher or `disco.app`).
5. Press **`F9`** / **`Insert`** / **`Cmd+Shift+M`** anytime to open or close the in-game menu.

* **Non-destructive proxy**: Replaces `Contents/Frameworks/GameAssembly.dylib` with a Universal re-export proxy (`LC_REEXPORT_DYLIB @loader_path/GameAssembly.dylib.orig`) and preserves the original `GameAssembly.dylib` untouched as `GameAssembly.dylib.orig`.
* **Coexists with Vietnamese Pack**: The Trainer uses `GameAssembly.dylib` while the Vietnamese Language Pack uses `UnityPlayer.dylib`. Install or uninstall them in any order.

### Uninstall / Gỡ cài đặt

Close Disco Elysium and double-click **`Uninstall.command`** (or run `./uninstall.sh`). It restores the exact original `GameAssembly.dylib` from `GameAssembly.dylib.orig` and removes trainer config/log files without touching `SaveGames/` or the Vietnamese pack.

---

## 2. Features & Hotkeys / Tính năng & Phím tắt

Hotkeys trigger only when the **Disco Elysium** window is active. While the trainer menu is open, mouse and keyboard events inside the viewport are isolated to ImGui so clicking options does not walk Harry around accidentally.

> **MacBook Fn-key tip:** If your F1–F12 keys trigger macOS brightness/media actions, hold **`Fn + F9`** (or use **`Cmd+Shift+M`** without `Fn`).

| Key | Menu Entry (EN / VI) | Effect |
| :--- | :--- | :--- |
| **F1** | God Mode / *Bất tử (Sinh lực & Tinh thần)* | Toggle: blocks damage to Health (`Endurance`) & Morale (`Volition`) and auto-heals both via `CharacterManipulations`, `CharacterLuaFunctions`, and `Modifiable`. |
| **F2** | Add +100.00 Réal / *Thêm +100.00 Réal* | Press: adds `+100.00` Réal (`+10000` cents) via `PlayerCharacter.set_Money`. |
| **F3** | Unlimited Money & Healing Items / *Tiền & Thuốc vô hạn* | Toggle: keeps Réal >= `9,999.00`, keeps Health/Morale healing charges >= `9`, and prevents consuming healing charges or stackables. |
| **F4** | Add +5 Skill Points & +500 XP / *+5 Điểm KN & +500 XP* | Press: adds `+5` Skill Points and `+500` XP and invokes `PlayerCharacter.HandleLevelUp`. |
| **F5** | Character Move Speed x2 / *Tốc độ di chuyển x2* | Toggle + Slider (`1.0x`–`4.0x`): scales `CharacterNavigator.walkSpeed`, `runSpeed`, and `NavMeshAgent.speed`; restores exact baseline when turned OFF. |
| **F6** | Always Pass Skill Checks / *Luôn thành công Kiểm tra kỹ năng* | Toggle: forces `SunshineRoller.Roll` (`CheckForced.SUCCESS`, `die1=6`, `die2=6`) so active White/Red skill checks succeed. |
| **F7** | Show All Items & Interactables / *Hiện Vật phẩm & Điểm tương tác* | Toggle: activates `MouseOverHighlight.UpdateHighlights(true)` across the area and draws world-to-screen tags on containers, interactables, and orbs. |
| **F8** | Full Heal & Instant Finish Thoughts / *Hồi đầy & Xong Suy nghĩ* | Press: restores all Health/Morale (`HealAllEndurance`/`HealAllVolition`) and finishes any researching thoughts in `CharacterThoughts.cookingEffects`. |
| **F9 / Cmd+Shift+M / Insert** | Menu Toggle | Show / hide the in-game Trainer overlay menu. |
| **F10** | Game EN / VI *(Vietnamese Pack)* | Left unconsumed by the Trainer so the Vietnamese pack toggles game language seamlessly. |
| **F11** | Language / *Ngôn ngữ Menu* | Toggle Trainer UI between **Tiếng Việt** and **English** (saved in `disco_trainer.ini`). |
| **F12** | Diagnostics / *Ghi chẩn đoán* | Writes live hook statuses and telemetry to `disco_trainer.log` and `disco_trainer_selftest.json`. |

---

## 3. Save Backup & Troubleshooting / Sao lưu & Xử lý lỗi

* **Save location:** `~/Library/Application Support/com.zaumstudio.discoelysium/SaveGames/`
* **Trainer logs & config:** `~/Library/Application Support/com.zaumstudio.discoelysium/DiscoTrainer/` (`disco_trainer.log`, `disco_trainer.ini`, `disco_trainer_selftest.json`).
* **Build target tested:** StandaloneOSX Epic build `1725997824`, `GameAssembly.dylib` SHA-256 `EE082078D378859548ABA607B00788E7ADAA1467362478DA45D6E6384C71A2C2` (`arm64` native verified live on Apple Silicon; `x86_64` slice compiled/linked Universal without local Rosetta 2 execution).
* **Changelog (`v1.0.1`):** Fixed `EXC_BAD_INSTRUCTION (SIGILL)` crash in `SunshineRoller.WhiteCheck` caused by inline-hooking the dead 8-byte `SunshineRoller.PassiveCheck(1)` stub adjacent to `WhiteCheck`, added Mach-O `LC_FUNCTION_STARTS` + instruction-boundary guard to `de_hook_mac.c` (`arm64` & `x86_64`), and fixed `CharacterManipulations.DamageEndurance` (`System.String*` newspaper arg) and `Inventory.OnLoseStackable` / `OnLoseSpecialStackable` (`System.Boolean` return) signatures.

## 4. Rebuild from Source / Biên dịch lại từ mã nguồn

```bash
cd source
python3 build.py    # -> out/GameAssembly.dylib (Universal arm64 + x86_64)
```

*Engine & Licensing:* Core trainer/hook sources licensed under **AGPL-3.0**. Third-party Dear ImGui (`v1.91.9`, MIT) and HDE (`BSD`) retain their original licenses. *Disco Elysium* belongs to ZA/UM.
