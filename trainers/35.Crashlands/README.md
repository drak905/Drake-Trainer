# Crashlands Trainer v1.0 (Epic Games build v100.0.164.0)

English first, Tiếng Việt bên dưới.

## English

A single-player trainer for Crashlands (Epic Games, GameMaker YYC). It is one file, `winmm.dll`, that the game loads at start. It has an in-game menu and hotkeys. Nothing in the game's own files is edited: `Crashlands.exe`, `data.win` and the language json files stay as they are, so it works next to the Vietnamese language pack.

### Install
1. Close Crashlands.
2. Double-click `Install.bat`. It finds the game folder, checks that `Crashlands.exe` is exactly v100.0.164.0 (SHA256 in `install.ps1`), and copies only `winmm.dll` into the game folder. A different build is refused and nothing is written.
3. **Start the game from the Epic Games launcher** as usual. The title screen shows "Crashlands Trainer v1.0 - press F10 for the menu".

### Uninstall
Close the game, double-click `Uninstall.bat`. It removes the trainer's `winmm.dll` and its `cl_*` files (settings and log) and puts back a `winmm.dll` that was there before, if any. It never touches the json language files or the `VietnamesePatch_backup` folder.

### Keys
| Key | Function |
|---|---|
| F10 or Insert | Show / hide the trainer menu |
| F1 | God mode (the game's own invincibility) |
| F2 | Heal |
| F3 | Add resources: the item and amount chosen in the menu (Crashlands has no money) |
| F4 | Unlimited items (using, crafting and building do not use items up) |
| F5 | No cooldown (weapons, gadgets, healing items) |
| F6 | Move speed x2 |
| F7 | Reveal the world map |
| F8 | Unlock all recipes |
| F9 | Teleport |

The game's own default keys are 1-5, Z, W A S D, C, B, H, M and I (checked in Settings > Controls), so no F-key clashes. The menu also lets you choose the item from a list or type an item id, switch the trainer's language (English / Tiếng Việt) and change the menu size.

### Please read
- **Hardcore saves:** every feature is switched off in a Hardcore save.
- **Synced stats and achievements:** cheats can raise stats and achievements that the game syncs online. Use it at your own risk.
- **Cheats change your save.** Items you add and recipes you unlock stay in the save after you uninstall. Back up `%LOCALAPPDATA%\Crashlands` first if you care about the save.
- **Single-player only.** The trainer never calls the game's online (`rumpus_*`, `eos_*`, `cloudsave_*`) functions. Do not use it in other players' games.
- **Only one game build is supported.** After a game update, the installer refuses. If the trainer is already installed, features whose hook point is missing do nothing; `cl_trainer.log` in the game folder lists what was found.
- Antivirus programs may flag any `winmm.dll` proxy. The full source and build script are in `source\`; `SHA256SUMS.txt` lists every file hash.

### Tested and not tested
Tested live on a scratch copy of the game (new game, tutorial ship): menu, God mode, Add resources, Move speed x2 (run distance went from 56 to 110 px for the same key hold), Unlock recipes, Teleport, hotkeys, the Vietnamese language pack loaded at the same time, the menu in both languages' fonts.
Not seen working live: Heal, Unlimited items, No cooldown, and the visible effect of Reveal map. The tutorial ship has no enemies, no damage and no usable consumables, so these could not be shown. They are installed and their hook points were found (hooks 4/4 in the log), but treat them as untested.

---

## Tiếng Việt

Trainer một người chơi cho Crashlands (bản Epic Games, GameMaker YYC). Chỉ có một tệp `winmm.dll` được game nạp khi khởi động, kèm menu trong game và phím tắt. Trainer không sửa tệp nào của game: `Crashlands.exe`, `data.win` và các tệp json ngôn ngữ giữ nguyên, nên dùng được cùng bản Việt hóa.

### Cài đặt
1. Đóng Crashlands.
2. Bấm đúp `Install.bat`. Tệp này tự tìm thư mục game, kiểm tra `Crashlands.exe` đúng bản v100.0.164.0 (SHA256 nằm trong `install.ps1`) rồi chỉ chép `winmm.dll` vào thư mục game. Bản khác sẽ bị từ chối và không ghi gì cả.
3. **Khởi động game từ Epic Games launcher** như bình thường. Màn hình chính hiện dòng "Crashlands Trainer v1.0 - press F10 for the menu".

### Gỡ cài đặt
Đóng game, bấm đúp `Uninstall.bat`. Nó xóa `winmm.dll` của trainer và các tệp `cl_*` (cài đặt, log), rồi trả lại `winmm.dll` cũ nếu trước đó có. Không đụng tới các tệp json ngôn ngữ hay thư mục `VietnamesePatch_backup`.

### Phím
| Phím | Chức năng |
|---|---|
| F10 hoặc Insert | Hiện / ẩn menu trainer |
| F1 | Bất tử (dùng cơ chế bất tử của game) |
| F2 | Hồi máu |
| F3 | Thêm tài nguyên: vật phẩm và số lượng chọn trong menu (Crashlands không có tiền) |
| F4 | Vật phẩm vô hạn (dùng, chế tạo, xây dựng không tốn vật phẩm) |
| F5 | Không hồi chiêu (vũ khí, gadget, vật phẩm hồi máu) |
| F6 | Tốc độ di chuyển x2 |
| F7 | Hiện bản đồ thế giới |
| F8 | Mở khóa mọi công thức |
| F9 | Dịch chuyển |

Phím mặc định của game là 1-5, Z, W A S D, C, B, H, M, I (đã xem ở Cài đặt > Điều khiển) nên không trùng phím F nào. Trong menu có thể chọn vật phẩm từ danh sách hoặc gõ mã vật phẩm, đổi ngôn ngữ trainer (English / Tiếng Việt) và đổi cỡ menu.

### Lưu ý
- **Bản lưu Hardcore:** mọi chức năng bị tắt trong bản lưu Hardcore.
- **Thống kê và thành tựu đồng bộ:** gian lận có thể làm tăng thống kê và thành tựu mà game đồng bộ lên mạng. Tự chịu rủi ro.
- **Gian lận thay đổi bản lưu.** Vật phẩm đã thêm và công thức đã mở vẫn còn trong bản lưu sau khi gỡ trainer. Hãy sao lưu `%LOCALAPPDATA%\Crashlands` nếu bạn quan tâm đến bản lưu.
- **Chỉ dùng khi chơi một mình.** Trainer không gọi hàm online của game (`rumpus_*`, `eos_*`, `cloudsave_*`). Đừng dùng trong game của người khác.
- **Chỉ hỗ trợ một phiên bản game.** Sau khi game cập nhật, trình cài đặt sẽ từ chối. Nếu đã cài, chức năng nào thiếu điểm hook sẽ không làm gì; `cl_trainer.log` trong thư mục game ghi lại những gì tìm thấy.
- Phần mềm diệt virus có thể báo nhầm bất kỳ `winmm.dll` proxy nào. Mã nguồn đầy đủ và script build nằm trong `source\`; `SHA256SUMS.txt` liệt kê mã băm từng tệp.

### Đã thử và chưa thử
Đã thử trực tiếp trên bản sao của game (game mới, phi thuyền hướng dẫn): menu, Bất tử, Thêm tài nguyên, Tốc độ x2 (quãng đường chạy tăng từ 56 lên 110 px với cùng thời gian giữ phím), Mở khóa công thức, Dịch chuyển, phím tắt, bản Việt hóa nạp cùng lúc.
Chưa thấy hoạt động trực tiếp: Hồi máu, Vật phẩm vô hạn, Không hồi chiêu và hiệu ứng nhìn thấy của Hiện bản đồ. Phi thuyền hướng dẫn không có kẻ địch, không gây sát thương và không có vật phẩm dùng được nên không thể chứng minh. Các chức năng này đã được cài và tìm thấy điểm hook (hooks 4/4 trong log), nhưng hãy coi là chưa kiểm chứng.
