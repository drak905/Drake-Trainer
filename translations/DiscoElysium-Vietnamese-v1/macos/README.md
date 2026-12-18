# Disco Elysium: The Final Cut — macOS Vietnamese Language Pack v1.3.0 (Gói Tiếng Việt 100%)

Adds **100% full-game Vietnamese (Tiếng Việt)** runtime translation (**79,558 built-in entries** across **UI, menus, items, thoughts, tasks, Collage Mode, and all 1,501 story conversations / ~1.13M words**), a native **TIẾNG VIỆT** language option in **Options → Language** (and **Secondary Language**), and uniform weight-matched Vietnamese TextMeshPro SDF glyph rendering to **Disco Elysium: The Final Cut** on **macOS Universal (`arm64` + `x86_64`)**.

> **Tóm tắt Tiếng Việt:**
> Giải nén -> **tắt game** -> nhấp đúp **`Install.command`** (hoặc `./install.sh`) -> mở game -> **Tiếng Việt 100% tự động được chọn sẵn!**
> * Chọn trực tiếp **`TIẾNG VIỆT`** trong **Tùy chọn → Ngôn ngữ** (cũng hỗ trợ **Ngôn ngữ chuyển đổi**), hoặc nhấn **`F10`** / **`Cmd+Shift+V`** bất kỳ lúc nào để chuyển đổi tức thì **Tiếng Việt ↔ English**.
> * **Việt hóa sẵn 100% toàn bộ trò chơi (`79.558` mục tích hợp sẵn, nạp <90ms khi khởi động)**:
>   * **`ui_vi.tsv` (`5.718` mục)**: Toàn bộ menu, tùy chọn, tạo nhân vật, 4 thuộc tính, 24 kỹ năng nội tâm, hồ sơ nhân vật, HUD, tên địa điểm, vật phẩm, tủ suy nghĩ, nhiệm vụ/nhật ký, tên nhân vật & giọng nội tâm (`Não Bò Sát Cổ Đại`, `Hệ Viền`...), thông báo, mẹo chơi, báo giấy, danh đề (credits) và **Collage Mode** (`CollageModeLockit`).
>   * **`dialogue_vi.tsv` (`73.840` mục)**: Toàn bộ **1.501 hội thoại cốt truyện** (`Dialogue Text`), lời thoại thay thế (`Alternate1..4`) và chú giải độ khó kỹ năng (`tooltip1..10`).
> * Hiển thị bằng **6 bộ phông động đồng bộ nét (`Barlow Semi Condensed` Light/Regular/Medium/Bold + `Spectral` Regular/Bold, SIL OFL 1.1, atlas `2048x2048`, `HideFlags.HideAndDontSave`)** đủ **134/134** dấu thanh tiếng Việt với nét chữ đồng nhất (không bị đậm bất thường chữ `Ơ, Ớ, Ả, Ọ...`, 0 lỗi ô vuông `□`, giữ nguyên hiệu ứng đảo màu/nền sáng tối và tự đồng bộ lại `_SoftMaskTex` khi đổi độ phân giải trực tiếp).
> * Hỗ trợ ghi đè tùy biến bằng file `.po` / `.tsv` cá nhân đặt trong thư mục `custom/` (ưu tiên cao hơn từ điển mặc định).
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
* `Contents/Resources/Data/DiscoElysiumVI/ui_vi.tsv` — 5,718 UI, menu, option, actor, item, thought, task, skill, newspaper, credit & Collage Mode translations.
* `Contents/Resources/Data/DiscoElysiumVI/dialogue_vi.tsv` — 73,840 full story dialogue, alternate line, and skill-check tooltip translations covering all 1,501 conversations.
* `Contents/Resources/Data/DiscoElysiumVI/fonts/` — 6 static SIL OFL 1.1 fonts (`BarlowSemiCondensed-{Light,Regular,Medium,Bold}.ttf`, `Spectral-{Regular,Bold}.ttf`) + `OFL-BarlowSemiCondensed.txt` and `OFL-Spectral.txt`.
* `~/Library/Application Support/com.zaumstudio.discoelysium/DiscoElysiumVI/custom/` — optional drop-in folder for custom `.po` / `.tsv` overrides.

---

## 2. Custom Overrides (.po / .tsv)

Because **100% of the game (`79,558` entries)** is already translated out of the box, no extra download is needed. If you ever want to customize specific lines or load an alternate translation pack, drop any `.po` (`msgctxt` / `msgid` / `msgstr`) or `.tsv` file into:

```
~/Library/Application Support/com.zaumstudio.discoelysium/DiscoElysiumVI/custom/
```
*(Or inside `disco.app/Contents/Resources/Data/DiscoElysiumVI/custom/`.)* Entries in `custom/` take higher priority than built-in dictionaries.

---

## 3. Uninstall / Gỡ cài đặt

Close the game and double-click **`Uninstall.command`** (or run `./uninstall.sh`). It restores `UnityPlayer.dylib.orig` cleanly, removes `DiscoElysiumVI/` inside the app bundle, resets Settings language index `>= 13` back to `0` (`English`), and leaves your `SaveGames/`, Trainer (`GameAssembly.dylib`), and any user files in `Application Support/.../custom/` untouched.

---

## 4. Technical Details & Rebuild

* **Text, dialogue, Collage & font hooks (`source/src/dvi_mac.c` + `dvi_dict.c`)**: Pre-reserves hash table slots (`dvi_dict_reserve(131072)`) and loads all `79,558` built-in entries in `~80ms`; injects `"Vietnamese"` (`"Tiếng Việt"`, code `"vi"`) into `Lockits/LanguagesNamesLockit`; hooks `LanguageListProvider.Init`, `LocalizationSettingsOption.InitializeDropdownOptions`, `SwitchableLocalizationSettingsOption.InitializeDropdownOptions`, `SettingsPersister.GetLanguageName`, `I2.Loc.LocalizationAssetBundlesManager` (redirecting bundle loads to `"english"` without unloading them), `I2.Loc.LanguageSourceData.TryGetTranslation`, `I2.Loc.LocalizationManager` (`TryGetTranslation`, `HasLanguage`, `GetLanguageCode`, `GetSupportedLanguage`, `SetLanguageAndCode`), `TMPro.TMP_FontAsset.Awake`, `LocalizationUtils.GetLocalizedTMPFont`, `LocalizeTarget_TextMeshPro_{UGUI,Label}.DoLocalize`, `Coffee.UISoftMask` (`SoftMask.get_softMaskBuffer`, `SoftMaskable.IMaterialModifier.GetModifiedMaterial`), `CollageMode.Scripts.Localization.CollageLocalization.GetTranslation`, and `Sunshine.ConversationLogger.OnConversationStart` (`23/23` hooks).
* **Weight-Matched Dynamic TMP SDF Fonts & Native Fallback Redirect**: Builds 6 pre-warmed `2048x2048` 56pt single-page `SDFAA` `TMPro.TMP_FontAsset` instances from bundled **Barlow Semi Condensed** (`Light`, `Regular`, `Medium`, `Bold`) and **Spectral** (`Regular`, `Bold`) covering ASCII, Western/Central European Latin, and all **134/134** Vietnamese diacritics, hardened with `HideFlags.HideAndDontSave` (`61`) so `Resources.UnloadUnusedAssets()` never evicts them.
* **Logs**: `~/Library/Application Support/com.zaumstudio.discoelysium/DiscoElysiumVI/disco_vi.log`.
* **Rebuild**:
  ```bash
  cd source
  python3 build.py    # -> out/UnityPlayer.dylib (Universal arm64 + x86_64)
  ```

*Engine & Licensing:* Proxy, hook, and `.po`/`.tsv` loader sources licensed under **AGPL-3.0**. Bundled fonts (`Barlow Semi Condensed` & `Spectral`) licensed under **SIL OFL 1.1**. *Disco Elysium* belongs to ZA/UM.
