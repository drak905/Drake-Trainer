# Snake Core Trainer + Vietnamese v1

For **Snake Core 1.6.1 for Windows**, GOG build `59858667114583676`. The package contains both the trainer and Vietnamese UI. It uses the Java runtime already included with the GOG game.

## Install and play

1. Close Snake Core. Extract the portable ZIP to a writable folder.
2. Run **Install.bat**. The installer looks for the GOG installation. Enter the game folder containing `Snake Core.exe` if prompted. From a terminal, you can specify it with `Install.bat -GamePath "D:\Games\Snake Core"`.
3. Launch **Snake Core.exe** normally. Use **F11** to show or hide the in-game menu and **F12** to switch between English and Vietnamese during play.
4. To restore the original launcher configuration, close the game and run **Uninstall.bat**. You can use the same `-GamePath` argument.

| Key | Action |
| --- | --- |
| F1 | God mode. Blocks squad damage, hazard deaths, and self-collision failure. Walls stop the squad until you turn. Mission objectives and timers still apply. |
| F2 | Add 500 Plasma credits. Use during a run or on the upgrade screen. |
| F3 | Unlimited Plasma. Refills the balance to 9,999 while active. |
| F4 | Persistent pickups. Ground pickups stay until collected and an acquired shield does not expire while enabled. |
| F5 | Double squad movement speed. |
| F6 | Show the pickup map. Yellow dots mark active pickups, green marks batteries, and cyan marks your squad. |
| F7 | Heal all surviving squad members during a mission. |
| F11 | Toggle the trainer menu. |
| F12 | Switch the game and trainer UI between English and Vietnamese. |

Trainer effects start off on launch. Plasma awarded by the trainer is ordinary game currency and can be saved with the run. Snake Core has no player-controlled jump. Vietnamese covers the game’s built-in text bundle and selected hardcoded menus and HUD labels. Some hardcoded mission narrative, tutorial, and settings text remains in English.

## Cài đặt và sử dụng

1. Thoát game và giải nén gói ZIP.
2. Chạy **Install.bat**. Nếu được hỏi, nhập đường dẫn thư mục chứa `Snake Core.exe`.
3. Mở game. Nhấn **F12** để chuyển sang tiếng Việt và **F11** để ẩn hoặc hiện menu trainer.
4. Muốn gỡ bản vá, thoát game và chạy **Uninstall.bat**.

**F1** bất tử · **F2** thêm 500 Plasma · **F3** Plasma vô hạn · **F4** duy trì vật phẩm và khiên · **F5** tốc độ gấp đôi · **F6** bản đồ vật phẩm · **F7** hồi máu cả đội.

## Rebuild

From this directory, run `python build.py "D:\Games\Snake Core\Snake Core.jar" SnakeCore-Trainer-Vietnamese-v1.zip` with Python 3 and JDK 21. The builder verifies the JAR SHA-256 and the bytecode hook sites. The installer creates the overlay JAR from deltas applied to local game classes, validates the resulting class hashes, and backs up the launcher JSON. Noto Sans is distributed under the SIL Open Font License included in the package.
