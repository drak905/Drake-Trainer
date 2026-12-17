# Disco Elysium: The Final Cut — macOS Vietnamese Language Pack v1.1.0 (Gói Tiếng Việt)

Adds **Vietnamese (Tiếng Việt)** runtime translation, a native **TIẾNG VIỆT** language option in **Options → Language** (and **Secondary Language**), and full Vietnamese TextMeshPro SDF glyph rendering to **Disco Elysium: The Final Cut** on **macOS Universal (`arm64` + `x86_64`)**.

> **Tóm tắt Tiếng Việt:**
> Giải nén -> **tắt game** -> nhấp đúp **`Install.command`** (hoặc `./install.sh`) -> mở game -> **Tiếng Việt tự động được chọn sẵn!**
> * Chọn trực tiếp **`TIẾNG VIỆT`** trong **Tùy chọn → Ngôn ngữ** (cũng hỗ trợ **Ngôn ngữ chuyển đổi**), hoặc nhấn **`F10`** / **`Cmd+Shift+V`** bất kỳ lúc nào để chuyển đổi tức thì **Tiếng Việt ↔ English**.
> * Việt hóa sẵn **854 mục giao diện, menu, tùy chọn, tạo nhân vật, 4 thuộc tính, 24 kỹ năng nội tâm, bảng nhân vật, HUD, nhật ký, túi đồ, tủ suy nghĩ, lưu/tải game, thông báo, mẹo chơi và báo giấy**, kèm 4 bộ phông động **Arial / Arial Bold / Georgia / Georgia Bold TMP SDF** (`HideFlags.HideAndDontSave`) hiển thị đủ toàn bộ 134 dấu thanh tiếng Việt (0 lỗi ô vuông `□`).
> * **Hỗ trợ chép thêm gói dịch cốt truyện (.po / .tsv ~1,08 triệu từ)**: chỉ cần chép file `.po` cộng đồng (như VNT93 / DiscoTranslator) vào thư mục `custom/` để Việt hóa toàn bộ ~80.000 dòng hội thoại!
> * Dùng chung hoàn toàn với **Trainer macOS** (cài hoặc gỡ theo bất kỳ thứ tự nào). Gỡ cài đặt bằng **`Uninstall.command`** (hoặc `./uninstall.sh`).

---

## 1. Install / Cài đặt

1. **Close Disco Elysium completely.**
2. Unzip `DiscoElysium-Vietnamese-macOS-v1.zip` anywhere.
3. Double-click **`Install.command`**, or run in Terminal:
   ```bash
   ./install.sh
   # Optional explicit game path (accepts folder or disco.app):
   ./install.sh "/Users/you/Games/DiscoElysium"
   ```
   > If macOS Gatekeeper blocks `Install.command`: Right-click → **Open**, or run `xattr -dr com.apple.quarantine . && ./install.sh`.
4. Launch **Disco Elysium** (Vietnamese is ON by default).
5. Press **`F10`** (or **`Cmd+Shift+V`**) at any time in-game to toggle between **Tiếng Việt** and **English** cleanly without restarting!

### What is installed / Thành phần cài đặt

* `Contents/Frameworks/UnityPlayer.dylib` — Universal re-export proxy (`LC_REEXPORT_DYLIB @loader_path/UnityPlayer.dylib.orig`); original `UnityPlayer.dylib` stays untouched as `UnityPlayer.dylib.orig`. Never modifies `GameAssembly.dylib` (Trainer).
* `Contents/Resources/Data/DiscoElysiumVI/ui_vi.tsv` — 854 verified Vietnamese UI, menu, skill & system translations.
* `~/Library/Application Support/com.zaumstudio.discoelysium/DiscoElysiumVI/custom/` — drop-in folder for external `.po` / `.tsv` full-dialogue translation packs.

---

## 2. Adding Full 1M-Word Story Dialogue Translation (.po / .tsv)

Because Disco Elysium's full script contains ~79,500 lines (~1.08 million words), this standalone macOS pack bundles the full UI/menus/skills/options/HUD/system translation out of the box and includes a high-speed UTF-16 `.po` & `.tsv` engine (`100,000+` entry capacity).

To also translate all story dialogues with a community Vietnamese translation (e.g., *Disco Elysium Việt hóa VNT93 / DiscoTranslator* `.po` file):

1. Download the community `.po` file (containing `msgctxt` / `msgid` / `msgstr`).
2. Copy the `.po` file into:
   ```
   ~/Library/Application Support/com.zaumstudio.discoelysium/DiscoElysiumVI/custom/
   ```
   *(Or inside `disco.app/Contents/Resources/Data/DiscoElysiumVI/custom/`.)*
3. Launch Disco Elysium — `.po` / `.tsv` entries in `custom/` load automatically at startup with higher priority than built-in entries.

---

## 3. Uninstall / Gỡ cài đặt

Close the game and double-click **`Uninstall.command`** (or run `./uninstall.sh`). It restores `UnityPlayer.dylib.orig` cleanly, removes `DiscoElysiumVI/` inside the app bundle, and leaves your `SaveGames/`, Trainer (`GameAssembly.dylib`), and any user `.po` files in `Application Support/.../custom/` untouched.

---

## 4. Technical Details & Rebuild

* **Text & menu hooks (`source/src/dvi_mac.c`)**: Injects `"Vietnamese"` (`"Tiếng Việt"`, code `"vi"`) into `Lockits/LanguagesNamesLockit`, hooks `LanguageListProvider.Init`, `LocalizationSettingsOption.InitializeDropdownOptions`, `SwitchableLocalizationSettingsOption.InitializeDropdownOptions`, `SettingsPersister.GetLanguageName`, `I2.Loc.LocalizationAssetBundlesManager` (redirecting bundle loads to `"english"` and blocking `"Vietnamese"` bundle unloads), plus `I2.Loc.LanguageSourceData.TryGetTranslation`, `I2.Loc.LocalizationManager.TryGetTranslation` / `HasLanguage` / `GetLanguageCode` / `GetSupportedLanguage` / `SetLanguageAndCode`, `TMPro.TMP_FontAsset.Awake`, `LocalizationUtils.GetLocalizedTMPFont`, and `LocalizeTarget_TextMeshPro_{UGUI,Label}.DoLocalize`.
* **Dynamic TMP SDF Fonts**: Builds 4 pre-warmed dynamic `TMPro.TMP_FontAsset` instances from `Arial.ttf`, `Arial Bold.ttf`, `Georgia.ttf`, and `Georgia Bold.ttf` (ASCII + all 134 Vietnamese diacritics), protects the source `Font`, `TMP_FontAsset`, `Material`, atlas `Texture2D`s, and `TMP_Settings` with `HideFlags.HideAndDontSave` (`61` / `DontUnloadUnusedAsset`) so `Resources.UnloadUnusedAssets()` never evicts them across scene transitions, and attaches matching serif/sans/bold fallbacks onto every `TMP_FontAsset`.
* **Logs**: `~/Library/Application Support/com.zaumstudio.discoelysium/DiscoElysiumVI/disco_vi.log`.
* **Rebuild**:
  ```bash
  cd source
  python3 build.py    # -> out/UnityPlayer.dylib (Universal arm64 + x86_64)
  ```

*Engine & Licensing:* Proxy, hook, and `.po`/`.tsv` loader sources licensed under **AGPL-3.0**. *Disco Elysium* belongs to ZA/UM.
