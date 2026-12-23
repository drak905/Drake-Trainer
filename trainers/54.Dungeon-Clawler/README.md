# Dungeon Clawler - Offline Trainer v1 (Epic Games build)

English first, Tiếng Việt bên dưới.

In-game trainer menu with F-key toggles for **Dungeon Clawler** (Epic Games Store build, Unity `6000.0.58f2`, Mono x64, `Stray Fawn Studio`).
It is a **BepInEx 5 + HarmonyX** plugin (`DungeonClawlerTrainer.dll`). **No original game file is modified.** The installer verifies `Dungeon Clawler.exe` and `DungeonClawler.dll` by SHA-256 and refuses any other game build.

## Install

1. Close **Dungeon Clawler** completely.
2. Double-click **`Install.bat`**. It auto-detects the game via Epic Games Launcher manifests (`C:\ProgramData\Epic\EpicGamesLauncher\Data\Manifests\*.item`) and common folders across fixed drives (`EpicGames`, `Epic Games`, `Games`). If it cannot find it, drag the folder containing `Dungeon Clawler.exe` into the window (or drop it directly onto `Install.bat`).
3. Start the game normally through **Epic Games Launcher**. The trainer panel opens top-right (press **`F11`** or **`Insert`** to hide/show it).

**Uninstall:** close the game and double-click **`Uninstall.bat`**. It removes the trainer plugin and config, and removes the shared BepInEx core **only** if no other BepInEx plugin remains and this pack installed it.

## Keys (single-player / offline only)

| Key | Feature |
|---|---|
| `F1` | **God Mode**: sets incoming damage to `0` for `Fighter` & `Pet` (`Combatant.GetAttacked`), blocks `Fighter.Die`, and holds `Health = MaxHealth` |
| `F2` | **Add +500 Gold**: calls `Game.AddCurrency(MainCurrency, 500)` so UI and Save Data update cleanly (also tops up any secondary active currencies) |
| `F3` | **Unlimited Drops (Zero Round Limit)**: keeps `ClawMachine._roundCounter = 0`, skips `IncreaseRoundCount`, and freezes `ClawTimer` countdown so you can drop endlessly per turn (click **End Turn** in the menu when ready) |
| `F4` | **Unlimited Money & Free Shop**: `Game.HasCurrency` always returns `true`, `Game.RemoveCurrency` skips deduction, and main currency stays `>= 9,999` |
| `F5` | **Move & Game Speed Multiplier**: cycles `2.0x -> 3.0x -> 1.5x -> OFF (1.0x)` across **both** claw movement (`Claw.MoveRight` / `Claw.MoveLeft`) and `Game.CalculateGameSpeed()` |
| `F6` | **Show Items & Map ESP**: labels every active `PickupItem` inside the claw machine (color-coded by rarity + upgraded `+` marker + item count summary) and every uncompleted room node on the Map (including secret `GrannyLair`, `MysteryClawMachine`, `Alchemist`, `UpgradeSmith`, `FortuneTeller`, `Boss`) |
| `F7` | **One-Hit Kill**: sets incoming damage to `999,999` for any `Enemy` target in `Combatant.GetAttacked` |
| `F8` | **Super Magnet / Luck / Crit**: boosts `MagnetismMultiplier` (`2.5x`), `CriticalChance` (`100%`), `LuckyChance` (`+100`), and `DuplicationChance` (`>= 50%`), cleanly restoring baselines when toggled off |
| `F9` | **Full Heal + 50 Block**: refills `Health = MaxHealth` and grants `+50 Block` immediately |
| `F10` | **Spawn +3 Upgraded Items**: drops 3 bonus upgraded items into the active claw machine via `ClawMachine.AddRandomItems` |
| `F11` / `Insert` | **Hide / Show Menu**: collapses or reopens the draggable top-right trainer overlay |
| `F12` | **Menu Language (VI / EN)**: toggles trainer menu labels between Tiếng Việt and English |

> **Note:** *Dungeon Clawler* is a claw-machine roguelike deckbuilder with no character jumping mechanic — `F3` (**Unlimited Drops**) provides the authentic equivalent (unlimited claw drops per turn).

## Shared BepInEx Core & Source

Installs only if missing: `winhttp.dll`, `doorstop_config.ini`, `.doorstop_version` (Doorstop 4.4.0), `BepInEx\core\` (BepInEx 5.4.23.3 x64 + HarmonyX, tracked in `DungeonClawler_core_manifest.txt`), plus `BepInEx\plugins\DungeonClawlerTrainer.dll` (tracked in `DungeonClawlerTrainer_install_manifest.txt`). Coexists cleanly with **DungeonClawler-Vietnamese-v1** in any install/uninstall order.

- Source code: `source\DungeonClawlerTrainer.cs` (rebuild with `source\build.ps1 -Game "<game folder>"` using built-in Windows `csc.exe` — no .NET SDK required).
- Verified hashes: `SHA256SUMS.txt`.
- Verification log: `VERIFICATION.md` and `EVIDENCE_LOG.txt`.

---

# Dungeon Clawler - Trainer Offline v1 (bản Epic Games)

Menu trainer ngay trong game cho **Dungeon Clawler** (bản Epic Games Store, Unity `6000.0.58f2`, Mono x64, `Stray Fawn Studio`), bật/tắt từng tính năng bằng phím F.
Đây là plugin **BepInEx 5 + HarmonyX** (`DungeonClawlerTrainer.dll`). **Không chỉnh sửa bất kỳ tệp gốc nào của game.** Trình cài kiểm tra SHA-256 của `Dungeon Clawler.exe` và `DungeonClawler.dll` và sẽ từ chối bản game khác.

## Cài đặt

1. Đóng **Dungeon Clawler** hoàn toàn.
2. Nhấp đúp **`Install.bat`**. Trình cài tự tìm game qua manifest của Epic Games Launcher (`C:\ProgramData\Epic\EpicGamesLauncher\Data\Manifests\*.item`) và các thư mục phổ biến trên ổ đĩa (`EpicGames`, `Epic Games`, `Games`). Nếu không tự thấy, kéo thư mục chứa `Dungeon Clawler.exe` thả vào cửa sổ (hoặc thả trực tiếp lên `Install.bat`).
3. Khởi động game bình thường qua **Epic Games Launcher**. Menu trainer hiện ở góc trên bên phải (nhấn **`F11`** hoặc **`Insert`** để ẩn/hiện).

**Gỡ cài đặt:** đóng game rồi nhấp đúp **`Uninstall.bat`**. Chỉ xóa trainer và tệp cấu hình; lõi BepInEx dùng chung chỉ bị xóa khi không còn plugin nào khác và chính gói này đã cài nó.

## Bảng phím tắt (chỉ dùng chơi đơn offline)

| Phím | Chức năng |
|---|---|
| `F1` | **Bất tử (God Mode)**: giảm mọi sát thương lên người chơi & thú cưng về `0`, chặn `Fighter.Die`, luôn giữ đầy máu |
| `F2` | **Cộng +500 Vàng**: gọi hàm gốc `Game.AddCurrency(MainCurrency, 500)` để UI và bản lưu tự đồng bộ |
| `F3` | **Thả càng không giới hạn**: giữ bộ đếm lượt gắp `_roundCounter = 0`, bỏ qua `IncreaseRoundCount` và đóng băng đồng hồ đếm ngược (bấm **Xong lượt** trên menu khi muốn kết thúc lượt) |
| `F4` | **Tiền vô hạn & Mua đồ miễn phí**: `Game.HasCurrency` luôn trả về `true`, `Game.RemoveCurrency` không trừ tiền, giữ tiền chính `>= 9.999` |
| `F5` | **Tăng tốc độ gắp & game**: xoay vòng `2.0x -> 3.0x -> 1.5x -> TẮT (1.0x)` cho cả tốc độ di chuyển càng gắp lẫn tốc độ hoạt ảnh trận đấu |
| `F6` | **Hiện toàn bộ vật phẩm & bản đồ (ESP)**: hiện nhãn tên & độ hiếm của mọi vật phẩm trong máy gắp (kèm bộ đếm Hiếm/Sử thi) và tất cả phòng trên bản đồ (bao gồm phòng bí ẩn `Bà Lão`, `Bí Ẩn`, `Giả Kim`, `Rèn`, `Bói`, `Trùm`) |
| `F7` | **Hạ gục 1 đòn (One-Hit Kill)**: đặt sát thương lên kẻ địch thành `999.999` |
| `F8` | **Siêu Nam châm / May mắn / Chí mạng**: tăng nam châm `2.5x`, chí mạng `100%`, may mắn `+100`, nhân bản `>= 50%` (tự phục hồi khi tắt) |
| `F9` | **Hồi đầy máu & +50 Giáp**: hồi đầy máu và cộng ngay `+50 Giáp` |
| `F10` | **Thả +3 Vật phẩm nâng cấp**: thả thêm 3 vật phẩm nâng cấp ngẫu nhiên vào máy gắp qua `ClawMachine.AddRandomItems` |
| `F11` / `Insert` | **Ẩn / Hiện Menu**: thu gọn hoặc mở lại menu trainer |
| `F12` | **Ngôn ngữ Menu (VI / EN)**: chuyển đổi giao diện trainer giữa Tiếng Việt và English |

> **Lưu ý:** *Dungeon Clawler* là game roguelike gắp thú theo lượt không có cơ chế nhảy — phím `F3` (**Thả càng không giới hạn**) đóng vai trò tương đương tự nhiên nhất trong game.
