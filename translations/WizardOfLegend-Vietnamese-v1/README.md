# Wizard of Legend — Vietnamese Language Pack (Tiếng Việt) v1.0.0

English first, Vietnamese below. / Tiếng Anh trước, tiếng Việt ở phía dưới.

## English

Adds **Vietnamese** as a new language to **Wizard of Legend** (Contingent99; Epic Games build, Unity 2022.3 **Mono**, Windows x64).
The new entry "Tiếng Việt" sits right after English in **Options > Language**.

Translated: all 225 menu/HUD texts, 204 spells (names, descriptions, enhanced texts), 314 relics, 18 outfits, all 192 dialogs and 109 speaker
names. 1,948 distinct English texts in total.

It is a BepInEx 5 plugin (Harmony). **No game file is modified**: `Assembly-CSharp.dll` (including the Backspace debug-menu patch), the asset bundles and
your saves stay untouched. Epic's "Verify" does not undo it. One script removes it.

### How it works

| Part | What it does |
|---|---|
| `WolVietnamese.dll` | Adds language number 10 ("Tiếng Việt") to the game's own language list, serves the six `*_vi.json` text files from `BepInEx\plugins\WolVietnamese\lang\` when the game asks for them, and gives the language the game's own NotoSans-Medium font (it has every Vietnamese letter) with tuned size multipliers. |
| `lang\*.json` | UITexts, SkillsInfo, ItemsInfo, OutfitsInfo, Dialog, Speakers in Vietnamese (same keys and structure as the English files in the game's `core` bundle). |
| BepInEx 5.4.23.3 | Mod loader. Installed only if the game does not have it yet. |

The game's save file `GameSettings.gs` **never** stores the Vietnamese language. The plugin keeps English there and remembers your choice in
`BepInEx\config\com.drake.wol.vietnamese.cfg`. So removing the plugin can never leave the game with an unknown language.

### Install

1. Unzip and **close the game**.
2. Double-click **`Install.bat`**. It finds the game by the Epic manifest, then in `EpicGames\WizardofLegend` (and similar folders) on every drive (E:, F:, ...). Manual:
   `powershell -ExecutionPolicy Bypass -File install.ps1 -GameDir "F:\EpicGames\WizardofLegend"`.
3. Start the game. **Options > Language**, press Right once from English: **Tiếng Việt**. The game returns to the title screen in Vietnamese and remembers it.

Re-running `Install.bat` is safe. An existing BepInEx is kept and reused.

### Uninstall

Close the game, double-click **`Uninstall.bat`**. It removes exactly the files listed in `WolVietnamese_install_manifest.txt`. BepInEx is removed only if this pack installed it and no other BepInEx mod is present.
Your saves and settings are not touched; the game opens in English.

### Compatible with the debug-menu patch

The pack does not write `Assembly-CSharp.dll`. The Backspace debug menu (God Mode, Max Difficulty, ...) keeps working; it is English only.
Tested builds: `Assembly-CSharp.dll` SHA-256 `31128C4F…E877` (with debug menu) and `19DDE25A…E138` (original).

### What stays in English

Text drawn inside images or prefabs, the logo, credits roll, the version label, the debug menu, key names on key icons, and a few texts written directly in code
(for example some error messages).

### Needs the Epic launcher

Wizard of Legend logs in to Epic Online Services with a token that only the Epic Games Launcher passes. Start the game from the launcher
(after "Locate existing install" for a moved game). Started directly it waits on a black screen. This is the game's own behaviour, with or without this pack.

### Troubleshooting

* No "Tiếng Việt" in the list: check `BepInEx\LogOutput.log`; it must contain `Wizard of Legend Vietnamese 1.0.0 loaded` and `game patches applied`. Make sure `winhttp.dll` and `doorstop_config.ini` sit next to `Wizard of Legend.exe`.
* After a game update or Epic "Verify": run `Install.bat` again.
* Text too big or too small somewhere: please report the screen. The size multipliers are in `source\plugin\WolVietnamese.cs` (class `Cfg`).

### Translation notes

Glossary and style: `source\translations\TRANSLATION_GUIDE.md` (player = "bạn"; relic = "di vật"; elements Lửa/Gió/Đất/Sét/Nước/Hỗn Loạn).
To improve wording edit a `source\translations\chunks\chunk_NN.out.json`, run `python source\tools\validate_chunk.py NN`, then `python source\tools\build_lang.py <lang folder>`.
Rebuild the plugin with `source\build.ps1` (.NET Framework `csc.exe`, shipped with Windows, and the game's `Managed` folder).

Fan-made, unofficial; not affiliated with Contingent99.

---

## Tiếng Việt

Gói này thêm **tiếng Việt** vào **Wizard of Legend** (Contingent99; bản Epic Games, Unity 2022.3 Mono, Windows x64). Mục "Tiếng Việt" nằm ngay sau English trong **Options > Language**.

Đã dịch: 225 dòng menu/giao diện, 204 phép (tên, mô tả, mô tả cường hóa), 314 di vật, 18 trang phục, 192 đoạn hội thoại và 109 tên nhân vật (tổng 1.948 câu khác nhau).

Đây là plugin BepInEx 5 (Harmony). **Không sửa file nào của game**: `Assembly-CSharp.dll` (kể cả bản vá menu debug phím Backspace), các gói asset và file lưu của bạn giữ nguyên. Epic "Verify" không làm mất bản dịch. Một script gỡ được toàn bộ.

### Cài đặt

1. Giải nén và **đóng game**.
2. Bấm đúp **`Install.bat`**. Script tự tìm game (manifest của Epic, rồi thư mục `EpicGames\WizardofLegend` trên mọi ổ đĩa, ví dụ E: và F:). Cài tay:
   `powershell -ExecutionPolicy Bypass -File install.ps1 -GameDir "F:\EpicGames\WizardofLegend"`.
3. Mở game từ Epic Games Launcher. Vào **Options > Language**, bấm phím phải một lần từ English: **Tiếng Việt**. Game quay về màn hình chính bằng tiếng Việt và nhớ lựa chọn.

### Gỡ cài đặt

Đóng game, bấm đúp **`Uninstall.bat`**. File lưu và cài đặt của bạn không bị đụng tới; game mở lại bằng tiếng Anh. Plugin không bao giờ ghi "tiếng Việt" vào `GameSettings.gs` (lựa chọn nằm trong `BepInEx\config\com.drake.wol.vietnamese.cfg`), nên gỡ plugin không làm hỏng game.

### Vẫn là tiếng Anh

Chữ nằm trong hình ảnh/prefab, logo, phần credits, nhãn phiên bản, menu debug (Backspace), tên phím trên biểu tượng phím và vài đoạn chữ viết cứng trong mã game.

### Lưu ý về Epic

Game đăng nhập Epic Online Services bằng token do Epic Games Launcher đưa vào. Hãy mở game từ launcher (sau khi chọn "Locate existing install" nếu bạn đã chuyển thư mục game). Mở trực tiếp file .exe sẽ đứng ở màn hình đen; đây là hành vi sẵn có của game.

### Sau khi game cập nhật

Chạy lại `Install.bat`.

Bản dịch của người hâm mộ, không chính thức, không liên kết với Contingent99.
