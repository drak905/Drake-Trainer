# Duck Paradox - Offline Trainer v1 (GOG build)

English first, Tiếng Việt bên dưới.

In-game trainer menu with F-key toggles for **Duck Paradox** (GOG build `1.0.0.2` / `buildId 57983711867172359`, Unity `2021.1.12f1`, Mono x64).
It is a BepInEx 5 plugin (`DuckParadoxTrainer.dll`). **No original game file is modified.** The installer checks `Duck Paradox.exe` and `Assembly-CSharp.dll` by SHA-256 and refuses any other game build.

## Install

1. Close **Duck Paradox** (and GOG Galaxy if you want clean save tests).
2. Double-click **`Install.bat`**. It auto-detects the game via GOG registry (`1816031813`) and common folders across fixed drives (`GOGGalaxy`, `GOG Galaxy\Games`, `GOG Games`, `Games`). If it cannot find it, drag the folder containing `Duck Paradox.exe` into the window (or drop it directly onto `Install.bat`).
3. Start the game (`Duck Paradox.exe` or GOG Galaxy). The trainer panel opens on the right side (`y=200`, below the top-right HUD; press **`F11`** or **`Insert`** to hide/show it).

**Uninstall:** close the game and double-click **`Uninstall.bat`**. It removes the trainer plugin and config, and removes the shared BepInEx core ONLY if no other BepInEx plugin remains and this pack installed it.

## Keys (single-player / offline only)

| Key | Feature |
|---|---|
| `F1` | **God Mode (No Damage)**: blocks `Player.TakeDamage`, `Player.die`, and `OxygenComponent.LoseOxygen` |
| `F2` | **Add +10k Pts / +5 Lives**: adds `+10,000` Survival points, `+5` lives (cap `99`), tops up fuel, and adds `+50` Time Machine charge |
| `F3` | **Unlimited Fuel / Lives / Pts**: keeps fuel full (`ConsumeFuel` blocked), lives `>= 9`, Survival score `>= 99,999`, shield active, GigaLaser/Explosive charges `>= 9`, zero Pocket Duckinator cooldown |
| `F4` | **Unlimited Jump & Air Dash**: infinite mid-air jumps and full dash / `RiftSlash` charges without altering saved upgrades |
| `F5` | **Move Speed Multiplier**: cycles `2.0x -> 3.0x -> 1.5x -> OFF (1.0x)` for both walking and duck forms |
| `F6` | **Show Items & Secrets ESP**: highlights pickups, shields, KronoBits, ducks/ducklings, `TimeMachine`, portals, `SecretPathBlock`, and fades `HideTilemap` secret walls (`alpha=0.22`) |
| `F7` | **One-Hit Kill Enemies/Boss**: deals `999,999` damage on hit (`Enemy.TakeDamage` / `BossHealth.ApplyDamage`; verified live on `BossHealth`, regular `Enemy` hook checked by inspection) |
| `F8` | **Full Heal, Shield & Fuel**: restores lives (minimum `3`), re-activates shield, refills fuel and oxygen |
| `F9` | **Charge Time Machine**: triggers `TimeMachine.ChargeTimeMachine()` immediately so you can leave the stage |
| `F10` | **Kill All Enemies / Boss**: damages active non-duck enemies and bosses in the loaded level |
| `F11` / `Insert` | **Hide / Show Menu**: collapses or reopens the draggable top-right trainer overlay |
| `F12` | **Menu Language (EN / VI)**: switches trainer labels between English and Tiếng Việt (saved in `BepInEx\config\drake.duckparadox.trainer.cfg`) |

## Notes

- Tested exclusively on **GOG `1.0.0.2`** offline single-player (`LeaderboardsService` in this build is an empty offline stub; no DRM or online service exists or is altered). Steam/Epic builds are rejected by the SHA-256 check.
- `F2` Survival points and `F8` lives can update your active run/save state (`%USERPROFILE%\AppData\LocalLow\Magic Games\Duck Paradox` and `HKCU\Software\Magic Games\Duck Paradox`). Back up first if desired.
- Diagnostics are logged to `BepInEx\LogOutput.log`.

## Shared BepInEx Core & Source

Installs only if missing: `winhttp.dll`, `doorstop_config.ini`, `.doorstop_version`, `BepInEx\core\` (BepInEx 5.4.23.3 x64 + HarmonyX, tracked in `DuckParadox_core_manifest.txt`), plus `BepInEx\plugins\DuckParadoxTrainer.dll` (tracked in `DuckParadoxTrainer_install_manifest.txt`). Uses the same shared loader manifest as **DuckParadox-Vietnamese-v1**, so both packs can be installed and uninstalled in any order.

Source code is included in `source\` (rebuild with `source\build.ps1 -Game "<game folder>"` using VS Build Tools Roslyn `csc.exe`). File hashes: `SHA256SUMS.txt`.

---

# Duck Paradox - Trainer Offline v1 (bản GOG)

Menu trainer ngay trong game cho **Duck Paradox** (bản GOG `1.0.0.2` / `buildId 57983711867172359`, Unity `2021.1.12f1`, Mono x64), bật/tắt từng tính năng bằng phím F.
Đây là plugin BepInEx 5 (`DuckParadoxTrainer.dll`). **Không chỉnh sửa bất kỳ file gốc nào của game.** Bộ cài kiểm tra SHA-256 của `Duck Paradox.exe` và `Assembly-CSharp.dll` và sẽ từ chối bản game khác.

## Cài đặt

1. Đóng **Duck Paradox** (và tắt GOG Galaxy nếu muốn test save sạch).
2. Bấm đúp **`Install.bat`**. Trình cài tự tìm game qua registry GOG (`1816031813`) và các thư mục phổ biến trên ổ đĩa (`GOGGalaxy`, `GOG Galaxy\Games`, `GOG Games`, `Games`). Nếu không tự thấy, kéo thư mục chứa `Duck Paradox.exe` thả vào cửa sổ (hoặc thả trực tiếp lên `Install.bat`).
3. Vào game (`Duck Paradox.exe` hoặc GOG Galaxy). Menu trainer hiện bên phải màn hình (nhấn **`F11`** hoặc **`Insert`** để ẩn/hiện).

**Gỡ cài đặt:** tắt game rồi bấm đúp **`Uninstall.bat`**. Chỉ xóa trainer và file cấu hình; lõi BepInEx dùng chung chỉ bị xóa khi không còn plugin nào khác và chính gói này đã cài nó.

## Bảng phím tắt (chỉ dùng chơi đơn offline)

| Phím | Chức năng |
|---|---|
| `F1` | **Bất tử (Chặn sát thương)**: chặn `Player.TakeDamage`, `Player.die`, và `OxygenComponent.LoseOxygen` |
| `F2` | **Cộng +10k Điểm / +5 Mạng**: cộng `+10.000` điểm Survival, `+5` mạng (tối đa `99`), đầy nhiên liệu và `+50` năng lượng Cỗ Máy Thời Gian |
| `F3` | **Nhiên liệu, Mạng & Điểm Vô Hạn**: giữ đầy năng lượng, mạng `>= 9`, điểm Survival `>= 99.999`, khiên luôn bật, đạn GigaLaser/Explosive `>= 9`, bỏ hồi chiêu Pocket Duckinator |
| `F4` | **Nhảy & Lướt Vô Hạn**: nhảy trên không và lướt / `RiftSlash` liên tục không cần mở nâng cấp trong save |
| `F5` | **Tăng Tốc Độ Di Chuyển**: xoay vòng `2.0x -> 3.0x -> 1.5x -> TẮT (1.0x)` cho cả dạng người và vịt |
| `F6` | **Hiện Vật Phẩm & Bí Mật (ESP)**: đánh dấu vật phẩm, khiên, KronoBit, vịt/vịt con, `TimeMachine`, cổng qua màn, tường ẩn `SecretPathBlock` và làm mờ `HideTilemap` (`alpha=0.22`) |
| `F7` | **Đánh 1 Phát Chết Quái & Trùm**: gây `999.999` sát thương mỗi đòn (`BossHealth` đã xác minh trực tiếp trong màn boss; `Enemy` thường được kiểm tra qua hook C#) |
| `F8` | **Hồi Đầy Máu, Khiên & Nhiên Liệu**: hồi mạng (tối thiểu `3`), bật lại khiên, nạp đầy nhiên liệu & oxy |
| `F9` | **Sạc Đầy Cỗ Máy Thời Gian**: kích hoạt `ChargeTimeMachine()` ngay lập tức để hoàn thành màn |
| `F10` | **Diệt Mọi Quái & Trùm**: tiêu diệt toàn bộ quái thường và gây sát thương lớn lên boss trong màn |
| `F11` / `Insert` | **Ẩn / Hiện Menu**: thu gọn hoặc mở lại menu trainer |
| `F12` | **Ngôn Ngữ Menu (EN / VI)**: chuyển đổi giao diện trainer giữa Tiếng Anh và Tiếng Việt |

## Lưu ý

- Chỉ hỗ trợ **bản GOG `1.0.0.2`** chơi đơn offline. Mã nguồn nằm trong `source\` (biên dịch lại bằng `source\build.ps1 -Game "<thư mục game>"`). Bảng mã băm file: `SHA256SUMS.txt`.
- Dùng chung lõi BepInEx với gói **DuckParadox-Vietnamese-v1**, có thể cài và gỡ theo bất kỳ thứ tự nào.
