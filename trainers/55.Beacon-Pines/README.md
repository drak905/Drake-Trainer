# Beacon Pines - Offline Trainer v1 (Epic Games build)

English first, Tiếng Việt bên dưới.

In-game **uGUI** trainer menu with F-key toggles for **Beacon Pines** (Epic Games Store build, Unity `2021.3.6f1`, Mono **x86**, `Hiding Spot`).
It is a **BepInEx 5 x86 + HarmonyX** plugin (`BeaconPinesTrainer.dll`). **No original game file is modified.** The installer verifies `Beacon Pines.exe` and `Assembly-CSharp.dll` by SHA-256 and refuses any other game build.

## Install

1. Close **Beacon Pines** completely.
2. Double-click **`Install.bat`**. It auto-detects the game via Epic Games Launcher manifests (`C:\ProgramData\Epic\EpicGamesLauncher\Data\Manifests\*.item`) and common folders across fixed drives (`EpicGames`, `Epic Games`, `Games`). If it cannot find it, drag the folder containing `Beacon Pines.exe` into the window (or drop it directly onto `Install.bat`).
3. Start the game normally through **Epic Games Launcher**. The trainer panel opens top-right (press **`F11`** or **`Insert`** to hide/show it, drag the header bar to move it).

**Uninstall:** close the game and double-click **`Uninstall.bat`**. It removes the trainer plugin and config, and removes the shared BepInEx x86 core **only** if no other BepInEx plugin remains and this pack installed it.

## Keys (single-player / offline only)

| Key | Feature |
|---|---|
| `F1` | **God Mode / Hazard Shield** *(ON by default)*: blocks `ElectricFence.OnTriggerEnter`, `OnCollisionEnter`, and `Electricutable.Electricute` so hazards never shock or deactivate actors |
| `F2` | **Unlock All Charms (+32)**: calls `ManyWorlds.AddCard()` for every official Charm (`Resources.LoadAll<CardInfo>("charms")`) so CardGrid, Turning Points, and Save Data update cleanly |
| `F3` | **Unlimited Jump (Space)**: forces `Character.get_jumping()` to `false` and clears `jumpWaiter`, letting Luka jump endlessly with zero cooldown during free roam |
| `F4` | **Infinite Charms & All Choices**: skips `ManyWorlds.RemoveCard` / `ClearCards` and returns `true` from `ManyWorlds.HasCard` (safely guarded so `AddCardNode` discovery popups still play normally) |
| `F5` | **Move Speed Multiplier**: cycles `2.0x -> 3.0x -> 1.5x -> OFF (1.0x)` by scaling `Character.get_defaultVelocity()` |
| `F6` | **Show All Items & Map ESP**: displays world-to-screen labels for every `StoryTrigger` (with completion status color), `NavigationTrigger` (scene exit destination), `Carriable` item, `ElectricFence` hazard, and NPC `Actor`, plus forces `StoryTrigger.get_shouldHint()` to `true` |
| `F7` | **Instant Fishing**: sets `timeTillBite = 0` while waiting and `reelAmount = 0` while reeling so the line never snaps |
| `F8` | **Camera Zoom Out**: cycles `1.35x -> 1.75x -> 1.00x` orthographic camera size to reveal the whole map |
| `F9` | **Unlock & Open Chronicle**: enables both HUD Chronicle and Charm Bag icons anywhere and toggles the Chronicle book |
| `F10` | **Fast Dialogue (10x)**: raises `TextAnimator.rateOverride` for instant replays |
| `F11` / `Insert` | **Hide / Show Menu**: toggles the draggable top-right trainer overlay |
| `F12` | **Menu Language (VI / EN)**: toggles trainer menu labels between Tiếng Việt and English |

Quick utility buttons in the panel: **Day / Night**, **Quick Save**, **Finish To-Dos**, **Finish Text**.

> **Note:** *Beacon Pines* is a cozy branching storybook adventure with no RPG HP bar or currency wallet — **Charms** are its core progression resource (`F2` / `F4`), and `ElectricFence` is its physical hazard (`F1`).

## Shared BepInEx Core & Source

Installs only if missing: `winhttp.dll`, `doorstop_config.ini`, `.doorstop_version` (Doorstop 4.x x86), `BepInEx\core\` (BepInEx 5.4.23.3 x86 + HarmonyX, tracked in `BeaconPines_core_manifest.txt`), plus `BepInEx\plugins\BeaconPinesTrainer.dll` (tracked in `BeaconPinesTrainer_install_manifest.txt`). Coexists cleanly with **BeaconPines-Vietnamese-v1** in any install/uninstall order.

- Source code: `source\BeaconPinesTrainer.cs` (rebuild with `source\build.ps1 -GameDir "<game folder>"` using built-in Windows 32-bit `csc.exe` — no .NET SDK required).
- Verified hashes: `SHA256SUMS.txt`.
- Verification log: `VERIFICATION.md`.

---

# Beacon Pines - Trainer Offline v1 (bản Epic Games)

Menu trainer **uGUI** ngay trong game cho **Beacon Pines** (bản Epic Games Store, Unity `2021.3.6f1`, Mono **x86**, `Hiding Spot`), bật/tắt từng tính năng bằng phím F.
Đây là plugin **BepInEx 5 x86 + HarmonyX** (`BeaconPinesTrainer.dll`). **Không chỉnh sửa bất kỳ tệp gốc nào của game.** Trình cài kiểm tra SHA-256 của `Beacon Pines.exe` và `Assembly-CSharp.dll` và sẽ từ chối bản game khác.

## Cài đặt

1. Đóng **Beacon Pines** hoàn toàn.
2. Nhấp đúp **`Install.bat`**. Trình cài tự tìm game qua manifest của Epic Games Launcher (`C:\ProgramData\Epic\EpicGamesLauncher\Data\Manifests\*.item`) và các thư mục phổ biến trên ổ đĩa (`EpicGames`, `Epic Games`, `Games`). Nếu không tự thấy, kéo thư mục chứa `Beacon Pines.exe` thả vào cửa sổ (hoặc thả trực tiếp lên `Install.bat`).
3. Khởi động game bình thường qua **Epic Games Launcher**. Menu trainer hiện ở góc trên bên phải (nhấn **`F11`** hoặc **`Insert`** để ẩn/hiện, kéo thanh tiêu đề để di chuyển).

**Gỡ cài đặt:** đóng game rồi nhấp đúp **`Uninstall.bat`**. Chỉ xóa trainer và tệp cấu hình; lõi BepInEx x86 dùng chung chỉ bị xóa khi không còn plugin nào khác và chính gói này đã cài nó.

## Bảng phím tắt (chỉ dùng chơi đơn offline)

| Phím | Chức năng |
|---|---|
| `F1` | **Bất tử / Chống điện giật** *(mặc định BẬT)*: chặn `ElectricFence` và `Electricutable.Electricute` để không bị giật hoặc vô hiệu hóa nhân vật |
| `F2` | **Mở khóa toàn bộ Bùa (+32)**: gọi hàm gốc `ManyWorlds.AddCard()` cho tất cả Bùa trong game để cập nhật UI, lưới bùa, Điểm ngoặt và bản lưu |
| `F3` | **Nhảy không giới hạn (Space)**: bỏ hồi chiêu nhảy của `Character.Jump()` / `get_jumping()`, cho phép nhảy liên tục khi di chuyển tự do |
| `F4` | **Bùa vô hạn & Mở mọi lựa chọn**: giữ nguyên mọi Bùa (chặn `RemoveCard`/`ClearCards`) và `HasCard` luôn trả về `true` (vẫn giữ nguyên hiệu ứng nhặt Bùa mới) |
| `F5` | **Tăng tốc độ di chuyển**: xoay vòng `2.0x -> 3.0x -> 1.5x -> TẮT (1.0x)` qua `Character.get_defaultVelocity()` |
| `F6` | **Hiện toàn bộ vật phẩm & bản đồ (ESP)**: hiện nhãn vị trí mọi `StoryTrigger` (phân màu đã/chưa xong), `NavigationTrigger` (cổng chuyển cảnh), `Carriable` (vật phẩm cầm nắm), `ElectricFence` (bẫy điện), NPC và luôn bật gợi ý tương tác |
| `F7` | **Câu cá tức thì**: cá cắn ngay lập tức (`timeTillBite = 0`) và không bao giờ đứt dây (`reelAmount = 0`) |
| `F8` | **Thu phóng góc nhìn bản đồ**: xoay vòng `1.35x -> 1.75x -> 1.00x` để nhìn bao quát cả cảnh |
| `F9` | **Mở khóa & Mở Biên Niên Sử**: bật cả nút Biên Niên Sử lẫn Túi Bùa ở mọi lúc |
| `F10` | **Tua nhanh hội thoại (10x)**: tăng tốc chạy chữ `TextAnimator.rateOverride` |
| `F11` / `Insert` | **Ẩn / Hiện Menu**: thu gọn hoặc mở lại bảng trainer |
| `F12` | **Ngôn ngữ Menu (VI / EN)**: chuyển đổi giao diện trainer giữa Tiếng Việt và English |

Nút tiện ích nhanh trên bảng: **Ngày / Đêm**, **Lưu nhanh**, **Xong To-Do**, **Hiện hết chữ**.

> **Lưu ý:** *Beacon Pines* là game phiêu lưu kể chuyện phân nhánh không có thanh máu RPG hay tiền tệ — **Bùa (Charms)** là tài nguyên cốt lõi (`F2` / `F4`), và hàng rào điện là mối nguy hiểm vật lý trong game (`F1`).
