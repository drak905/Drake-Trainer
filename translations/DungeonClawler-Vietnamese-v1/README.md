# Dungeon Clawler - Vietnamese Localization Pack v1.0.0

English first, Tiếng Việt bên dưới.

Full-game Vietnamese localization (**1,437 / 1,437 terms — 100% coverage**) for **Dungeon Clawler** (Epic Games Store build, Unity `6000.0.58f2`, Mono x64).
Injected cleanly at runtime into **I2 Localization (`L2Localization.dll`)** via BepInEx 5 + HarmonyX — **zero original game files are modified**. Uses bundled dynamic SDFAA **Noto Sans Regular & Bold** fallback fonts so every Vietnamese diacritic renders crisply.

## Install

1. Close **Dungeon Clawler** completely.
2. Double-click **`Install.bat`**. Auto-detects the Epic Games install location via official manifests and common folders (or drag the game folder onto `Install.bat`).
3. Launch the game via **Epic Games Launcher**. It switches to **Tiếng Việt (`vi`)** automatically, and you can also toggle between Tiếng Việt and other languages anytime under **Options → Language**.

**Uninstall:** close the game and double-click **`Uninstall.bat`**. Shares the `DungeonClawler_core_manifest.txt` loader manifest with **Dungeon Clawler Trainer**, so either pack can be installed or removed in any order without breaking the other.

## Highlights

- **1,437 / 1,437** terms translated (UI, menus, options, hotkeys, items, upgraded descriptions, claws, perks, lucky paws, pets, enemies, bosses, rooms, events, status effects, credits, tutorial).
- **100% placeholder & rich-text tag integrity** (`{[...]}`, `{0}`, `<color>`, `<sprite>`, `\n`).
- **Dynamic SDFAA Noto Sans Regular & Bold** fallback fonts survive every language switch in `PlatformSettings.ApplySettings()`.
- Appears cleanly as **`Tiếng Việt`** in the game's Options → Language chooser.
- Source included in `source\` (rebuild with `source\build.ps1`).

---

# Dungeon Clawler - Gói Việt hóa v1.0.0

Bản dịch Tiếng Việt **100% toàn bộ trò chơi (1.437 / 1.437 mục)** cho **Dungeon Clawler** (bản Epic Games Store, Unity `6000.0.58f2`, Mono x64).
Nạp trực tiếp lúc chạy vào **I2 Localization (`L2Localization.dll`)** qua BepInEx 5 + HarmonyX — **không chỉnh sửa bất kỳ tệp gốc nào của game**. Tích hợp sẵn bộ phông động SDFAA **Noto Sans Regular & Bold** giúp hiển thị đầy đủ, sắc nét mọi dấu tiếng Việt.

## Cài đặt

1. Đóng **Dungeon Clawler** hoàn toàn.
2. Nhấp đúp **`Install.bat`**. Tự tìm game qua manifest Epic Games Launcher và các thư mục phổ biến (hoặc kéo thư mục game thả vào `Install.bat`).
3. Mở game qua **Epic Games Launcher**. Game tự chuyển sang **Tiếng Việt (`vi`)**, và có thể đổi lại ngôn ngữ bất kỳ lúc nào trong **Cài đặt → Ngôn ngữ**.

**Gỡ cài đặt:** đóng game rồi nhấp đúp **`Uninstall.bat`**. Dùng chung manifest `DungeonClawler_core_manifest.txt` với **Dungeon Clawler Trainer**, có thể cài/gỡ hai gói theo mọi thứ tự.
