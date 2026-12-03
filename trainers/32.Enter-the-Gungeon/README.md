# Enter the Gungeon - Offline Trainer v1 (Epic build 2.1.9)

English first, Tiếng Việt bên dưới.

In-game trainer menu with F-key toggles for **Enter the Gungeon** (Epic Games build 2.1.9, Unity 2017.4.27, Mono).
It is a BepInEx 5 plugin (`EtGTrainer.dll`). **No game file is edited.** The pack refuses any other game version (it checks `EtG.exe` and `Assembly-CSharp.dll` by SHA-256).

## Install

1. Close the game.
2. Double-click **`Install.bat`**. It finds the game from the Epic Games Launcher manifests, then by searching the drives (`EpicGames`, `Epic Games`, `Games`). If it cannot find it, drag the game folder (the one with `EtG.exe`) into the window, or drop the folder on `Install.bat`.
3. Start the game. A small menu appears on the left side of the screen (F8 hides it).

Undo: close the game and double-click **`Uninstall.bat`**. It removes the trainer. The shared BepInEx core (see below) is removed only when no other plugin is left and this pack added it.

## Keys (single-player only)

| Key | Feature |
|---|---|
| F1 | God mode: the player takes no damage (bullets, contact, pits, traps), all players in co-op |
| F2 | +500 casings (press) |
| F3 | Unlimited casings, keys, blanks and ammo: casings are topped up to 999 and never spent, keys never run out, blanks are never used up, and the game's own "infinite ammo" switch is turned on |
| F4 | Unlimited dodge-roll chain. **This game has no jump button.** The dodge roll is the game's nearest thing to a jump. With F4 you can start a new roll in the middle of a roll, again and again |
| F5 | Move speed x2 (also makes rolls longer) |
| F6 | Reveal the whole floor map (every room, secret rooms too). Item icons show only where the game itself draws one (chests, shrines, ammo, health and key pickups); items lying on a pedestal have no icon in the game |
| F7 | Heal: hearts to full and armor to at least 6 (press) |
| F8 | Hide / show the trainer menu |
| F9 | One-hit kill: any hit on an enemy kills it. Bosses were not tested; use with care |
| F10 | +100 Hegemony Credits (press). **Credits are saved permanently** in your save file. There is no "unlimited credits" on purpose |

The menu shows ON / OFF for every toggle. Settings (amounts, speed factor, menu at start) are in `BepInEx\config\com.drake.etg.trainer.cfg` (created after the first start). The F-keys themselves are fixed; the game uses none of them.

## Read this

- **What you earn is saved.** Casings, keys, kills, unlocks, items found and Hegemony Credits you gain while the trainer is on go into your normal save (`%USERPROFILE%\AppData\LocalLow\Dodge Roll\Enter the Gungeon`). The game's stat counters (for example "money collected") also count what F2/F3 give you. Back up that folder before you play if you want a clean save.
- This build runs on the game's generic PC platform layer (no Epic or Steam achievement code is in it), so nothing is posted to your Epic account. Progress inside the game (unlocks, stats) is still saved.
- Epic "Verify / Repair" does not remove these files. If a game update breaks the trainer, run `Uninstall.bat`.
- If something does not work, see `BepInEx\LogOutput.log` in the game folder.

## What is installed (shared BepInEx core)

Only if missing: `winhttp.dll`, `doorstop_config.ini` (stock), `.doorstop_version`, `BepInEx\core\` (BepInEx 5.4.23.3 x64, Harmony). Files the pack added are listed in `EtG_core_manifest.txt`. The trainer itself is one file: `BepInEx\plugins\EtGTrainer.dll` (listed in `EtGTrainer_install_manifest.txt`). The game's own Mono and Unity libraries are used as they are. The Enter the Gungeon Vietnamese pack uses the same core, so both packs can be installed in any order.

Source: `source\` (build with `source\build.ps1 -Game <game folder with BepInEx\core>`; needs the .NET Framework compiler `csc.exe` that ships with Windows). Hashes of all files: `SHA256SUMS.txt`.

---

# Enter the Gungeon - Trainer Offline v1 (bản Epic 2.1.9)

Menu trainer ngay trong game cho **Enter the Gungeon** (bản Epic Games 2.1.9, Unity 2017.4.27, Mono), bật/tắt bằng phím F.
Đây là plugin BepInEx 5 (`EtGTrainer.dll`). **Không sửa file nào của game.** Gói từ chối mọi phiên bản game khác (kiểm tra SHA-256 của `EtG.exe` và `Assembly-CSharp.dll`).

## Cài đặt

1. Tắt game.
2. Bấm đúp **`Install.bat`**. Trình cài tự tìm game qua Epic Games Launcher, rồi tìm trong các ổ đĩa (`EpicGames`, `Epic Games`, `Games`). Nếu không thấy, kéo thư mục game (thư mục có `EtG.exe`) thả vào cửa sổ, hoặc thả thư mục đó lên `Install.bat`.
3. Mở game. Menu nhỏ hiện ở bên trái màn hình (F8 để ẩn).

Gỡ: tắt game rồi bấm đúp **`Uninstall.bat`**. Chỉ gỡ trainer; phần lõi BepInEx dùng chung chỉ bị gỡ khi không còn plugin nào khác và chính gói này đã thêm nó.

## Phím (chỉ dùng chơi đơn)

| Phím | Chức năng |
|---|---|
| F1 | Bất tử: không nhận sát thương (đạn, va chạm, hố, bẫy), áp dụng cho mọi người chơi khi chơi đôi |
| F2 | +500 casing (bấm một lần) |
| F3 | Casing, chìa khóa, blank và đạn vô hạn: casing được bù lên 999 và không bao giờ bị trừ, chìa khóa không hết, blank không bị dùng hết, và bật công tắc "đạn vô hạn" có sẵn của game |
| F4 | Lăn né liên tục không giới hạn. **Game không có nút nhảy.** Cú lăn né là thứ gần giống "nhảy" nhất của game. Bật F4 là bạn lăn tiếp ngay giữa lúc đang lăn, lặp mãi |
| F5 | Tốc độ chạy x2 (cú lăn cũng dài hơn) |
| F6 | Hiện toàn bộ bản đồ tầng (mọi phòng, cả phòng bí mật). Biểu tượng vật phẩm chỉ hiện ở nơi game tự vẽ (rương, bàn thờ, đạn, máu, chìa khóa); vật phẩm đặt trên bệ không có biểu tượng trong game |
| F7 | Hồi máu: đầy tim và giáp tối thiểu 6 (bấm một lần) |
| F8 | Ẩn / hiện menu trainer |
| F9 | Một đòn hạ gục: mọi đòn đánh vào quái đều giết ngay. Boss chưa được thử; hãy cẩn thận |
| F10 | +100 Hegemony Credits (bấm một lần). **Credits được lưu vĩnh viễn** vào file save. Cố ý không có "credits vô hạn" |

Menu hiện ON / OFF cho từng chức năng. Cài đặt (số lượng, hệ số tốc độ, hiện menu khi mở game) nằm trong `BepInEx\config\com.drake.etg.trainer.cfg` (tạo sau lần chạy đầu). Phím F cố định; game không dùng phím F nào.

## Đọc kỹ

- **Những gì bạn nhận được sẽ được lưu.** Casing, chìa khóa, số quái hạ, mở khóa, vật phẩm tìm được và Hegemony Credits nhận khi bật trainer đều vào save thường (`%USERPROFILE%\AppData\LocalLow\Dodge Roll\Enter the Gungeon`). Bộ đếm thống kê của game (ví dụ "tiền đã nhặt") cũng tính cả phần F2/F3 cho. Hãy sao lưu thư mục đó trước khi chơi nếu muốn giữ save sạch.
- Bản này chạy trên lớp nền tảng PC chung của game (không có mã thành tựu Epic hay Steam), nên không có gì được đẩy lên tài khoản Epic. Tiến trình trong game (mở khóa, thống kê) vẫn được lưu.
- "Verify / Repair" của Epic không xóa các file này. Nếu bản cập nhật game làm trainer hỏng, hãy chạy `Uninstall.bat`.
- Nếu có lỗi, xem `BepInEx\LogOutput.log` trong thư mục game.

## Những gì được cài (lõi BepInEx dùng chung)

Chỉ khi còn thiếu: `winhttp.dll`, `doorstop_config.ini` (bản gốc), `.doorstop_version`, `BepInEx\core\` (BepInEx 5.4.23.3 x64, Harmony). File gói đã thêm được ghi trong `EtG_core_manifest.txt`. Bản thân trainer là một file: `BepInEx\plugins\EtGTrainer.dll` (ghi trong `EtGTrainer_install_manifest.txt`). Thư viện Mono và Unity của game được dùng nguyên bản. Gói Việt hóa Enter the Gungeon dùng cùng lõi này, nên có thể cài hai gói theo thứ tự bất kỳ.

Mã nguồn: `source\` (build bằng `source\build.ps1 -Game <thư mục game có BepInEx\core>`; cần trình biên dịch .NET Framework `csc.exe` có sẵn trong Windows). Hash của mọi file: `SHA256SUMS.txt`.
