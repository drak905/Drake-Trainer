# Spelunky HD Trainer v1.0 (GOG) / Trainer Spelunky HD v1.0 (GOG)

Offline, single-player only. Do not use it while submitting leaderboard scores. / Chỉ dùng khi chơi offline, một người. Đừng gửi điểm lên bảng xếp hạng khi đang bật.

---

## English

### Install
1. Close the game.
2. Double-click `Install.bat` (it finds the GOG folder; or drag the game folder onto `Install.bat`).
3. Start the game from GOG as usual. Press **F9** to show or hide the trainer menu.

The installer adds only `dinput8.dll` and `SpelunkyTrainer.ini` to the game folder (the game later writes `SpelunkyTrainer.log`). It never edits `Spelunky.exe` or the `Data` folder. It refuses to install when `Spelunky.exe` is not one of the two known builds (original GOG gog-9, or gog-9 with the Vietnamese pack v1). A foreign `dinput8.dll` is saved as `dinput8.dll.pre-trainer.bak`. An existing `SpelunkyTrainer.ini` is kept.

The Vietnamese pack can be installed before or after the trainer.

### Uninstall
Double-click `Uninstall.bat`. It removes only the trainer files (and restores a saved `dinput8.dll.pre-trainer.bak`).

### Keys (all features start OFF; player 1, Adventure mode)
| Key | Feature |
|---|---|
| F9 | Show / hide menu |
| F1 | God mode: hearts locked at 20 and landing damage removed. Does NOT stop crush/embedded-in-rock deaths, and other instant deaths are untested |
| F2 | Add money (10000 per press; `add_money` in the ini) |
| F3 | Unlimited jump: press the jump key (Z by default, `jump_key` in the ini) again in the air |
| F4 | Unlimited money, bombs and ropes |
| F5 | Run speed x2 |
| F6 | Item radar (box at the bottom-left, you are the centre dot). Shows gold BARS only. Other treasure, chests, crates and the exit are not shown. The scan costs about 50 ms every 0.75 s |
| F7 | Refill hearts, bombs and ropes |
| F11 | Menu language: Vietnamese / English |

Keys can be changed in `SpelunkyTrainer.ini` (decimal virtual-key codes).

### Tested / not tested
Tested live (Windows, GOG gog-9, scratch copy and the real folder with the Vietnamese pack):
- Menu (F9), Vietnamese and English text (F11), F2 add money, F4 unlimited, F7 refill.
- F3 unlimited jump (height reached 94.0 -> 96.7 with 5 presses in the air).
- F5 speed x2 (step per frame 0.06 -> 0.12; stops at the same wall).
- F1: hearts stayed at 20 and a 6-tile fall landed without loss.
- F6: marker positions matched the 4 gold bars on the crates in Tutorial 1.
- Installer and uninstaller in a sandbox folder: both install orders with the Vietnamese pack, running twice, uninstall back to the base, a foreign `dinput8.dll` backup, a modified exe refused.

Not tested / known limits:
- F1 against a real enemy hit (the snake test was not conclusive), spikes, pits, lava, explosions, boss levels.
- Dying by crush or being embedded in rock still kills (confirmed: hp is set to 0 on a separate path).
- F6 gold nuggets, gems, chests, crates and the exit are not identified. The radar may show a few stale objects.
- Only tested in the Tutorial, not in a full Adventure run. Other game versions and the Steam version are not supported.
- Multiplayer, the daily challenge and the other modes are not supported.

---

## Tiếng Việt

### Cài đặt
1. Tắt game.
2. Bấm đúp `Install.bat` (tự tìm thư mục GOG; hoặc kéo thư mục game thả lên `Install.bat`).
3. Chạy game từ GOG như bình thường. Bấm **F9** để hiện/ẩn bảng trainer.

Trình cài chỉ thêm `dinput8.dll` và `SpelunkyTrainer.ini` vào thư mục game (game sẽ tự ghi thêm `SpelunkyTrainer.log`). Không sửa `Spelunky.exe` và thư mục `Data`. Trình cài từ chối nếu `Spelunky.exe` không phải một trong hai bản đã biết (GOG gog-9 gốc, hoặc gog-9 đã cài gói tiếng Việt v1). `dinput8.dll` của chương trình khác được lưu thành `dinput8.dll.pre-trainer.bak`. `SpelunkyTrainer.ini` đã có sẽ được giữ lại.

Có thể cài gói tiếng Việt trước hoặc sau trainer.

### Gỡ cài đặt
Bấm đúp `Uninstall.bat`. Chỉ xóa các tệp của trainer (và trả lại `dinput8.dll.pre-trainer.bak` nếu có).

### Phím (mọi tính năng mặc định TẮT; người chơi 1, chế độ Adventure)
| Phím | Tính năng |
|---|---|
| F9 | Hiện / ẩn bảng |
| F1 | Bất tử: khóa tim ở 20 và bỏ sát thương khi rơi. KHÔNG chặn chết do bị ép/kẹt vào đá; các kiểu chết tức thì khác chưa kiểm thử |
| F2 | Cộng tiền (10000 mỗi lần; chỉnh `add_money` trong ini) |
| F3 | Nhảy vô hạn: bấm lại phím nhảy (mặc định Z, chỉnh `jump_key` trong ini) khi đang ở trên không |
| F4 | Vàng, bom, dây vô hạn |
| F5 | Chạy nhanh x2 |
| F6 | Rađa vật phẩm (hộp góc dưới trái, chấm giữa là bạn). Chỉ hiện THỎI VÀNG. Kho báu khác, rương, thùng, lối ra chưa hiện. Mỗi lần quét tốn khoảng 50 ms, 0,75 giây một lần |
| F7 | Hồi đầy tim, bom, dây |
| F11 | Ngôn ngữ bảng: Tiếng Việt / Tiếng Anh |

Có thể đổi phím trong `SpelunkyTrainer.ini` (mã phím ảo dạng số thập phân).

### Đã kiểm thử / chưa kiểm thử
Đã chạy thật (Windows, GOG gog-9, bản thử riêng và thư mục thật có gói tiếng Việt):
- Bảng (F9), chữ tiếng Việt và tiếng Anh (F11), F2 cộng tiền, F4 vô hạn, F7 hồi đầy.
- F3 nhảy vô hạn (độ cao 94,0 -> 96,7 sau 5 lần bấm trên không).
- F5 tốc độ x2 (bước mỗi khung 0,06 -> 0,12; dừng ở cùng bức tường).
- F1: tim giữ ở 20 và rơi 6 ô không mất máu.
- F6: vị trí chấm khớp 4 thỏi vàng trên các thùng ở Tutorial 1.
- Trình cài/gỡ trong thư mục thử: cả hai thứ tự cài với gói tiếng Việt, chạy hai lần, gỡ về như ban đầu, sao lưu `dinput8.dll` lạ, từ chối exe đã bị sửa.

Chưa kiểm thử / giới hạn:
- F1 khi bị quái đánh thật (thử với con rắn chưa kết luận được), gai, hố, dung nham, nổ, màn trùm.
- Chết do bị ép/kẹt vào đá vẫn chết (đã xác nhận: tim bị đặt về 0 qua đường khác).
- F6 chưa nhận ra vàng cục, đá quý, rương, thùng, lối ra. Rađa có thể hiện vài vật cũ đã mất.
- Mới thử ở Tutorial, chưa chơi một lượt Adventure đầy đủ. Không hỗ trợ bản game khác và bản Steam.
- Không hỗ trợ nhiều người chơi, thử thách hằng ngày và các chế độ khác.
