# Moonlighter - Vietnamese language pack (v1)

Adds **Tiếng Việt** to the language list of Moonlighter (GOG build 1.14.37.14). No game file is edited:
the pack is a BepInEx 5 plugin that adds Vietnamese to the game's own language system in memory when the game starts.
Any text that has no Vietnamese translation falls back to English, so nothing breaks.

> Tiếng Việt: xem phần "Hướng dẫn tiếng Việt" bên dưới.

## What you get
- A 14th language, **Vietnamese**, at the end of Options > Game > Language.
- About 3,370 game texts translated: menus, options, tutorial, items, recipes, bestiary, quests, townspeople, notes, endings, and the Wanderer DLC and mobile texts. The two credits texts stay English (names only).
- The game's own pixel font **Fairfax** is used for Vietnamese (it has every Vietnamese letter), so the look stays like the original. This pack does not ship any font.
- Works together with the Moonlighter Offline Trainer pack (they share one BepInEx loader; install and uninstall in any order).

## Install
1. Close the game (and GOG Galaxy if it is running).
2. Double-click **Install.bat**. It finds the game from the GOG registry or common folders. If it cannot, drag the game folder (the one with `Moonlighter.exe`) onto the window.
3. Start the game. Open **Options > Game > Language** and pick **Tiếng Việt** (the last entry).

The installer checks the game files by hash and refuses any build other than GOG 1.14.37.14. It installs the BepInEx loader only if it is missing and records what it added.

## Uninstall
Double-click **Uninstall.bat**. It sets the saved language back to English (`options.ini` is backed up first and the backup is checked by hash), removes the plugin, and removes the loader only if no other plugin is left.

## Notes and limits
- Text drawn inside pictures (logo, some signs) stays English.
- Some long Vietnamese lines may be a little tight in small boxes; the pack lists which texts are over the game's length hint in `source\over_max.txt`.
- Needs GOG Galaxy closed only if you test saves by hand; the game itself does not need Galaxy.
- If the game gets an update, the installer will refuse it until a new pack is made.

## Credits
- Plugin and translation: Drake-Trainer project.
- Font: Fairfax by Kreative Software, SIL Open Font License 1.1 (already part of the game; not redistributed here).
- BepInEx 5.4.23.3 (LGPL-2.1) and HarmonyX (MIT) are redistributed unchanged in the loader part of the pack.

## Hướng dẫn tiếng Việt
**Cài đặt**
1. Đóng game (và GOG Galaxy nếu đang chạy).
2. Bấm đúp **Install.bat**. Nếu không tự tìm thấy game, kéo thư mục game (thư mục có `Moonlighter.exe`) thả vào cửa sổ.
3. Mở game, vào **Options > Game > Language** (Tùy chọn > Trò chơi > Ngôn ngữ) và chọn **Tiếng Việt** (mục cuối cùng).

**Gỡ cài đặt:** bấm đúp **Uninstall.bat**. Bản gỡ sẽ đặt lại ngôn ngữ đã lưu về English, sao lưu `options.ini` trước, rồi xóa plugin.

**Lưu ý:** gói này không sửa tệp nào của game, chỉ hỗ trợ bản GOG 1.14.37.14. Chữ nằm trong hình ảnh (logo, biển hiệu) vẫn là tiếng Anh. Câu nào chưa dịch sẽ hiện tiếng Anh.
