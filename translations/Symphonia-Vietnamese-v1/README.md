# Symphonia - Vietnamese Language Pack (v1)

Adds **Tiếng Việt** (`Tiếng Việt`, slot `2`) to **Symphonia** (GOG build `V1.0` / `buildId 54533854502806685`, Unity `2019.1.8` Mono x64).
**No original game file is modified:** the pack runs as a BepInEx 5 plugin (`SymphoniaVietnamese.dll`) that injects Vietnamese into `LocalizationData`, replaces vanilla `BASKVILL` (missing 18 Vietnamese diacritics) at runtime with Windows **Palatino Linotype** serif typography, and swaps `UI_ControlsVI_XBox.png` cleanly on the Controls diagram.

> Tiếng Việt: xem phần "Hướng dẫn tiếng Việt" bên dưới.

## What you get

- A **3rd language (`Tiếng Việt`)** added to **Settings -> Language** (`HorizontalSelection`, auto-selected on first launch after install; configurable in `BepInEx\config\drake.symphonia.vietnamese.cfg`).
- All **52** `LocalizationData` XML keys translated (`vi.tsv`, `check_vi.py`: `0` errors), **5** `PlaceIndicationData` zone banners localized (`Trái Tim Symphonia`, `Dàn Nhạc Ánh Sáng`, `Ngôi Làng Say Ngủ`, `Cung Điện Ngủ Yên`, `Rìa Cõi Vương Quốc`), **5** `CollectibleCounterScreen` noble ranks localized (`Nghệ sĩ vĩ cầm tập sự` -> `Huyền thoại Symphonia`), `On`/`Off` option values localized (`Bật`/`Tắt`), and `ControllerScreen` bound to a custom `1920x1080` **`UI_ControlsVI_XBox.png`** diagram without triggering index-out-of-range errors.
- Dynamic OS serif font (`Palatino Linotype` -> `Times New Roman` -> `Cambria` -> `Segoe UI`, `0` missing Vietnamese characters) with text-overflow widening and top-banner scaling so no Vietnamese label clips or overlaps ornaments, restoring vanilla fonts cleanly when switching back to English or French.
- Coexists safely with **Symphonia-Trainer-v1** (shared BepInEx 5.4.23.3 core, install and uninstall in any order).

## Install

1. Close **Symphonia** (and GOG Galaxy if running).
2. Double-click **`Install.bat`**. It finds the game via the GOG registry (`2069516170`) or common folders across drives; if needed, drag the game folder containing `Symphonia.exe` onto the window or `Install.bat`.
3. Launch the game (`Symphonia.exe` or GOG Galaxy). Vietnamese activates automatically on first launch (can also be switched anytime under **Settings -> Language** / **Cài đặt -> Ngôn ngữ**).

**Uninstall:** close the game and double-click **`Uninstall.bat`**. It resets any saved Vietnamese language slot (`>= 2`) in Unity PlayerPrefs (`HKCU\Software\DefaultCompany\Symphonia`) back to English (`0`), removes the Vietnamese plugin, and removes the shared BepInEx core ONLY if no other plugin remains.

## Notes and limits

- Supports **GOG build `V1.0`** (`Symphonia.exe` & `Assembly-CSharp.dll` SHA-256 verified); other builds are refused safely with zero edits.
- Title logo artwork (`Symphonia`), scrolling `UI_CreditNames` score artwork, and team member personal names remain in original form; translation is machine-assisted.

## Credits

- Plugin & translation: Drake-Trainer project.
- Loader: **BepInEx 5.4.23.3** (LGPL-2.1) and **HarmonyX** (MIT), `LICENSE-BepInEx.txt`.

---

# Symphonia - Gói Việt Hóa Tiếng Việt (v1)

Thêm ngôn ngữ **Tiếng Việt** (`Tiếng Việt`, vị trí thứ 3) vào game **Symphonia** (bản GOG `V1.0` / `buildId 54533854502806685`, Unity `2019.1.8` Mono x64).
**Không sửa bất kỳ file gốc nào của game:** gói chạy dưới dạng plugin BepInEx 5 (`SymphoniaVietnamese.dll`) nạp bảng dịch 52 khóa vào `LocalizationData`, sử dụng font serif hệ thống **Palatino Linotype** đầy đủ dấu tiếng Việt cùng ảnh sơ đồ tay cầm **`UI_ControlsVI_XBox.png`** (`1920x1080`).

## Cài đặt

1. Tắt game **Symphonia** (và GOG Galaxy nếu đang chạy).
2. Bấm đúp **`Install.bat`**. Trình cài tự tìm thư mục game qua registry GOG (`2069516170`) hoặc các ổ đĩa; nếu không thấy, kéo thư mục chứa `Symphonia.exe` thả vào cửa sổ.
3. Mở game (`Symphonia.exe` hoặc qua GOG Galaxy). Lần đầu chạy game tự động chuyển sang **Tiếng Việt** (có thể đổi lại giữa Tiếng Anh / Tiếng Pháp / Tiếng Việt bất kỳ lúc nào trong **Cài đặt -> Ngôn ngữ**).

**Gỡ cài đặt:** tắt game rồi bấm đúp **`Uninstall.bat`**. Bộ gỡ tự đưa ngôn ngữ đã lưu trong registry về Tiếng Anh (`0`), xóa plugin Việt hóa và chỉ xóa lõi BepInEx nếu không còn plugin nào khác (dùng chung an toàn với gói **Symphonia-Trainer-v1**).
