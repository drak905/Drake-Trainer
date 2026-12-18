# Disco Elysium: The Final Cut — macOS Vietnamese Language Pack v1.2.1 (Gói Tiếng Việt)

Adds **Vietnamese (Tiếng Việt)** runtime translation, a native **TIẾNG VIỆT** language option in **Options → Language** (and **Secondary Language**), and uniform weight-matched Vietnamese TextMeshPro SDF glyph rendering to **Disco Elysium: The Final Cut** on **macOS Universal (`arm64` + `x86_64`)**.

> **Tóm tắt Tiếng Việt:**
> Giải nén -> **tắt game** -> nhấp đúp **`Install.command`** (hoặc `./install.sh`) -> mở game -> **Tiếng Việt tự động được chọn sẵn!**
> * Chọn trực tiếp **`TIẾNG VIỆT`** trong **Tùy chọn → Ngôn ngữ** (cũng hỗ trợ **Ngôn ngữ chuyển đổi**), hoặc nhấn **`F10`** / **`Cmd+Shift+V`** bất kỳ lúc nào để chuyển đổi tức thì **Tiếng Việt ↔ English**.
> * Việt hóa sẵn **854 mục giao diện, menu, tùy chọn, tạo nhân vật, 4 thuộc tính, 24 kỹ năng nội tâm, bảng nhân vật, HUD, nhật ký, túi đồ, tủ suy nghĩ, lưu/tải game, thông báo, mẹo chơi và báo giấy**, kèm **6 bộ phông động đồng bộ nét (`Barlow Semi Condensed` Light/Regular/Medium/Bold + `Spectral` Regular/Bold, SIL OFL 1.1, atlas `2048x2048`, `HideFlags.HideAndDontSave`)** hiển thị đủ toàn bộ **134/134** dấu thanh tiếng Việt với **nét chữ đồng nhất hoàn toàn** (không bị đậm bất thường các chữ `Ơ, Ớ, Ả, Ọ...`, 0 lỗi ô vuông `□`, và giữ nguyên hiệu ứng đảo màu/nền sáng tối của menu).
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
* `Contents/Resources/Data/DiscoElysiumVI/fonts/` — 6 static SIL OFL 1.1 fonts (`BarlowSemiCondensed-{Light,Regular,Medium,Bold}.ttf`, `Spectral-{Regular,Bold}.ttf`) + `OFL-BarlowSemiCondensed.txt` and `OFL-Spectral.txt`.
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

* **Text & menu hooks (`source/src/dvi_mac.c`)**: Injects `"Vietnamese"` (`"Tiếng Việt"`, code `"vi"`) into `Lockits/LanguagesNamesLockit`, hooks `LanguageListProvider.Init`, `LocalizationSettingsOption.InitializeDropdownOptions`, `SwitchableLocalizationSettingsOption.InitializeDropdownOptions`, `SettingsPersister.GetLanguageName`, `I2.Loc.LocalizationAssetBundlesManager` (redirecting bundle loads to `"english"` and blocking `"Vietnamese"` bundle unloads), `I2.Loc.LanguageSourceData.TryGetTranslation`, `I2.Loc.LocalizationManager.TryGetTranslation` / `HasLanguage` / `GetLanguageCode` / `GetSupportedLanguage` / `SetLanguageAndCode`, `TMPro.TMP_FontAsset.Awake`, `LocalizationUtils.GetLocalizedTMPFont`, `LocalizeTarget_TextMeshPro_{UGUI,Label}.DoLocalize`, plus `Coffee.UISoftMask.SoftMask.get_softMaskBuffer()` and `Coffee.UISoftMask.SoftMaskable.IMaterialModifier.GetModifiedMaterial()` (`21/21` hooks) so changing display resolution live automatically resyncs `_SoftMaskTex` across cached `SoftMaskable` / `StencilMaterial` instances instead of losing ScrollView/masked text.
* **Weight-Matched Dynamic TMP SDF Fonts & Native Fallback Redirect**: Builds 6 pre-warmed `2048x2048` 56pt single-page `SDFAA` `TMPro.TMP_FontAsset` instances from bundled **Barlow Semi Condensed** (`Light`, `Regular`, `Medium`, `Bold`) and **Spectral** (`Regular`, `Bold`) covering ASCII, Western European Latin, and all **134/134** Vietnamese diacritics, hardened with `HideFlags.HideAndDontSave` (`61`) so `Resources.UnloadUnusedAssets()` never evicts them. Each weight-matched font is inserted at index `0` of the matching stock Latin font's `m_FallbackFontAssetTable` (preserving CJK/Arabic/Cyrillic/Symbol fallbacks right after it), and printable Latin/Vietnamese codepoints are redirected via `m_CharacterLookupDictionary` while Vietnamese is active—eliminating bold diacritic mismatch while keeping every stock `Dobra`/`SinaNova` custom shader preset (`Atlas Inverting`, stencil highlights, tooltip `Spectral` styles) intact, and restoring stock lookup tables cleanly via `InitializeCharacterLookupDictionary()` when switching back to English.
* **Logs**: `~/Library/Application Support/com.zaumstudio.discoelysium/DiscoElysiumVI/disco_vi.log`.
* **Rebuild**:
  ```bash
  cd source
  python3 build.py    # -> out/UnityPlayer.dylib (Universal arm64 + x86_64)
  ```

*Engine & Licensing:* Proxy, hook, and `.po`/`.tsv` loader sources licensed under **AGPL-3.0**. Bundled fonts (`Barlow Semi Condensed` & `Spectral`) licensed under **SIL OFL 1.1**. *Disco Elysium* belongs to ZA/UM.
