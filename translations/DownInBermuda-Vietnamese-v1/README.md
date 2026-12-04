# Down in Bermuda — Vietnamese Language Pack v1.0.0 (Gói Tiếng Việt)

Adds **Vietnamese (Tiếng Việt)** to the PC version of *Down in Bermuda* (Yak & Co, Epic Games Store build, Unity 6000.3.26f1 IL2CPP, Windows x64).
It takes over the game's **Français (Canada)** entry in *Options → Language*, which becomes **Tiếng Việt**.

* **All 400 texts of the game's own text database are translated**: story dialogue, menus, options, controls, credits, achievements, island names, error messages.
* **No game file is modified.** The pack is a `winmm.dll` proxy that loads with the game, forwards every `winmm` function to the real Windows DLL and
  replaces text in memory only. Uninstalling removes exactly what was installed, and *Français (Canada)* is back.
* Works together with the *Down in Bermuda Trainer* pack (that one uses `version.dll`, this one uses `winmm.dll`); install and uninstall them in any order.
* Font: the game's own `NotoSansCJK-Regular` is used while Vietnamese is active (the game's normal font Futura has no Vietnamese tone marks). No font file is added.

> Tóm tắt tiếng Việt: giải nén thư mục này ở bất kỳ đâu → **tắt game** → chạy **`Install.bat`** → vào game:
> **Options (Tùy chọn) → Language**, chọn **Tiếng Việt** (ô trước đây là Français (Canada)). Game nhớ lựa chọn này.
> Gỡ cài đặt: chạy **`Uninstall.bat`** (ô đó trở lại thành Français (Canada)).

## Install (on any computer that has the game)

1. Unzip this folder anywhere (for example the Desktop).
2. **Close the game.**
3. Double-click **`Install.bat`**.
   * It finds the game automatically (Epic Games launcher data, Steam libraries, common game folders on every drive).
   * If it cannot, it asks for the folder that contains `DowninBermuda.exe`. You can also run
     `powershell -ExecutionPolicy Bypass -File install.ps1 -GameDir "E:\EpicGames\DownInBermuda"`.
4. Start the game (Epic Games launcher — the game needs its normal Epic sign-in; the pack never touches it).
5. Open **Options → Language** and press **Tiếng Việt**. The choice is saved by the game and stays after a restart.

Installing is safe to repeat. These files are copied into the game folder and listed in `DownInBermuda_Vietnamese_install_manifest.txt`
(every copy is verified by SHA-256):

```
winmm.dll                               (proxy + translator; an existing foreign winmm.dll is saved as winmm.dll.pre-vi)
BermudaVietnamese\strings_vi.tsv        (the 400 translated texts: category, id, text)
```

## Uninstall / revert

Close the game and run **`Uninstall.bat`**. It deletes exactly the manifest files and restores a previous `winmm.dll` if there was one.
*version.dll* and the trainer files are never touched. If the game was set to Vietnamese, the same slot shows Canadian French afterwards; pick any language you like in *Options → Language*.
Verifying the game files in the Epic launcher is harmless (no original file was changed).

## Notes

* **The language slot is shared with Français (Canada).** While the pack is installed, the Canadian French text is not available. A PC whose system language is
  Canadian French with the game on its default language will show Vietnamese. Uninstall to get Canadian French back. Français (France) is untouched.
* Vietnamese is longer than English; a few boxes may look tight. Text drawn inside pictures (the logo, some art) stays English. Names (Milton, Quack, Kraken, Bermuda …) and the credits' people names stay as they are.
* The game must be the tested build: `GameAssembly.dll` SHA-256 `04CC5F6E6F54423BA2E41CFF23C37193486B869561A8AE5B5A7BC55DCC05A418`.
  On another build the installer warns. The pack finds every function by name through the game's own il2cpp API and skips what it cannot find, so the worst case is "no Vietnamese".
* Antivirus tools sometimes flag any `winmm.dll` proxy ("DLL hijack" heuristics). It is a false positive; the full C source is in `source\src`. Add the game folder to the exclusions if needed.
* Another mod's `winmm.dll` cannot be used at the same time (it is backed up and restored on uninstall).
* Single-player only; nothing online, no DRM, no anti-cheat is touched.

## Troubleshooting

* Log: `bermuda_vi.log` in the game folder. A healthy start contains `installed 7/7 hooks` and `PlatformLanguage.FrenchCanadian = 55`.
* Vietnamese does not appear → check the log for `hook ... FAILED` / `method not found` (different game build) and that `BermudaVietnamese\strings_vi.tsv` exists.
* Text shows boxes instead of letters → the log line `font: Noto = ...` is missing; the game's NotoSansCJK font was not found.
* The game may need OneDrive running if your save folder is on OneDrive (an unrelated game behaviour).

## How it works (for modders)

* The game stores all text in one `TextDatabase` ScriptableObject (`resources.assets`, 400 entries in 15 categories, 15 languages; ids are unique per category).
* Hooks (MinHook, addresses taken at run time from the il2cpp API, never hard-coded): `TextDatabase.GetText(category, id)`,
  `SystemDataContainerBase.GetLanguage/SetLanguage` and `PlatformManagerBase.GetLanguage` (to know the chosen language),
  `OptionsScreen.refreshLanguageButtons/refreshText` (button label), `UnityEngine.UI.Text.set_text` (font swap Futura → NotoSansCJK).
* `source\` holds the C source, `build.py` (needs Python, `ziglang`, `pefile`, MinHook), the translation tables and the scripts that parsed the text database.
  Edit `BermudaVietnamese\strings_vi.tsv` (`category<TAB>id<TAB>text`, `\n` = new line) to change wording; no rebuild is needed.

## Credits and license

* Translation: LLM-assisted EN→VI localisation with a fixed glossary and automatic validation (escapes, placeholders).
* Hooking: [MinHook](https://github.com/TsudaKageyu/minhook) (BSD-2-Clause), statically linked.
* *Down in Bermuda* belongs to Yak & Co. This is an unofficial fan localisation that contains no game assets.
