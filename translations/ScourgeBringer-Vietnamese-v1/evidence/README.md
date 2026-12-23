# ScourgeBringer Vietnamese Pack v1 - Evidence Index

Selected continuation evidence for `translations/ScourgeBringer-Vietnamese-v1/`.
This is a sanitized subset of the original development workspace
(`D:\Developer\ScourgeBringer-Vietnamese`); large scratch/game copies and
`node_modules` were left behind. See `../HANDOFF.md` for status, the verification
matrix, rebuild instructions and caveats.

All paths below are relative to this `evidence/` directory. `SHA256SUMS.txt`
in this directory covers every file here except itself.

## live/

| File | What it is |
| --- | --- |
| `live/live-keys.ps1` | DPI-aware key/mouse helper for the real game window (`-Keys "UP,DOWN,ENTER:ms"`, `-X -Y -Click [-Right]`, `-Wait`, `-Focus`). Uses real scan codes and attaches thread input for foreground focus. |
| `live/live-shot.ps1` | Topmost full-screen capture helper. `-Out` defaults to the original workspace path, so always pass an explicit `-Out`. |
| `live/live-crop.ps1` | Crop/zoom helper (`-In -Out -X -Y -W -H -Scale`). |
| `live/screenshots/01-main-menu.png` | Clean game-window crop of `work/live-check6.png`: main menu with `TIẾP TỤC`, `CÀI ĐẶT`, `TÁC GIẢ`, `THOÁT` and the Vietnamese Discord promo. |
| `live/screenshots/02-continue-selected.png` | Clean game-window crop of `work/live-click-continue.png`: `TIẾP TỤC` highlighted on the main menu while clicking Continue. |
| `live/screenshots/03-settings-language.png` | Clean game-window crop of `work/live-game-settings.png`: `CÀI ĐẶT`, tabs `Trò chơi / Đồ họa / Âm thanh / Điều khiển / Trợ năng`, `Ngôn ngữ = Tiếng Việt`, Vietnamese option rows, `ESC Quay lại`. |
| `live/screenshots/04-pause-menu.png` | Clean game-window crop of `work/live-hub-esc4.png`: pause menu in Cây Ngân Vang (`TIẾP TỤC`, `CÀI ĐẶT`, `LƯU VÀ THOÁT`). |
| `live/screenshots/05-hub.png` | Clean game-window crop of `work/live-hub-talk.png`: Cây Ngân Vang hub. |
| `live/screenshots/06-relaunch-pink-spinner-hang.png` | Clean game-window crop of `work/live2-click.png`: blank purple loading screen with the small pink spinner at lower right, captured on a relaunch attempt after the first live session. This documents the unresolved hang; it is not proof that the pack causes it. |

### How the screenshots were cropped

Raw captures were `1707x960` and included unrelated editor/chat windows on the
right, so raw captures are intentionally **not** published. In the raw captures
the ScourgeBringer window occupies `X=8..1292, Y=0..766`: title bar `Y=2..44`,
game client `1280x720` at `X=11..1290, Y=45..764`, left border `X=8..10`, and a
2 px translucent border on the right. The published crops use:

```powershell
powershell -ExecutionPolicy Bypass -File live\live-crop.ps1 `
  -In <raw 1707x960 capture> -Out <screenshot.png> `
  -X 8 -Y 0 -W 1283 -H 765
```

That keeps the title bar and full 1280x720 game client (`1283x765`) and drops
the translucent right/bottom border so no pixels from windows behind the game
remain. The raw captures and all other screenshots stay in the development
workspace; do not publish raw captures.

## previews/

All previews are generated from the patched assets, not live captures.

| File | What it shows |
| --- | --- |
| `previews/common_2-vi-menu-row-8x.png` | 4x zoom of the fixed pixel-font menu/pause row in `common_2.xnb` (strictly inside vanilla `y=1088..1098`). |
| `previews/common_2-vi-quit-save-8x.png` | 6x zoom of the fixed pixel-font `LƯU VÀ THOÁT` label (`y=1792..1802`). |
| `previews/common_2-vi-realms-4x.png` | 3x zoom of all 8 fixed pixel-font realm names (`y=1440..1451`). |
| `previews/common_2-vi-pab-6x.png` | 6x zoom of the fixed pixel-font `NHẤN BẤT KỲ NÚT NÀO` (`y=132..139`). |
| `previews/common_3-vi-controls.png` | Patched controls diagram crop from `common_3.xnb` (1x, 9 labels; `BẮN` uses crisp pixel glyphs). |
| `previews/common_3-vi-controls-5x.png` | Same controls diagram at 5x zoom for diacritic checks. |
| `previews/feedback-vi.png` | Patched `feedback.xnb` raw 256x64 mask (white on transparent, so it looks faint on a light background). |
| `previews/feedback-vi-full-6x.png` | 6x composite of the F1 feedback overlay labels on a dark background, showing all 11 replaced labels with fixed spacing. |

A stale draft preview (`menu-vi-preview.png`, which still had older wording such
as `GHI NHẬN`) was intentionally excluded.

## ocr/

Windows OCR audits produced with `dev-tools/ocr-image.ps1`:

| File | Purpose |
| --- | --- |
| `ocr/ocr-textures.txt` | Text pass over every `Content` texture extracted from XNB to look for overlooked baked labels. |
| `ocr/ocr-common2-tiles.txt` | Text pass over the individual tiles of `common_2.png`. |
| `ocr/ocr-common2-opaque-boxes.txt` | OCR boxes (`x y w h text`) of opaque label regions in `common_2.png`, used to locate language rows and word rectangles. |

OCR output is noisy by nature (accented/pixel fonts), so it was used only to
find candidate regions; final rectangles were checked against pixels and
rendered previews.

## translation-inputs/

| Path | What it is |
| --- | --- |
| `translation-inputs/sections/section-0.json` .. `section-8.json` | Extracted English source entries for each of the 9 catalog sections (`id` + `text`, counts 104/89/62/263/90/104/298/129/129). |
| `translation-inputs/translations/section-0.json` .. `section-8.json` | Vietnamese translations keyed by entry id. These are the exact inputs consumed by `build-package.js`. |
| `translation-inputs/IT-vanilla.json` | Decoded original Italian catalog (for reference/terminology). |
| `translation-inputs/decoded/EN.txt`, `decoded/IT.txt` | Raw decoded catalog dumps (length-prefixed strings with control bytes) used during format reverse engineering. |

Final decoded catalogs (`EN.json`, `VI.json`) and the layout configs
(`baked-menu-vi.json`, `controls-vi.json`, `feedback-vi.json`) are already in
`../source/` with the pack.

## vanilla-originals/ (removed from public repo)

Original game files (`IT`, `common_2.xnb`, `common_3.xnb`, `feedback.xnb`) were removed from this public repository to avoid redistributing copyrighted game assets. Expected SHA-256 hashes remain recorded below and in `../patch.json`:

| File | Game path | Size | SHA-256 |
| --- | --- | ---: | --- |
| `IT` | `Content\Localizations\IT` | 22,581 | `7CBF807CFB9719E42EF25B6252CF79C347A4DD24E5C3F22B523E89D8CA085F43` |
| `common_2.xnb` | `Content\common_2.xnb` | 283,752 | `932B28BF03A72CE79D5987EC1143168A6FDB33AABAEFF3E30088DE64814E77C5` |
| `common_3.xnb` | `Content\common_3.xnb` | 369,170 | `A46E709EBEFDE8A87B9251535850289AE64D264068113568196716794BC34E42` |
| `feedback.xnb` | `Content\feedback.xnb` | 2,488 | `A9A75DCCFC7D3F9C7EE6F70168788725BE25921ACAF6FFC34A01820C2B670240` |

## rebuild-inputs/

GDI-hinted word sheets (Tahoma via `Windows.Forms.TextRenderer`) and their JSON
manifests generated by `render-gdi-words.ps1` from the layout configs in
`../source/`:

| Files | Config | Manifest / sheet |
| --- | --- | --- |
| `gdi-menu-words.json`, `gdi-menu-words.png` | `baked-menu-vi.json` (23 labels) | menu sheet |
| `gdi-controls-words.json`, `gdi-controls-words.png` | `controls-vi.json` (9 labels) | controls sheet |
| `gdi-feedback-words.json`, `gdi-feedback-words.png` | `feedback-vi.json` (11 labels) | feedback sheet |

Caveats:

- The menu manifest stores an absolute `sheet` path
  (`D:\Developer\ScourgeBringer-Vietnamese\work\gdi-menu-words.png`), and
  `patch-menu-atlas.js` reads `gdiManifest.sheet`. Regenerate the sheet with
  `render-gdi-words.ps1 -OutSheet <new path> -OutManifest <new path>` (or edit
  that field) in a new workspace.
- The controls/feedback patch scripts read `work/gdi-controls-words.png` and
  `work/gdi-feedback-words.png` directly; the manifests supply glyph metrics.

## dev-tools/

Tools used alongside the build that were not shipped inside the pack's
`source/tools/`:

| File | Purpose |
| --- | --- |
| `dev-tools/extract-xnb-textures.js` | Decodes `Content\common_*.xnb` and `Content\feedback.xnb` to PNGs under `work/textures` (hard-coded paths; needs `pngjs`). It does not decode `Content\Fonts\highdef_00.xnb`; when the non-`--gdi` menu path is used, extract that with `xnb.js` or pass `--gdi`. |
| `dev-tools/ocr-image.ps1` | Windows.Media.Ocr wrapper (`-Path <png> [-Boxes]`). Requires a Windows OCR language pack; used for the `ocr/` audits. |
| `dev-tools/scan-process-memory.ps1` | Scans readable memory of a PID for UTF-8/UTF-16 needles (`-ProcessId <pid> -Needles "Tiếng Việt","KEBAB SÊN"`). Used to confirm the Vietnamese strings loaded by the running game. |
| `dev-tools/verify-pack.js` | Automated TDD verification suite (51 checks covering exact vanilla bounds, XNB metadata, `common_3` pixel `BẮN`, `feedback` cutout borders/spacing, catalog hash, `common.ps1` typo). |
| `dev-tools/verify-installer.ps1` | Automated installer/upgrade/uninstall TDD suite (11 checks on a scratch copy). |
| `dev-tools/package.json` | Dependency record for the development workspace (`pngjs 7.0.0`, `lz4js 0.2.0`, `@napi-rs/canvas ^1.2.1`). Only `pngjs` and `lz4js` are needed by the final tools; `@napi-rs/canvas` was an earlier experiment and is not referenced. |

Install dependencies in a scratch directory with `npm install` (or copy the
recorded versions from `work/npmtest/node_modules` on this machine), then point
the hard-coded `require(...)` paths in the tools at that `node_modules`.
