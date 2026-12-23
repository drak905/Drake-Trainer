# Beacon Pines - Vietnamese Localization Pack v1.0.0

English first, Tiếng Việt bên dưới.

Full-game Vietnamese localization (**7,103 unique story lines + 33 Charms + UI menus — 100% coverage**) for **Beacon Pines** (Epic Games Store build, Unity `2021.3.6f1`, Mono **x86**).
Injected cleanly at runtime via **BepInEx 5 x86 + HarmonyX** — **zero original game files are modified**. Uses Beacon Pines' **own built-in OpenSans & Merriweather fonts** (0/74 missing Vietnamese glyphs!) as dynamic SDFAA fallbacks so every Vietnamese diacritic renders crisply without needing any external TTF files.

## Install

1. Close **Beacon Pines** completely.
2. Double-click **`Install.bat`**. Auto-detects the Epic Games install location via official manifests and common folders (or drag the game folder onto `Install.bat`).
3. Launch the game via **Epic Games Launcher**. All story dialogue, chronicle book pages, turning-point choices, ambient bubbles, To-Do tasks, Charms, and menus appear in **Tiếng Việt** automatically.

**Uninstall:** close the game and double-click **`Uninstall.bat`**. Shares `BeaconPines_core_manifest.txt` with **Beacon Pines Trainer**, so either pack can be installed or removed in any order without breaking the other.

## Highlights

- **7,103 unique story lines** translated (Statement dialogue, Book pages, Turning-point choices, Bubble text, To-Do tasks).
- **33 Charms** localized cleanly while keeping internal IDs intact for Save Data & story scripts.
- **100% tag & variable integrity** (`<i>`, `</i>`, `<b>`, `<color>`, `<line>`, `<comma>`, `<align>`, `<size>`, `<smallcaps>`, `___`, `{var}`).
- **Dynamic SDFAA fallbacks** generated from the game's built-in `OpenSans-Regular`, `OpenSans-Bold`, and `Merriweather-Regular` fonts so `Caveat`, `Slabo27px`, `Limelight`, etc. render all 74 Vietnamese diacritics crisply.
- Source included in `source\` (rebuild with `source\build.ps1`).

---

# Beacon Pines - Gói Việt hóa v1.0.0

Bản dịch Tiếng Việt **100% toàn bộ trò chơi (7.103 câu thoại/trang sách + 33 Bùa + giao diện)** cho **Beacon Pines** (bản Epic Games Store, Unity `2021.3.6f1`, Mono **x86**).
Nạp trực tiếp lúc chạy qua **BepInEx 5 x86 + HarmonyX** — **không chỉnh sửa bất kỳ tệp gốc nào của game**. Tận dụng trực tiếp phông chữ có sẵn của game (**OpenSans & Merriweather**, đủ 100% 74/74 ký tự dấu tiếng Việt!) làm SDFAA fallback động giúp hiển thị sắc nét mọi dấu tiếng Việt mà không cần kèm tệp font ngoài.

## Cài đặt

1. Đóng **Beacon Pines** hoàn toàn.
2. Nhấp đúp **`Install.bat`**. Tự tìm game qua manifest Epic Games Launcher và các thư mục phổ biến (hoặc kéo thư mục game thả vào `Install.bat`).
3. Mở game qua **Epic Games Launcher**. Toàn bộ hội thoại, trang Biên Niên Sử, điểm ngoặt, bong bóng thoại, danh sách Việc cần làm, Bùa và menu hiển thị bằng **Tiếng Việt** tự động.

**Gỡ cài đặt:** đóng game rồi nhấp đúp **`Uninstall.bat`**. Dùng chung manifest `BeaconPines_core_manifest.txt` với **Beacon Pines Trainer**, có thể cài/gỡ hai gói theo mọi thứ tự.
