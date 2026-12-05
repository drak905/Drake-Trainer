# Berserk Boy Trainer v1.0 (GOG build, game version 0.0.6.3)

English first, Tiếng Việt bên dưới.

## English

A single-player trainer for Berserk Boy (GOG, GameMaker YYC, 64-bit). It is one file, `winmm.dll`, that the game loads at start. It has an in-game menu and hotkeys. Nothing in the game's own files is edited: `BERSERK BOY.exe`, `data.win`, `loc_all.csv` and the texture files stay as they are, so it works next to the Vietnamese language pack and does not need GOG Galaxy to be running.

### Install
1. Close Berserk Boy.
2. Double-click `Install.bat`. It finds the game folder, checks that `BERSERK BOY.exe` is exactly version 0.0.6.3 (SHA256 in `install.ps1`), and copies only `winmm.dll` into the game folder. A different build is refused and nothing is written.
3. Start the game as usual, load a save and press **F10**. The first seconds of the game also show "Berserk Boy Trainer v1.0 - press F10 for the menu".

### Uninstall
Close the game, double-click `Uninstall.bat`. It removes the trainer's `winmm.dll` and its `bb_*` files (settings and log) and puts back a `winmm.dll` that was there before, if any. It never touches `data.win`, `loc_all.csv` or the texture files.

### Keys
| Key | Function |
|---|---|
| F10 or Insert | Show / hide the trainer menu |
| F1 | God mode (Kei takes no damage) |
| F2 | Refill health, energy and berserk now |
| F3 | Add money (amount set in the menu, default 10000) |
| F4 | Unlimited money (keeps your money at 9,999,999) |
| F5 | Move speed x2 (walking and running, on the ground and in the air) |
| F6 | Unlimited jump (press jump again in the air, as often as you like) |
| F7 | Unlimited lives / energy / berserk (lives 99, energy and berserk always full) |
| F8 | Unlock all worlds in the save (experimental) |

The game's own keys are the arrow keys, Z (jump / confirm), Esc (pause) and Enter. It uses no F-key during play (F1 and F2 appear only inside its key-rebind menu), so no hotkey of the trainer clashes with it.

### What is different in this game (and what replaces it)
- **No inventory items.** Berserk Boy has no consumable items. "Unlimited items" is replaced by F7: lives, energy and berserk bars that never run out.
- **No jump counter.** The game has one jump, dashes and air dashes. "Unlimited jump" is done as a jump you can repeat in the air.
- **No map.** The game has no map screen with items on it. "Show all items on the map" is replaced by F8, which marks the five worlds as unlocked in your save. This one is experimental, see "Tested and not tested".
- **Money** means the "bank" money you spend in the upgrade shop (7 digits in the shop). The money you pick up inside a level is not changed.

### Please read
- **Cheats change your save.** Bank money, lives and unlocked worlds stay in the save after you uninstall. The game keeps its saves in `%LOCALAPPDATA%\Berserk_Boy_Release`; back that folder up first if you care about the save.
- **Single-player only.** The trainer never calls any online, achievement or store function. Do not use it in other players' games.
- **Only one game build is supported.** After a game update, the installer refuses. If the trainer is already installed, the DLL checks the exe and switches itself off (the menu says so); `bb_trainer.log` in the game folder tells what was found.
- Antivirus programs may flag any `winmm.dll` proxy. The full source and build script are in `source\`; `SHA256SUMS.txt` lists every file hash.
- GOG Galaxy "verify / repair" may restore game files but leaves `winmm.dll` alone. A Vietnamese pack made for this game is independent of the trainer.

### Tested and not tested
Tested live on a scratch copy of the game (new save, hub "Area 0" and the start of Mission One), with the Berserk Boy overlay menu (F10) in both cases:
- God mode (F1): the game's own `player_harm` function was called with God mode on (health stayed 8 of 8) and off (health went to 7). The trainer HUD line showed "God".
- Refill (F2): health 3 of 8 went back to 8 (the bar in the HUD filled), berserk 10 went to 100.
- Add money (F3) and Unlimited money (F4): the upgrade shop showed 0001000 after F3, and 9999999 after the money was set to 0 with F4 on. This is the "bank" money that you spend in the shop.
- Move speed x2 (F5): the same 600 ms key hold moved Kei 216 px with it off and 420 px with it on.
- Unlimited jump (F6): eight quick jump taps in the air lifted Kei 275 px above the floor with it on; with it off the same taps gave only one small jump.
- Unlimited lives / energy / berserk (F7): lives 1 became 99, berserk 5 became 100, energy 70 became 150.

Not seen working live (installed, but treat as untested):
- God mode against a real enemy, spike or pit. Only direct damage calls were tried. Instant-kill pits may still kill.
- Unlock all worlds (F8): the action runs and finds the game's worlds table, but no visible change was seen in the pause menu, so its effect is unproven.
- Retro mode, controller play, GOG Galaxy running at the same time, and builds other than 0.0.6.3.

---

## Tiếng Việt

Trainer một người chơi cho Berserk Boy (bản GOG, GameMaker YYC, 64-bit). Chỉ có một tệp `winmm.dll` được game nạp khi khởi động, kèm menu trong game và phím tắt. Trainer không sửa tệp nào của game: `BERSERK BOY.exe`, `data.win`, `loc_all.csv` và các tệp texture giữ nguyên, nên dùng được cùng bản Việt hóa và không cần mở GOG Galaxy.

### Cài đặt
1. Đóng Berserk Boy.
2. Bấm đúp `Install.bat`. Tệp này tự tìm thư mục game, kiểm tra `BERSERK BOY.exe` đúng phiên bản 0.0.6.3 (SHA256 nằm trong `install.ps1`) rồi chỉ chép `winmm.dll` vào thư mục game. Bản khác sẽ bị từ chối và không ghi gì cả.
3. Khởi động game như bình thường, tải bản lưu rồi nhấn **F10**. Vài giây đầu game cũng hiện dòng "Berserk Boy Trainer v1.0 - press F10 for the menu".

### Gỡ cài đặt
Đóng game, bấm đúp `Uninstall.bat`. Nó xóa `winmm.dll` của trainer và các tệp `bb_*` (cài đặt, log), rồi trả lại `winmm.dll` cũ nếu trước đó có. Không đụng tới `data.win`, `loc_all.csv` hay các tệp texture.

### Phím
| Phím | Chức năng |
|---|---|
| F10 hoặc Insert | Hiện / ẩn menu trainer |
| F1 | Bất tử (Kei không nhận sát thương) |
| F2 | Hồi đầy máu, năng lượng và berserk ngay |
| F3 | Thêm tiền (số tiền chỉnh trong menu, mặc định 10000) |
| F4 | Tiền vô hạn (giữ tiền ở mức 9.999.999) |
| F5 | Tốc độ chạy x2 (đi và chạy, trên mặt đất và trên không) |
| F6 | Nhảy vô hạn (nhấn nhảy lần nữa khi đang ở trên không, bao nhiêu lần cũng được) |
| F7 | Mạng / năng lượng / berserk vô hạn (mạng 99, năng lượng và berserk luôn đầy) |
| F8 | Mở khóa mọi thế giới trong bản lưu (thử nghiệm) |

Phím của game là phím mũi tên, Z (nhảy / xác nhận), Esc (tạm dừng) và Enter. Game không dùng phím F nào khi chơi (F1 và F2 chỉ xuất hiện trong menu gán phím) nên không trùng với trainer.

### Khác biệt trong game này (và thứ thay thế)
- **Không có vật phẩm trong túi đồ.** Berserk Boy không có vật phẩm tiêu hao. "Vật phẩm vô hạn" được thay bằng F7: mạng, năng lượng và berserk không bao giờ cạn.
- **Không có bộ đếm nhảy.** Game chỉ có một cú nhảy, lướt và lướt trên không. "Nhảy vô hạn" làm theo kiểu nhảy lặp lại được khi đang ở trên không.
- **Không có bản đồ.** Game không có màn hình bản đồ hiện vật phẩm. "Hiện mọi vật phẩm trên bản đồ" được thay bằng F8: đánh dấu năm thế giới là đã mở khóa trong bản lưu. Mục này còn thử nghiệm, xem "Đã thử và chưa thử".
- **Tiền** là tiền "ngân hàng" dùng để mua nâng cấp trong cửa hàng (7 chữ số). Tiền nhặt được trong màn chơi không bị thay đổi.

### Lưu ý
- **Gian lận thay đổi bản lưu.** Tiền, mạng và thế giới đã mở vẫn còn trong bản lưu sau khi gỡ trainer. Game lưu tại `%LOCALAPPDATA%\Berserk_Boy_Release`; hãy sao lưu thư mục đó nếu bạn quan tâm đến bản lưu.
- **Chỉ dùng khi chơi một mình.** Trainer không gọi bất kỳ hàm online, thành tựu hay cửa hàng nào. Đừng dùng trong game của người khác.
- **Chỉ hỗ trợ một phiên bản game.** Sau khi game cập nhật, trình cài đặt sẽ từ chối. Nếu đã cài, DLL tự kiểm tra exe và tự tắt (menu có báo); `bb_trainer.log` trong thư mục game ghi lại những gì tìm thấy.
- Phần mềm diệt virus có thể báo nhầm bất kỳ `winmm.dll` proxy nào. Mã nguồn đầy đủ và script build nằm trong `source\`; `SHA256SUMS.txt` liệt kê mã băm từng tệp.
- "Verify / repair" của GOG Galaxy có thể khôi phục tệp game nhưng không xóa `winmm.dll`. Bản Việt hóa của game này độc lập với trainer.

### Đã thử và chưa thử
Đã thử trực tiếp trên bản sao của game (bản lưu mới, khu "Area 0" và đầu Mission One), cùng menu overlay Berserk Boy (F10):
- Bất tử (F1): gọi hàm `player_harm` của chính game khi bật Bất tử (máu vẫn 8/8) và khi tắt (máu còn 7). Dòng HUD của trainer hiện "Bất tử".
- Hồi đầy (F2): máu 3/8 về lại 8 (thanh máu trên HUD đầy), berserk từ 10 lên 100.
- Thêm tiền (F3) và Tiền vô hạn (F4): cửa hàng nâng cấp hiện 0001000 sau F3, và hiện 9999999 sau khi đặt tiền về 0 lúc F4 đang bật. Đây là tiền "ngân hàng" dùng để mua trong cửa hàng.
- Tốc độ x2 (F5): cùng một lần giữ phím 600 ms, Kei đi được 216 px khi tắt và 420 px khi bật.
- Nhảy vô hạn (F6): bấm nhảy nhanh tám lần trên không, Kei bay lên cao 275 px khi bật; khi tắt cùng thao tác chỉ cho một cú nhảy nhỏ.
- Mạng / năng lượng / berserk vô hạn (F7): mạng 1 thành 99, berserk 5 thành 100, năng lượng 70 thành 150.

Chưa thấy hoạt động trực tiếp (đã cài, nhưng hãy coi là chưa kiểm chứng):
- Bất tử trước kẻ địch thật, gai hoặc hố. Mới chỉ thử gọi sát thương trực tiếp. Hố chết ngay có thể vẫn giết bạn.
- Mở khóa mọi thế giới (F8): hành động chạy và tìm thấy bảng thế giới của game, nhưng không thấy thay đổi nào trong menu tạm dừng nên chưa chứng minh được tác dụng.
- Chế độ Retro, tay cầm, mở GOG Galaxy cùng lúc, và các bản khác 0.0.6.3.
