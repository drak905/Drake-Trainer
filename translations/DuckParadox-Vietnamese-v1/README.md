# Duck Paradox - Vietnamese Language Pack (v1)

Adds **Tiếng Việt** (`TIẾNG VIỆT`, slot `10`) to **Duck Paradox** (GOG build `1.0.0.2` / `buildId 57983711867172359`, Unity `2021.1.12f1` Mono x64).
**No original game file is modified:** the pack runs as a BepInEx 5 plugin (`DuckParadoxVietnamese.dll`) that injects Vietnamese into `LocalizationService` at startup and supplies a crisp Vietnamese TextMeshPro font (`BeVietnamPro-Bold.ttf`, SIL OFL 1.1).

> Tiếng Việt: xem phần "Hướng dẫn tiếng Việt" bên dưới.

## What you get

- An **11th language (`TIẾNG VIỆT`)** added to **Options -> Language** (auto-selected on first launch after install; configurable in `BepInEx\config\drake.duckparadox.vietnamese.cfg`).
- All **315** keys from `sharedassets0.assets` `LanguageDictionary` translated: menus, options, controls/tutorial prompts, Hub & upgrades, Survival mode, quotes, and credits UI, plus localized `"Sẵn sàng!"` Time Machine indicator.
- Runtime SDF font (`BeVietnamPro-Bold.ttf`, SIL OFL 1.1, 527 glyphs) covers every Vietnamese diacritic cleanly without touching game `.assets` bundles.
- Coexists safely with **DuckParadox-Trainer-v1** (shared BepInEx 5.4.23.3 core, install and uninstall in any order).

## Install

1. Close **Duck Paradox** (and GOG Galaxy if running).
2. Double-click **`Install.bat`**. It finds the game via the GOG registry (`1816031813`) or common folders across drives; if needed, drag the game folder containing `Duck Paradox.exe` onto the window or `Install.bat`.
3. Launch the game (`Duck Paradox.exe` or GOG Galaxy). Vietnamese activates automatically on first launch (can also be switched anytime under **Options -> Language** / **Tùy Chọn -> Ngôn Ngữ**).

**Uninstall:** close the game and double-click **`Uninstall.bat`**. It resets any saved Vietnamese language slot (`>= 10`) in Unity PlayerPrefs back to English (`0`), removes the Vietnamese plugin, and removes the shared BepInEx core ONLY if no other plugin remains.

## Notes and limits

- Supports **GOG build `1.0.0.2`** (`Duck Paradox.exe` & `Assembly-CSharp.dll` SHA-256 verified); other builds are refused safely with zero edits.
- Embedded artwork text (the `DUCK PARADOX` title graphic) and intentional proper names / puns (`Quark`, `Kronit`, boss titles, retro weapon puns) remain as original or naturally adapted.

## Credits

- Plugin & translation: Drake-Trainer project.
- Font: **Be Vietnam Pro Bold** (SIL Open Font License 1.1, `BeVietnamPro-OFL.txt`).
- Loader: **BepInEx 5.4.23.3** (LGPL-2.1) and **HarmonyX** (MIT), `LICENSE-BepInEx.txt`.

---

# Duck Paradox - Gói Việt Hóa Tiếng Việt (v1)

Thêm ngôn ngữ **Tiếng Việt** (`TIẾNG VIỆT`) vào game **Duck Paradox** (bản GOG `1.0.0.2` / `buildId 57983711867172359`, Unity `2021.1.12f1` Mono x64).
**Không sửa bất kỳ file gốc nào của game:** gói hoạt động dưới dạng plugin BepInEx 5 (`DuckParadoxVietnamese.dll`) nạp bảng dịch 315 khóa vào `LocalizationService` khi khởi động cùng font TextMeshPro **BeVietnamPro-Bold** đầy đủ dấu tiếng Việt.

## Cài đặt

1. Tắt game **Duck Paradox** (và GOG Galaxy nếu đang chạy).
2. Bấm đúp **`Install.bat`**. Trình cài tự tìm thư mục game qua registry GOG (`1816031813`) hoặc các ổ đĩa; nếu không thấy, kéo thư mục chứa `Duck Paradox.exe` thả vào cửa sổ.
3. Mở game (`Duck Paradox.exe` hoặc qua GOG Galaxy). Lần đầu chạy game tự động chuyển sang **TIẾNG VIỆT** (có thể đổi lại bất kỳ lúc nào trong **TÙY CHỌN -> NGÔN NGỮ**).

**Gỡ cài đặt:** tắt game rồi bấm đúp **`Uninstall.bat`**. Bộ gỡ tự đưa ngôn ngữ đã lưu trong registry về tiếng Anh (`0`), xóa plugin Việt hóa và chỉ xóa lõi BepInEx nếu không còn plugin nào khác (dùng chung an toàn với gói **DuckParadox-Trainer-v1**).
