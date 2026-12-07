# Symphonia - Offline Trainer v1 (GOG build)

English first, Tiếng Việt bên dưới.

In-game trainer menu with F-key toggles for **Symphonia** (GOG build `V1.0` / `buildId 54533854502806685`, Unity `2019.1.8`, Mono x64).
It is a BepInEx 5 plugin (`SymphoniaTrainer.dll`). **No original game file is modified.** The installer verifies `Symphonia.exe` and `Assembly-CSharp.dll` by SHA-256 and refuses any other game build.

## Install

1. Close **Symphonia** (and GOG Galaxy if you want clean tests).
2. Double-click **`Install.bat`**. It auto-detects the game via the GOG registry (`2069516170`) and common folders across fixed drives (`GOGGalaxy`, `GOG Galaxy\Games`, `GOG Games`, `Games`). If it cannot find it, drag the folder containing `Symphonia.exe` into the window (or drop it directly onto `Install.bat`).
3. Start the game (`Symphonia.exe` or GOG Galaxy). The trainer panel opens top-right (press **`F11`** or **`Insert`** to hide/show it).

**Uninstall:** close the game and double-click **`Uninstall.bat`**. It removes the trainer plugin and config, and removes the shared BepInEx core ONLY if no other BepInEx plugin remains and this pack installed it.

## Keys (single-player / offline only)

| Key | Feature |
|---|---|
| `F1` | **God Mode / Anti-Hazard**: blocks `Killzone.DeathPlayer` and `PlayerCharacter.Dead`, rescuing the player upward off lethal hazards |
| `F2` | **Add +25 Music Fragments**: adds `+25` to `CollectibleCombo.m_globalCounter` (cap `9999`) and refreshes combo timer |
| `F3` | **Unlimited Fragments & Combo**: maintains `m_globalCounter >= 200` and freezes the combo expiration timer |
| `F4` | **Unlimited Jump & Air Dash**: continuous mid-air jumps (`m_hasJump` + `Jump(false)`) and zero air-dash cooldown (`m_HasDashed = false`) |
| `F5` | **Move Speed Multiplier**: cycles `2.0x -> 3.0x -> 1.5x -> OFF (1.0x)` across ground/air max speed and acceleration (`PlayerSettings`), cleanly restored on OFF |
| `F6` | **Show Items & Secrets ESP**: marks active `Collectible`s, `FakeBloc` secrets (also fades hidden walls to `alpha=0.25`), `CheckPoint`s, and `TeleporterSettings` during active gameplay + bottom-left room/fragment status pill |
| `F7` | **Collect Room Fragments**: gathers all uncollected `Collectible` fragments in the active room |
| `F8` | **Free Fly / No-Clip Mode**: smoothly flies through walls/hazards in 2D (`WASD` / Arrow keys / controller stick, scaled by speed multiplier) |
| `F9` | **Warp to Next Zone**: cycles across the 4 `TeleporterSettings` destinations (`Button_PlayZone2` -> `Button_PlayZone3` -> `TriggerTeleporter_Room5_HUB` -> `Button_PlayZone1`) |
| `F10` | **Slow-Motion (0.5x)**: toggles `Time.timeScale = 0.5f` during unpaused gameplay while respecting `Pause` / `UnPause` |
| `F11` / `Insert` | **Hide / Show Menu**: collapses or reopens the draggable top-right trainer overlay |
| `F12` | **Menu Language (EN / VI)**: switches trainer UI between English and Tiếng Việt (saved in `BepInEx\config\drake.symphonia.trainer.cfg`) |

## Notes

- Tested exclusively on **GOG `V1.0`** (`buildId 54533854502806685`) offline single-player. Other builds are refused by the SHA-256 check.
- Diagnostics are logged to `BepInEx\LogOutput.log`.

## Shared BepInEx Core & Source

Installs only if missing: `winhttp.dll`, `doorstop_config.ini`, `.doorstop_version`, `BepInEx\core\` (BepInEx 5.4.23.3 x64 + HarmonyX, tracked in `Symphonia_core_manifest.txt`), plus `BepInEx\plugins\SymphoniaTrainer.dll` (tracked in `SymphoniaTrainer_install_manifest.txt`). Uses the same shared loader manifest as **Symphonia-Vietnamese-v1**, so both packs install and uninstall cleanly in any order.

Source code is included in `source\` (rebuild with `source\build.ps1 -Game "<game folder>"` using VS 2022 Roslyn `csc.exe`). File hashes: `SHA256SUMS.txt`.

---

# Symphonia - Trainer Offline v1 (bản GOG)

Menu trainer ngay trong game cho **Symphonia** (bản GOG `V1.0` / `buildId 54533854502806685`, Unity `2019.1.8`, Mono x64), bật/tắt từng tính năng bằng phím F.
Đây là plugin BepInEx 5 (`SymphoniaTrainer.dll`). **Không chỉnh sửa bất kỳ file gốc nào của game.** Bộ cài kiểm tra SHA-256 của `Symphonia.exe` và `Assembly-CSharp.dll` và sẽ từ chối bản game khác.

## Cài đặt

1. Đóng **Symphonia** (và tắt GOG Galaxy nếu muốn test sạch).
2. Bấm đúp **`Install.bat`**. Trình cài tự tìm game qua registry GOG (`2069516170`) và các thư mục phổ biến trên ổ đĩa (`GOGGalaxy`, `GOG Galaxy\Games`, `GOG Games`, `Games`). Nếu không tự thấy, kéo thư mục chứa `Symphonia.exe` thả vào cửa sổ (hoặc thả trực tiếp lên `Install.bat`).
3. Vào game (`Symphonia.exe` hoặc qua GOG Galaxy). Menu trainer hiện ở góc trên bên phải (nhấn **`F11`** hoặc **`Insert`** để ẩn/hiện).

**Gỡ cài đặt:** tắt game rồi bấm đúp **`Uninstall.bat`**. Chỉ xóa trainer và file cấu hình; lõi BepInEx dùng chung chỉ bị xóa khi không còn plugin nào khác và chính gói này đã cài nó.

## Bảng phím tắt (chỉ dùng chơi đơn offline)

| Phím | Chức năng |
|---|---|
| `F1` | **Bất tử / Chống bẫy**: chặn `Killzone.DeathPlayer` và `PlayerCharacter.Dead`, tự đẩy nhân vật bật lên khi chạm bẫy/vực |
| `F2` | **Cộng +25 Mảnh Nhạc**: cộng `+25` vào `CollectibleCombo.m_globalCounter` (tối đa `9999`) và làm mới combo |
| `F3` | **Mảnh Nhạc & Combo Vô Hạn**: giữ tổng mảnh `>= 200` và đóng băng bộ đếm thời gian combo |
| `F4` | **Nhảy & Lướt Vô Hạn**: nhảy liên tục trên không và không giới hạn lướt (`m_HasDashed = false`) |
| `F5` | **Tăng Tốc Độ Di Chuyển**: xoay vòng `2.0x -> 3.0x -> 1.5x -> TẮT (1.0x)` (tự phục hồi thông số gốc khi tắt) |
| `F6` | **Hiện Vật Phẩm & Bí Mật (ESP)**: đánh dấu Mảnh Nhạc, tường bí mật `FakeBloc` (làm mờ `alpha=0.25`), Điểm Lưu và Cổng dịch chuyển + thanh trạng thái góc dưới trái |
| `F7` | **Gom Mảnh Trong Phòng**: thu thập toàn bộ `Collectible` chưa nhặt trong phòng hiện tại |
| `F8` | **Bay Tự Do (No-Clip)**: bay xuyên tường theo `WASD` / Phím mũi tên / cần analog ở tốc độ mượt |
| `F9` | **Dịch Chuyển Khu Vực**: xoay vòng 4 điểm dịch chuyển giữa các màn chơi (`Zone 2 -> Zone 3 -> HUB -> Zone 1`) |
| `F10` | **Làm Chậm (0.5x)**: bật/tắt chuyển động chậm `Time.timeScale = 0.5f` khi đang chơi (giữ nguyên pause gốc) |
| `F11` / `Insert` | **Ẩn / Hiện Menu**: thu gọn hoặc mở lại menu trainer |
| `F12` | **Ngôn Ngữ Menu (EN / VI)**: chuyển đổi giao diện trainer giữa Tiếng Anh và Tiếng Việt |

## Lưu ý

- Chỉ hỗ trợ **bản GOG `V1.0`** (`buildId 54533854502806685`) chơi đơn offline. Mã nguồn nằm trong `source\` (biên dịch lại bằng `source\build.ps1 -Game "<thư mục game>"`). Bảng mã băm file: `SHA256SUMS.txt`.
- Dùng chung lõi BepInEx với gói **Symphonia-Vietnamese-v1**, có thể cài và gỡ theo bất kỳ thứ tự nào.
