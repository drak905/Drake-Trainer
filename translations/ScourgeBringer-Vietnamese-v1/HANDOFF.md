# ScourgeBringer Vietnamese Pack v1 - Handoff

**Status: complete and published in this repo.** The portable pack, its source,
the release ZIP and selected continuation evidence are committed under:

- `translations/ScourgeBringer-Vietnamese-v1/` - portable pack (30 files,
  including `README.md`, `Install.bat`, `Uninstall.bat`, `payload/` and
  `source/`) plus this `HANDOFF.md` and `evidence/`.
- `packages/ScourgeBringer-Vietnamese-v1.zip` - release ZIP (30 entries inside a
  top-level `ScourgeBringer-Vietnamese-v1\` folder).

Repo integration for this pack:

- `README.md` - localization pack count updated to 39 and a ScourgeBringer row
  added after Wonder Boy.
- Site - `index.html` has a ScourgeBringer translation card (36 cards total);
  `assets/js/app.js` has `STR.vi.tr_scourgebringer`; `data/trainers.json` marks
  ScourgeBringer `hasTranslation: true` with `translationName`, `pack` metadata
  and the `Has Translation` tag; the offline fallback inside `assets/js/app.js`
  was re-synced from `data/trainers.json` with the same JSON formatting as
  `tools/sync-site-fallback.py` and CRLF line endings preserved (`python` was
  not installed on the build machine, so a Node equivalent was used).
- `trainers/23.ScourgeBringer/` and `packages/ScourgeBringer-Trainer-v1.zip` were
  not modified.
- `translations/ScourgeBringer-Vietnamese-v1/.gitattributes` sets `* -text` so
  Git does not convert line endings in this folder; the pack files (LF) and
  `SHA256SUMS.txt` stay byte-exact on any checkout.

Read `README.md` (Vietnamese + English) for the user-facing description. This
document is for the next developer/agent: what is verified, what is not, the
exact state of the real installation on this machine, how to reproduce the
build, and where the evidence lives.

---

## 1. What was built

- **Game:** ScourgeBringer (Windows PC, Native AOT, MonoGame/FNA-style engine).
  The real test install is `D:\EpicGames\Scourgebringer`.
- **Language slot:** the game has a fixed language list, so Vietnamese replaces
  the **Italiano** slot (`IT`) and labels itself **Tiếng Việt** inside the
  catalog. Other languages are untouched.
- **Catalog:** all **1,268 entries** in 9 sections (104, 89, 62, 263, 90, 104,
  298, 129, 129) are translated in `source/VI.json`. `source/EN.json` is the
  original English catalog. Terminology/translation rules are in
  `source/TRANSLATION_GUIDE.md`. The translation was machine-assisted and
  reviewed entry-by-entry (including the 169 entries identical to English and
  2 long English strings that were audited and accepted), not proofread by a
  native speaker.
- **Baked labels (UI text drawn into XNB textures):**
  - `Content\common_2.xnb` - **23 labels** (main menu, pause menu, in-game
    labels, realm names, "press any button"). Layout: `source/baked-menu-vi.json`.
  - `Content\common_3.xnb` - **9 labels** (controls diagram). Layout:
    `source/controls-vi.json`.
  - `Content\feedback.xnb` - **11 labels** (F1 feedback overlay mask). Layout:
    `source/feedback-vi.json`.
  - All baked words were rendered with hinted GDI Tahoma via
    `source/tools/render-gdi-words.ps1`, composited onto the original atlases,
    LZ4-recompressed, and verified byte-exact by XNB decode/re-encode
    round-trip. Logos, backgrounds and shared promo art in `common_2.xnb` were
    intentionally left unchanged.
- **settings.ini:** set `Language=IT` and `HDFont=True`. The High definition
  font covers all 98 Vietnamese characters; the Pixelated font is missing many.
- **Installer / uninstaller:** portable Windows PowerShell 5.1 only
  (`Install.bat` / `Uninstall.bat`). Owns exactly 4 files + `settings.ini`,
  preflights payload/target/backup hashes before writing, keeps each original
  as `*.VANILLA` (settings backup `settings.ini.ScourgeBringerVI.VANILLA`),
  supports upgrade from the earlier 9-label pack through
  `*_installed_sha256` in `ScourgeBringerVI.install.json`, verifies restored
  hashes, and restores `settings.ini` only if it still has `Language=IT` and
  `HDFont=True`. It never touches `ScourgeBringer.exe`, DLLs, fonts or saves.

### Hashes

| Item | SHA-256 |
| --- | --- |
| ZIP `packages/ScourgeBringer-Vietnamese-v1.zip` (904,869 bytes) | `DB2DD3B8926FB8F2501936894349BCBD971C62BA7B4BE9F7C6A2FB59D4F8BD76` |
| `payload/IT` (23,456 bytes, gzip) | `7A9943C0D983622AC8AB463B96686A8383E5B406101DE3458FBD21C3552DA740` |
| Decoded Vietnamese catalog (raw 65,046 bytes) | `C83DA48AD3E32F39C4DCCB8A79C5BA26A07F7B26E1ABC6828A56C447B797E335` |
| `payload/common_2.xnb` | `154953A0D2E3DDD2DB04028BA395ED0338DE3F55160078CA3F631C0D15A2247F` |
| `payload/common_3.xnb` | `C5F2E75B098D729827214551D52A97D34A6AA9A0CF224D315013A586001D99E0` |
| `payload/feedback.xnb` | `A7BFC30764F7A10ED13C42AED6B533A4A3AC77219E6FA0EA48C2BA44F7C7EF24` |
| Original `Content\Localizations\IT` | `7CBF807CFB9719E42EF25B6252CF79C347A4DD24E5C3F22B523E89D8CA085F43` |
| Original `Content\common_2.xnb` | `932B28BF03A72CE79D5987EC1143168A6FDB33AABAEFF3E30088DE64814E77C5` |
| Original `Content\common_3.xnb` | `A46E709EBEFDE8A87B9251535850289AE64D264068113568196716794BC34E42` |
| Original `Content\feedback.xnb` | `A9A75DCCFC7D3F9C7EE6F70168788725BE25921ACAF6FFC34A01820C2B670240` |
| Original `Content\Localizations\EN` (gzip, 21,201 bytes) | `AE13850C98B66C20797AB2D15639059A1157988B42A4501E9390C4CFCB103F9E` |
| Original decoded English catalog (raw 49,169 bytes) | `AA055D23D8EE27788BA60206A0D45C6912CBBC5F133F72617CB4E15C7E2EB6DB` |

`patch.json` records `built_at: 2026-12-23T02:15:04.486Z`, `entry_count: 1268`,
`sections: 9` and the payload/vanilla hashes above. The pack's
`SHA256SUMS.txt` lists 29 files and all 29 verify. The ZIP was extracted to
`work\zip-verify-final` during validation: all 30 files match `dist\` and pass
`SHA256SUMS.txt`.

---

## 2. Verification status

### Verified live in the real game (`D:\EpicGames\Scourgebringer`)

Live control used `work\live-keys.ps1` + `work\live-shot.ps1`; clean crops are
in `evidence/live/screenshots/` (raw captures stay in the dev workspace because
they contain unrelated desktop windows).

| Screen | What was seen | Evidence |
| --- | --- | --- |
| Main menu | `TIẾP TỤC`, `CÀI ĐẶT`, `TÁC GIẢ`, `THOÁT`, Discord promo `Tham gia Discord của chúng tôi` | `01-main-menu.png`, `02-continue-selected.png` |
| Settings | `CÀI ĐẶT`; tabs `Trò chơi / Đồ họa / Âm thanh / Điều khiển / Trợ năng`; `Ngôn ngữ = Tiếng Việt`; Vietnamese option rows (`Rung màn hình`, `Rung`, `Hiển thị thống kê khi thua cuộc`, `Xem lại đoạn mở đầu`, `Đồng hồ trong game`, `Thông báo thử thách`, `Quay lại`) | `03-settings-language.png` |
| Pause menu in Cây Ngân Vang | `TIẾP TỤC`, `CÀI ĐẶT`, `LƯU VÀ THOÁT` | `04-pause-menu.png` |
| Continue / loading + hub | Clicking Continue reached the loading screen and the Cây Ngân Vang hub; walking with `D` worked | `02-continue-selected.png` (selection), `05-hub.png` |
| Process memory | `KEBAB SÊN`, `Cửa Ngõ Chằng Chịt`, `Tiếng Việt` found as UTF-16 in the running process via `scan-process-memory.ps1` | dev workspace only (not archived), script kept in `evidence/dev-tools/` |

### Verified offline only (NOT live-captured)

- `common_3.xnb` **controls diagram** (9 labels) - verified by XNB decode/encode
  round-trip, pixel checks and enlarged previews
  (`evidence/previews/common_3-vi-controls.png`,
  `common_3-vi-controls-5x.png`).
- `feedback.xnb` **F1 feedback overlay** (11 labels) - verified by mask pixel
  checks and composite previews (`evidence/previews/feedback-vi.png`,
  `feedback-vi-full-6x.png`).
- The other Settings tabs, a full combat run, dialogue scenes, other realms,
  credits, and other game builds were not checked live.
- OCR of every other texture found no additional baked labels, but OCR is not
  a substitute for checking every scene by eye.

### How the pack itself was validated

- `node tools\validate-translation.js --allow-identical` passed 1268/1268
  entries, all section counts, number/symbol/line-break parity; 0 errors.
- All JSON files parse; catalog encode/decode round-trips byte-for-byte.
- Font check: all 98 distinct Vietnamese characters have metrics and real
  pixels in `highdef.fnt` / `highdef_00.xnb`.
- ZIP extracted and verified byte-for-byte against `dist\` (30/30 files) and
  `SHA256SUMS.txt` (29/29).
- End-to-end from the extracted final ZIP on a scratch game copy
  (`work\test-game`, `work\test-profile`): fresh install -> idempotent reinstall
  -> uninstall, all exit code 0. The 4 files and `settings.ini` returned to
  their original hashes byte-exact; no `*.VANILLA`, manifest or settings backup
  was left behind.
- Real install upgrade from the earlier 9-label pack succeeded in place and
  kept the original `*.VANILLA` backups (see section 4).

---

- **Fixed (post-audit TDD pass):**
  - Replaced GDI Tahoma in `common_2.xnb` with a custom crisp Vietnamese pixel font (`source/tools/pixel-font.js`) so all 23/23 labels fit strictly inside their exact vanilla sprite rectangles (`overflowPixels = 0`; fixed `THOÁT` clipping, `TIẾP TỤC`/`CÀI ĐẶT` diacritic clipping, `save-and-exit` `y1: 1803 -> 1802`, `press-any-button` `y1: 142 -> 139`, `realm-unknown`, `realm-living-walls`, `map`).
  - Rendered both `BẮN` labels in `common_3.xnb` with the pixel font so breve + acute stay clearly separated.
  - Adjusted `feedback.xnb` layout (`press-left` `placeX: 112 -> 116`, `keycap` `x: 144 -> 148`, `press-right` `placeX: 159 -> 162`) so `btn-write` keeps a solid white >= 1 px right border.
  - Fixed `SCORGEBRINGER_DIR` typo -> `SCOURGEBRINGER_DIR` in `common.ps1` and made `install.ps1` preserve `settings_original_language` / `settings_original_hdfont` from `settings.ini.ScourgeBringerVI.VANILLA` on reinstall/upgrade.
  - Removed `evidence/vanilla-originals/` from the public repo (avoid redistributing original game files).
  - Automated TDD suites added under `evidence/dev-tools/`: `verify-pack.js` (**51/51 pass**) and `verify-installer.ps1` (**11/11 pass**).
  - Identified the "pink spinner hang": launching `ScourgeBringer.exe` directly opens `epicgames.com / Request for permission` (EOS OAuth) in a browser tab behind the game window and waits until approved.

## 3. Open issue: fresh live capture awaits Epic OAuth approval

Earlier live captures (kept in `evidence/live/screenshots/`) were taken with the legacy GDI build and remain useful for catalog verification (`03-settings-language.png`), while the pink spinner (`06-relaunch-pink-spinner-hang.png`) was reproduced and traced to the browser tab `epicgames.com / Request for permission` opened when launching `ScourgeBringer.exe` directly.

To capture the fixed pixel-font build live:

- Approve the Epic OAuth tab (or launch via Epic Games Launcher), then capture the main menu (`THOÁT`, `TIẾP TỤC`, `CÀI ĐẶT`, `TÁC GIẢ`), pause menu (`LƯU VÀ THOÁT`), controls diagram (`common_3.xnb`) and F1 feedback overlay (`feedback.xnb`).
- Do not play on the real save/profile if `0.sav` must stay untouched.

---

## 4. State of the real install on this machine (do not disturb casually)

Verified read-only at handoff time; no `ScourgeBringer` process was running.

- Installed files in `D:\EpicGames\Scourgebringer`:
  - `Content\Localizations\IT` = payload hash `7A9943...`; `IT.VANILLA` = original
    `7CBF80...`
  - `Content\common_2.xnb` = payload `D45784...`; `common_2.xnb.VANILLA` =
    original `932B28...`
  - `Content\common_3.xnb` = payload `85E60A...`; `common_3.xnb.VANILLA` =
    original `A46E70...`
  - `Content\feedback.xnb` = payload `CD7C59...`; `feedback.xnb.VANILLA` =
    original `A9A75D...`
  - `Content\Localizations\ScourgeBringerVI.install.json` (1,911 bytes, SHA-256
    `C3D8A407E705DD5F008032B5EB65C18A85BAA00D75E682E37E2824957F1C7D24`)
- Profile `%USERPROFILE%\AppData\LocalLow\Flying Oak Games\ScourgeBringer`:
  - `settings.ini` (506 bytes, SHA-256 `D9F36023...`) has `Language=IT`,
    `HDFont=True`, `ResolutionWidth=1280`, `ResolutionHeight=720`,
    `FullScreenMode=No`.
  - `settings.ini.ScourgeBringerVI.VANILLA` (509 bytes, SHA-256 `4603DEA3...`)
    contains the true original settings: `Language=EN`, `HDFont=False`.
  - Manifest note: on this upgraded real install the manifest's
    `settings_original_language` / `settings_original_hdfont` fields say
    `IT` / `True` because they were read from the already-patched settings at
    upgrade time, while the existing `.VANILLA` backup was kept (it holds the
    real original `EN` / `False`). The uninstaller restores from the backup and
    checks the current settings values (`Language=IT`, `HDFont=True`), so
    uninstall still restores the true original. Fresh installs on a scratch
    copy record `EN`/`False` correctly.
- **Save side effect:** during the earlier live Continue test the game
  autosaved. `0.sav` stayed 599 bytes but its modification time changed (now
  `2026-12-23 10:01:11` local, SHA-256
  `34E1F9305AE38DC62BE834E650E4B330926A79533C6E1881B41F80A3DC34C2D1`). Neither
  installer nor uninstaller reads or writes `0.sav`; do not enter gameplay on
  the real profile if you need the save untouched.
- The original development workspace still exists at
  `D:\Developer\ScourgeBringer-Vietnamese` with the full scratch copy, raw
  screenshots, extracted textures, `node_modules`, and old artifacts. Beware:
  `work\pre-upgrade\install.json.old` and old `zip-final` / `zip-check` copies
  contain **stale hashes** (`A73B1A30...`, `7016AE6B...`); treat only the files
  in this repo, `dist\` and the real game files above as current.

---

## 5. Live-test helpers and screenshot hygiene

Scripts are in `evidence/live/`:

- `live-keys.ps1` - DPI-aware key/mouse helper. Examples:
  - `powershell -ExecutionPolicy Bypass -File evidence\live\live-keys.ps1 -Keys "DOWN,DOWN,ENTER" -Wait 2`
  - `-Keys "UP:120,ENTER:80"`, `-X 640 -Y 500 -Click`, `-Click -Right`, `-Focus`.
  It calls `SetProcessDPIAware`, focuses the `ScourgeBringer` process, and taps
  real scan codes.
- `live-shot.ps1` - brings the game window topmost and captures the primary
  screen. **Its default `-Out` points to
  `D:\Developer\ScourgeBringer-Vietnamese\work\live-shot.png`; always pass an
  explicit `-Out`.** Use `-NoClick -Wait 1` to capture without clicking.
- `live-crop.ps1` - crop/zoom helper. Raw captures at `1707x960` have the game
  window at `X=8..1292, Y=0..766` (title bar `Y=2..44`, client `1280x720` at
  `X=11..1290, Y=45..764`). For a clean `1283x765` game-window image:

  ```powershell
  powershell -ExecutionPolicy Bypass -File evidence\live\live-crop.ps1 `
    -In <raw.png> -Out <clean.png> -X 8 -Y 0 -W 1283 -H 765
  ```

  Always check the raw capture dimensions first (`[Drawing.Image]::FromFile`),
  because `live-shot.ps1` captures the whole primary display and different
  display scaling/resolution changes the coordinates.
- Raw captures include unrelated editor/chat windows on the right. Publish only
  cropped game-window images, as done in `evidence/live/screenshots/`.

---

## 6. Rebuilding from source

The pack's tools are the exact scripts used to build the release, but they
contain hard-coded absolute paths from the development workspace. You can either
recreate that layout or edit the constants.

### Expected layout

```
D:/Developer/ScourgeBringer-Vietnamese/
  tools/                          # pack source/tools/* + evidence/dev-tools/*
  work/
    npmtest/node_modules/         # pngjs 7.0.0, lz4js 0.2.0
    json/EN.json
    translations/section-0..8.json
    baked-menu-vi.json
    controls-vi.json
    feedback-vi.json
    TRANSLATION_GUIDE.md
    real-common_2.original.xnb
    real-common_3.original.xnb
    real-feedback.original.xnb
    gdi-menu-words.json / .png
    gdi-controls-words.json / .png
    gdi-feedback-words.json / .png
    textures/                     # output dir; must exist
    common_2-vi.xnb, common_3-vi.xnb, feedback-vi.xnb   # produced by patch scripts
  dist/ScourgeBringer-Vietnamese-v1/
```

Populate `work/` from the repo:

- `source/EN.json` -> `work/json/EN.json`
- `evidence/translation-inputs/translations/section-0..8.json` ->
  `work/translations/`
- `source/baked-menu-vi.json`, `source/controls-vi.json`,
  `source/feedback-vi.json`, `source/TRANSLATION_GUIDE.md` -> `work/`
- `evidence/vanilla-originals/common_2.xnb` ->
  `work/real-common_2.original.xnb` (same for `common_3`, `feedback`)
- `evidence/rebuild-inputs/gdi-*` -> `work/` (see caveats below)
- copy `source/tools/*` to `tools/`; optionally add the three helper scripts
  from `evidence/dev-tools/` (`extract-xnb-textures.js`, `ocr-image.ps1`,
  `scan-process-memory.ps1`)

Dependencies: `pngjs` and `lz4js` (`npm install` in a scratch dir or copy
`work/npmtest/node_modules` from this machine). `lz4js` is required by
`xnb.js`; `pngjs` by the atlas scripts, `bmfont-render.js`,
`extract-xnb-textures.js`. `@napi-rs/canvas` is listed in
`evidence/dev-tools/package.json` from an earlier experiment but is not
referenced by the final tools. Absolute `require(...)` paths point at
`D:/Developer/ScourgeBringer-Vietnamese/work/npmtest/node_modules/...`; edit
them if you use another directory.

### Rebuild steps (from the directory above)

1. Ensure `work/textures` exists.
2. Regenerate the GDI word sheets (Tahoma, hinted). The published atlases were
   built with these GDI sheets (`--gdi` for the menu):
   ```powershell
   powershell -ExecutionPolicy Bypass -File tools\render-gdi-words.ps1 `
     -Config work\baked-menu-vi.json -OutSheet work\gdi-menu-words.png -OutManifest work\gdi-menu-words.json
   powershell -ExecutionPolicy Bypass -File tools\render-gdi-words.ps1 `
     -Config work\controls-vi.json -OutSheet work\gdi-controls-words.png -OutManifest work\gdi-controls-words.json
   powershell -ExecutionPolicy Bypass -File tools\render-gdi-words.ps1 `
     -Config work\feedback-vi.json -OutSheet work\gdi-feedback-words.png -OutManifest work\gdi-feedback-words.json
   ```
   The checked-in GDI manifests/sheets in `evidence/rebuild-inputs/` can be
   copied to `work/` instead if you want the exact published pixels. Note the
   menu manifest's `sheet` field contains the absolute path
   `D:\Developer\ScourgeBringer-Vietnamese\work\gdi-menu-words.png`, and
   `patch-menu-atlas.js` reads `gdiManifest.sheet`; regenerating updates that
   path, or edit the field.
3. Patch the three atlases:
   ```powershell
   node tools\patch-menu-atlas.js --gdi
   node tools\patch-controls-atlas.js
   node tools\patch-feedback-atlas.js
   ```
   - `patch-menu-atlas.js` reads its input from
     `${game}/Content/common_2.xnb.VANILLA` if present, else
     `${game}/Content/common_2.xnb` with `game = D:/EpicGames/Scourgebringer`.
     If your game is elsewhere, edit `game`/`input` to point at
     `work/real-common_2.original.xnb`; never let it read an already-patched
     file. Without `--gdi` it uses the game's BMFont
     (`Content/Fonts/highdef.fnt` + `work/textures/highdef_00.png`) and will
     produce a different atlas; the release used `--gdi`.
   - `patch-controls-atlas.js` and `patch-feedback-atlas.js` prefer
     `work/real-common_3.original.xnb` / `work/real-feedback.original.xnb`.
   - They write `work/common_2-vi.xnb`, `work/common_3-vi.xnb`,
     `work/feedback-vi.xnb` and preview PNGs under `work/textures/`.
4. Validate the translation (needs `work/json/EN.json`,
   `work/translations/section-*.json`, and the game's
   `Content/Fonts/highdef.fnt` for the glyph check):
   ```powershell
   node tools\validate-translation.js --allow-identical
   ```
5. Build the package (re-encodes `payload/IT` with .NET-compatible gzip
   header, copies atlases to `payload/`, refreshes `source/`, writes
   `patch.json` and `SHA256SUMS.txt`):
   ```powershell
   node tools\build-package.js
   ```
   `build-package.js` will overwrite `patch.json` (`built_at` changes) and
   `SHA256SUMS.txt`; payload/atlas bytes should stay identical if inputs and
   GDI/font versions match. Tahoma/GDI rendering can vary slightly across
   Windows versions, so compare the resulting payload hashes with `patch.json`.
   If only the catalog is needed, the standalone codec can do:
   ```powershell
   node source\tools\loc-tool.js encode source\VI.json payload\IT --gzip
   ```
6. Re-create the release ZIP with a top-level `ScourgeBringer-Vietnamese-v1\`
   folder containing the 30 pack files (for example
   `Compress-Archive -Path dist\ScourgeBringer-Vietnamese-v1 -DestinationPath ScourgeBringer-Vietnamese-v1.zip -Force`),
   then compute its new SHA-256 and update `README.md`, `HANDOFF.md` and the
   repo's package copy if the bytes changed.

Notes:

- `evidence/translation-inputs/sections/` and `IT-vanilla.json` /
  `decoded/` are reference inputs; `build-package.js` only reads
  `work/json/EN.json` and `work/translations/section-*.json` plus the layout
  JSONs.
- Other tools in `tools/` for reference: `check-font.js` (98-glyph check against
  `Content/Fonts/highdef_00.xnb` + `highdef.fnt`), `bmfont-render.js` (BMFont
  path for non-GDI menu builds), `xnb.js` (XNB texture codec, LZ4 via `lz4js`),
  `loc-tool.js` (catalog codec).
- `extract-xnb-textures.js` extracts `Content/common_*.xnb` and
  `Content/feedback.xnb` to `work/textures/`; it does not process
  `Content/Fonts/highdef_00.xnb` (use `xnb.js` if you need
  `work/textures/highdef_00.png` for the non-GDI path).
- If you change payload bytes or script behavior, bump the pack/version or at
  minimum update `patch.json`, `SHA256SUMS.txt`, ZIP, pack `README.md`,
  `HANDOFF.md`, the repo `README.md` table and site metadata as appropriate,
  and run the scratch install/reinstall/uninstall test again.

---

## 7. Evidence

`evidence/README.md` is the detailed index. Summary:

- `evidence/live/` - `live-keys.ps1`, `live-shot.ps1`, `live-crop.ps1` and six
  clean game-window screenshots (`01-main-menu.png` through
  `06-relaunch-pink-spinner-hang.png`).
- `evidence/previews/` - enlarged previews of the patched `common_2`,
  `common_3` and `feedback` labels.
- `evidence/ocr/` - OCR audits of all extracted textures, `common_2` tiles and
  opaque text boxes.
- `evidence/translation-inputs/` - 9 source sections, 9 translation sections,
  original decoded Italian JSON and raw decoded `EN.txt` / `IT.txt`.
- `evidence/vanilla-originals/` - byte-exact original `IT`, `common_2.xnb`,
  `common_3.xnb`, `feedback.xnb`.
- `evidence/rebuild-inputs/` - GDI word-sheet manifests and PNGs.
- `evidence/dev-tools/` - `extract-xnb-textures.js`, `ocr-image.ps1`,
  `scan-process-memory.ps1`, `package.json`.
- `evidence/SHA256SUMS.txt` - SHA-256 for all 53 evidence files (excluding
  itself). The pack's own `SHA256SUMS.txt` still lists only the 29 pack files.

Excluded on purpose: raw screenshots with unrelated desktop windows, the large
scratch game copy (`work/game-scratch`, `work/test-game`, ...), `node_modules`,
extracted 2048x2048 texture dumps, old `pre-upgrade` / `zip-check` artifacts
with stale hashes, and a stale draft preview.

---

## 8. Suggested next steps

1. Verify the repo push and remote commit; nothing else is required for the
   pack to be usable.
2. Optional but valuable: resolve the relaunch pink-spinner hang on a scratch
   copy and, if the game launches, live-capture the controls diagram
   (`common_3.xnb`) and F1 feedback overlay (`feedback.xnb`), plus the other
   Settings tabs, dialogue/combat, and remaining realms. Update the "verified /
   not verified" sections in `README.md` and this `HANDOFF.md` with what you
   find.
3. Optional: if you change any pack file, rebuild and re-verify as in section 6
   and refresh the release ZIP hash in the repo docs/site metadata.
4. Do not run gameplay on the real profile if the save state matters; do not
   overwrite the real game's `*.VANILLA` backups or `settings.ini` backup.
