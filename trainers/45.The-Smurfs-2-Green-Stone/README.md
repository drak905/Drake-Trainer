# The Smurfs 2 - The Prisoner of the Green Stone Trainer v1.0.0

Portable UE4SS (v4.0.0) Lua in-game trainer for **The Smurfs 2 - The Prisoner of the Green Stone** (OSome Studio / Microids, Unreal Engine 4.27 GOG `1.03.01` x64). A collapsible overlay panel on the mid-right of the screen shows every feature, hotkey, and live status.

**Single-player / offline only.** No original game binaries (`.exe`) or `.pak` archives are modified. Coexists cleanly with the **Smurfs 2 Vietnamese Language Pack** (`pakchunk99-WindowsNoEditor_P.pak`) in any install order.

[Tiếng Việt bên dưới / Vietnamese guide below](#tiếng-việt)

---

## English

### Hotkeys & Features

| Key | Feature | What it does |
|---|---|---|
| **F1** | God Mode (Invincible) | Blocks incoming HP/percentage/delayed damage via `SM2HealthComponent` hooks and sets `SetIsInvulnerable(true)` + `bIsInvulnerableCheatActive`. |
| **F2** | Add Crystals | Grants `+10,000` Green Crystals (`SoftCurrency`) and `+50` Flora Moula (`HardCurrency`) per press via `SM2PlayerState:AddCurrency`. |
| **F3** | Unlimited Crystals & Flora | Keeps Green Crystals at `>= 99,999` and Flora Moula at `>= 999` when below floor (never lowers higher amounts). |
| **F4** | Unlimited Jump & Air Dash | Keeps `MaxJumps` / `RemainingJumps` at `99` (`JumpComponent:DecreaseRemainingJumps` hook) and resets `DashComponent` cooldown/air dash state. |
| **F5** | Move Speed | Cycles character movement speed (`2.0x -> 3.0x -> 1.5x -> 1.0x OFF`) via `CharacterMovement.MaxWalkSpeed` + `RefreshTotalMoveSpeed` hook. |
| **F6** | Show All Items on Map (ESP) | Projects nearby Crystals, Big Crystals, Green Stones, Crista Hearts, Flora spots, orbs, and portals onto screen with distance (`[m]`) and cluster de-overlap. |
| **F7** | One-Hit Kill Enemies | Scales non-player `SM2HealthComponent:ApplyDamage` to `999,999` while target is not invulnerable. |
| **F8** | No Overheat & Max Sig | Eliminates MixoSpark overheat (`ForceOverheatValue(0.0, false)` + `EndOverheatLock()`) and fills Signature ability charge (`AddChargeAmount`). |
| **F9** | Full Heal & Cool | Refills player HP to 100%, cools MixoSpark overheat, and charges Signature ability immediately. |
| **F10** | Kill Nearby Enemies | Deals `999,999` damage to vulnerable `SM2EnemyBase` actors within `35m` (`3,500` uu). |
| **F11 / Insert** | Hide / Show Panel | Collapses or restores the right-side in-game trainer menu. |

You can customize hotkeys, starting defaults, speed steps, or overlay position in:
`SM2\Binaries\Win64\ue4ss\Mods\SM2_Trainer\Scripts\config.lua`

When a game menu shows the cursor (pause/options screen), you can also **click rows directly** with the mouse or **drag the panel title bar** to reposition it.

### Install (Windows)

1. Close the game if it is running.
2. Unzip `Smurfs2-Trainer-v1.zip` anywhere (keep `payload\` beside `Install.bat`).
3. Double-click **`Install.bat`**.
   - Auto-detects GOG Galaxy installs via Windows Registry (`gameId 1906012961`), Epic manifests, and common Steam/GOG/Epic library paths across all fixed drives.
   - Or pass / drag your game folder: `Install.bat -GameDir "E:\GOGGalaxy\The Smurfs 2 - The Prisoner of the Green Stone"`
4. Launch the game normally (`SM2.exe` or GOG Galaxy). The trainer panel appears on the mid-right a few seconds after boot.

What the installer changes:
- Copies `dwmapi.dll` and `ue4ss\` (UE4SS v4.0.0) into `SM2\Binaries\Win64\` if not already present.
- Copies `SM2_Trainer` into `SM2\Binaries\Win64\ue4ss\Mods\SM2_Trainer\`.
- Safely updates `SM2\Binaries\Win64\ue4ss\Mods\mods.txt` (`SM2_Trainer : 1`, `Keybinds : 1`) preserving any existing mods, and records `ue4ss\SM2_Trainer_install.json`.

### Uninstall

1. Close the game.
2. Double-click **`Uninstall.bat`**.
   - Removes `SM2_Trainer` and its manifest.
   - Removes the UE4SS loader (`dwmapi.dll`, `ue4ss\`) only if no other UE4SS mods remain installed.
   - Leaves saves and the Vietnamese language pack (`pakchunk99-WindowsNoEditor_P.pak`) untouched.

### Notes & Coexistence

- Tested on GOG build **`1.03.01`** (`SM2-Win64-Shipping.exe` SHA-256 `4ED48419012931D0FD90F651A9BD24518D0F16839C7851C053BBEAFA2F3D49C0`).
- **Save warning**: `F2` and `F3` modify your active `SM2PlayerState` currency counters, which will persist if the game autosaves afterwards. Back up `%LOCALAPPDATA%\SM2\Saved\SaveGames` before testing if desired.
- Antivirus tools occasionally flag `dwmapi.dll` / `UE4SS.dll` heuristically because UE4SS performs runtime Unreal Engine reflection.
- Logs can be found at `SM2\Binaries\Win64\ue4ss\UE4SS.log`.
- Powered by **RE-UE4SS v4.0.0** (MIT license, see `LICENSE-UE4SS.txt`).

---

## Tiếng Việt

### Phím tắt và Tính năng

| Phím | Tính năng | Công dụng |
|---|---|---|
| **F1** | Bất tử (God Mode) | Chặn mọi sát thương lên người chơi qua hook `SM2HealthComponent` và bật trạng thái bất tử của game. |
| **F2** | Cộng Pha Lê (Crystals) | Mỗi lần bấm cộng `+10.000` Pha Lê Xanh và `+50` Flora Moula. |
| **F3** | Tiền & Tài nguyên vô hạn | Tự giữ tối thiểu `99.999` Pha Lê Xanh và `999` Flora Moula (không hạ số tiền bạn đang có cao hơn). |
| **F4** | Nhảy & Lướt vô hạn | Giữ số lần nhảy là `99` trên không lẫn mặt đất và xóa thời gian hồi lướt (`DashComponent`). |
| **F5** | Tốc độ di chuyển | Chuyển vòng tốc độ chạy `2.0x -> 3.0x -> 1.5x -> 1.0x (Tắt)`. |
| **F6** | Hiện vật phẩm bản đồ (ESP) | Đánh dấu vị trí Pha Lê, Big Crystal, Green Stone, Crista Heart, Flora Moula và cổng dịch chuyển quanh bạn kèm khoảng cách (m). |
| **F7** | Đánh 1 phát chết (OHK) | Tăng sát thương đánh trúng quái lên `999.999` (trừ mục tiêu đang bất tử theo kịch bản). |
| **F8** | Không quá nhiệt & Đầy Chiêu | Xóa quá nhiệt súng MixoSpark ngay lập tức và luôn nạp đầy kỹ năng Signature. |
| **F9** | Hồi đầy máu & Làm mát | Hồi đầy `100%` HP, làm mát súng và nạp đầy Signature ngay lập tức. |
| **F10** | Diệt quái xung quanh | Gây `999.999` sát thương cho các kẻ địch dễ tổn thương trong bán kính `35m`. |
| **F11 / Insert** | Ẩn / Hiện bảng Trainer | Thu gọn hoặc mở lại bảng điều khiển ở cạnh phải màn hình. |

### Cài đặt & Gỡ cài đặt

1. Tắt game, giải nén toàn bộ gói tin.
2. Bấm đúp **`Install.bat`** (tự tìm bản GOG qua Registry hoặc quét các ổ đĩa). Có thể chạy chung với **Gói Việt Hóa Smurfs 2** theo bất kỳ thứ tự nào.
3. Mở game và chơi bình thường. Muốn gỡ bỏ, tắt game và bấm đúp **`Uninstall.bat`**.
