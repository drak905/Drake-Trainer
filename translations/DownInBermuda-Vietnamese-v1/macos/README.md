# Down in Bermuda — macOS Vietnamese Language Pack v1.0.0 (Gói Tiếng Việt)

Adds **Vietnamese (Tiếng Việt)** to the macOS version of *Down in Bermuda* (Yak & Co, Epic Games Store build, Unity 6000.3.26f1 IL2CPP, Universal `arm64` + `x86_64`). It replaces the game's **Français (Canada)** entry in *Options -> Language* with **Tiếng Việt**.

* **All 400 texts of the game's own text database are translated**: story dialogue, menus, options, controls, credits, achievements, island names, and error messages.
* **No game binary is permanently modified.** This pack installs a `UnityPlayer.dylib` proxy (`LC_REEXPORT_DYLIB` -> `@loader_path/UnityPlayer.dylib.orig`) plus `BermudaVietnamese/strings_vi.tsv`. Uninstalling restores `UnityPlayer.dylib.orig` and brings back *Français (Canada)*.
* **Full coexistence with the macOS Trainer:** the Trainer proxies `GameAssembly.dylib`, while the Vietnamese pack proxies `UnityPlayer.dylib`. Both packs can be installed and uninstalled in **any order**.
* **Font:** uses the game's built-in `NotoSansCJK-Regular` while Vietnamese is active (so all 134 Vietnamese glyphs and tone marks render cleanly).

> Tóm tắt tiếng Việt: giải nén -> **tắt game** -> chạy **`Install.command`** (hoặc `./install.sh`) -> mở game bằng Epic Games Launcher -> vào **Options (Tùy chọn) -> Language**, chọn **Tiếng Việt** (ô trước đây là *Français (Canada)*). Game nhớ lựa chọn này.
> Gỡ cài đặt: chạy **`Uninstall.command`** (hoặc `./uninstall.sh`). Dùng chung hoàn toàn với **Trainer macOS**.

---

## 1. Install

1. **Close the game.**
2. Unzip `DownInBermuda-Vietnamese-macOS-v1.zip` anywhere.
3. Double-click **`Install.command`** (or in Terminal run `./install.sh` — auto-detects the game from Epic Games Launcher v2 data, Steam libraries, `~/Games`, or `/Applications`; or pass the path explicitly: `./install.sh "/Users/you/Games/DownInBermuda"`).
   > If macOS Gatekeeper blocks `Install.command` on first double-click: right-click -> **Open**, or run `xattr -dr com.apple.quarantine . && ./install.sh` inside the unzipped folder.
4. Start the game from the **Epic Games Launcher**.
5. Open **Options -> Language** and choose **Tiếng Việt** (the slot right after *français (France)*). The choice is saved by the game and persists across restarts.

Only these items are placed in the game folder (listed in `DownInBermuda_Vietnamese_macOS_install_manifest.txt`, SHA-256 verified):

```
Contents/Frameworks/UnityPlayer.dylib   (proxy + translator; original backed up as UnityPlayer.dylib.orig)
BermudaVietnamese/strings_vi.tsv        (the 400 translated texts: category, id, text)
```

## 2. Uninstall / Revert

Close the game and run **`Uninstall.command`** (or `./uninstall.sh`). It restores `UnityPlayer.dylib.orig` and removes `BermudaVietnamese/` and `bermuda_vi.log`. Trainer files (`GameAssembly.dylib` / `GameAssembly.dylib.orig`) and your saves are never touched.

## 3. Troubleshooting

* **Log:** `bermuda_vi.log` in the game folder (or `~/Library/Application Support/DownInBermudaVietnamese/bermuda_vi.log` if the game folder is read-only). A healthy start contains `installed 7/7 hooks` and `PlatformLanguage.FrenchCanadian = 55`.
* **Edit translations:** `BermudaVietnamese/strings_vi.tsv` (`category<TAB>id<TAB>text`, `\n` = new line) can be edited directly without rebuilding.

## 4. Rebuild

```bash
cd source
python3 build.py                   # -> out/UnityPlayer.dylib (Universal arm64 + x86_64)
python3 tools/build_pack.py        # -> updates payload/, SHA256SUMS.txt, and packages/DownInBermuda-Vietnamese-macOS-v1.zip
```

Credits: *Down in Bermuda* belongs to Yak & Co. This is an unofficial fan localisation containing no game assets.
