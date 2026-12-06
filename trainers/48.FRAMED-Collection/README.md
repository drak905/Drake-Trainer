# FRAMED Collection — Offline Trainer v1 (Bilingual EN + VI)

Portable native x86 `version.dll` proxy trainer for **FRAMED Collection** (GOG build `59864470185306663` / `TimeDateStamp 0x5B483FE0`, single-player offline). Zero vanilla game files are modified; coexists cleanly with `FramedCollection-Vietnamese-v1`.

## Hotkeys / Phím tắt

| Key | English | Tiếng Việt |
|---|---|---|
| `F1` | **God Mode (No Fail)** — clears `didFail` so hazards/cops do not reset playback | **Bất tử (Không thua)** — giữ nhân vật không bị thua khi chạm cảnh sát/bẫy |
| `F2` | **Unlock All Chapters** — unlocks all chapters across active game and saves progress | **Mở khóa tất cả chương** — mở toàn bộ chương chơi & ảnh sưu tầm |
| `F3` | **Unlock All Panels** — removes padlocks & fixed/pinned panel restrictions | **Mở khóa mọi khung** — gỡ bỏ khóa và khung cố định |
| `F4` | **Free Edit Anytime** — drag/rearrange panels even during playback | **Kéo thả khung mọi lúc** — chỉnh sửa khung cả khi đang chạy cảnh |
| `F5` | **Playback Speed Multiplier** — cycles `1.0x -> 2.0x -> 3.0x -> 4.0x -> 0.5x` | **Tốc độ phát** — xoay vòng `1.0x -> 2.0x -> 3.0x -> 4.0x -> 0.5x` |
| `F6` | **Panel ID & Lock ESP** — draws crisp bounds, `#ID`, status tag & bottom HUD | **Hiện ID & trạng thái khung** — hiển thị khung, `#ID` và trạng thái |
| `F7` | **Instant Win Level** — completes the active scene immediately | **Thắng màn ngay** — hoàn thành cảnh hiện tại |
| `F8` | **Previous Level** — jumps to the previous scene in active game | **Màn trước** — lùi về cảnh trước |
| `F9` | **Next Level** — jumps to the next scene in active game | **Màn tiếp** — chuyển sang cảnh kế tiếp |
| `F10` | **Native Fast-Forward Toggle** — toggles the engine's built-in fast-forward | **Tua nhanh mặc định** — bật/tắt chế độ tua nhanh gốc của game |
| `F11` / `Insert` | **Show / Hide Trainer Overlay** | **Ẩn / Hiện menu công cụ** |
| `F12` | **Toggle Menu Language (EN / VI)** | **Đổi ngôn ngữ menu (EN / Tiếng Việt)** |

## Install / Cài đặt (Portable)

1. Extract this archive anywhere (not inside the game folder).
2. Close **FRAMED Collection** if running.
3. Double-click **`Install.bat`** (auto-detects GOG ID `1974250642` & common folders, or drag your `FRAMED Collection` folder onto `Install.bat`).
   - CLI / scriptable install:
     `powershell -NoProfile -ExecutionPolicy Bypass -File .\Install.ps1 -GameDir "E:\GOGGalaxy\FRAMED Collection" -Quiet`
4. Launch the game normally. Settings persist in `bin\FramedTrainer.ini` when changed.

## Uninstall / Gỡ cài đặt

- Double-click **`Uninstall.bat`** (or pass `-GameDir` to `Uninstall.ps1`). Removes only `bin\version.dll`, `bin\FramedTrainer.{ini,log}`, and `FramedTrainer_install_manifest.txt`.

## Rebuild from Source (Optional)

Includes full C++ source (`source\src\`), `source\build.py`, and vendored `MinHook` + `Dear ImGui` under `source\third_party\`:

```powershell
python source\build.py --clean
```
