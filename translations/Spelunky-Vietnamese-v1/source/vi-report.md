# Spelunky HD (GOG) - Vietnamese pack v1 - report

Chat-142 (VI chat). Route B (exe UTF-8 patch). Pack: `portable-patch\Spelunky-Vietnamese-v1` (+ `.zip`).

## 1. What was delivered
- Vietnamese replaces the Italian slot (`Data\Localization\italian.pct`, Language index 2). Uninstall brings Italian back byte for byte.
- Settings > Language: the third flag (old Italian flag in `hudelements.png`) is now a red flag with a yellow star. The language names are pictures, so this is the only way to label it; the README says "pick the third flag".
- 102 new glyphs in fontmain, fonthud and fontkid (306 in total). Sheets enlarged (fontmain/fonthud 512x512 -> 512x1024, fontkid 512x256 -> 512x512); old DXT1 blocks kept byte for byte. No new page.
- Installer, uninstaller, `Install.bat`, `Uninstall.bat`, README (EN + VI), `FONT_LICENSE_NOTES.txt`, `SHA256SUMS.txt`, `source\` (tools + this report).

## 2. Counts
| Item | Value |
|---|---|
| Keys in `italian.pct` (same keys and order as the original) | 1,259 |
| Translated | 1,233 |
| Kept English (`IDS_SHOPKEEPER_NAME*`) | 26 |
| Words in the Vietnamese text | 7,550 (English source about 6,204) |
| Translator sub-agents | 17 chunks, 2 per wave, 2 waves |
| New glyphs per font | 102 (306 total) |
| Exe bytes changed | 48 (an earlier note said 31; the diff of the final exe is 48) |

## 3. Checks
- `check_vi.py --final`: 0 errors, 0 warnings (same keys and order, @A/@B/@X/@Y/@L/@S marks and `*`/`#` counts, no missing glyph).
- `check_vi.py --fonts=vi\build\font`: every character used by the text has a glyph in all three fonts.
- `cmp_rects.py`: 102 new glyphs compared, 0 rect/metric mismatches between fontmain and fonthud.
- `test_installers.ps1`: 22 of 22 passed on the final pack (install, reinstall, uninstall, trainer-then-VI and VI-then-trainer in both removal orders, wrong exe refused, wrong folder refused, interrupted wad append repaired, game running refused, other four languages unchanged).
- Live on scratch `E:\scratch\spelunky-vi` (windowed 1280x720, screenshots in `vi\shots`):
  - V0: title, main menu, help, Settings show Vietnamese; the red/yellow-star flag shows.
  - V1 (after the font fix): menu ("Phiêu lưu", "Đấu Sinh Tử"), character select ("CHỌN NHÀ THÁM HIỂM", "Người chơi 1"), pickup text ("Bạn nhặt được nhật ký! Nhấn [Tab] để mở."), journal pages, tutorial HUD title "HƯỚNG DẪN 1" with horn and tone marks, all draw correctly.
- Not seen: pause menu, shops, death screen, the later journal pages, the kid font in game, the other 5 worlds' text, multiplayer screens (see section 8).

## 4. Exe patch (deviation from the brief)
The brief proposed a 4-byte patch so every .pct is read as UTF-8. That would break the French, German and Spanish files (Latin-1). Instead a 5-byte `jmp` at VA 0x460540 goes to a position-independent stub in the `0xCC` padding. When the language index is 2, the stub replaces the `fopen` mode string on the stack with `r, ccs=UTF-8`. Other languages run the original code. 48 bytes change in total, in three runs (2 + 41 + 5 bytes at file offsets 360, 219332, 391488; checked by comparing `Spelunky.exe.VANILLA` with the installed exe).
Two first attempts failed and are not in the pack: an absolute `push` address (ASLR broke it) and a UTF-16 mode string (the game calls narrow `fopen`).

## 5. Font findings
- Glyphs are composed from the game's own letters and marks, plus drawn hook, breve, horn, dot and the bar of đ. No external font is used (`FONT_LICENSE_NOTES.txt`).
- Engine quirk (exe 0x4e66db / 0x4e681e): for characters >= 0x100 the HUD font reads rect, offsets and advance from `fontmain.fnt` but draws from the fonthud texture. fontmain and fonthud therefore carry identical rects for the new letters (`build_font2.py`). This was the cause of the garbled HUD text in V0.
- The game's sheets use DXT1 with 1-bit transparency; the new sheets are written with a transparency-aware encoder (`enc_bc1.py`, `alpha_check.py`).

## 6. Files changed by the pack (all with `.VANILLA` backups)
`Spelunky.exe`, `Data\Localization\italian.pct`, `Data\Textures\alltex.wad` (append only: fontmain_0.dds, fonthud_0.dds, fontkid_0.dds, hudelements.png), `alltex.wad.wix` (4 lines), `fontmain.fnt`, `fonthud.fnt`, `fontkid.fnt`.
Never touched: `dinput8.dll`, `SpelunkyTrainer.*`.
Installer: checks each file is vanilla or ours and refuses anything else, refuses while the game runs, repairs an interrupted wad append.

## 7. Hashes (SHA-256)
| File | Vanilla | Patched |
|---|---|---|
| Spelunky.exe | F2C2D4303826341E85C85232BB654413C774E79E22204597B048E92401CFBE29 | BF97A3ED247221E84E47FEA4687502FA763E293C4A09E4978972DF5BCAEF8C69 |
| alltex.wad.wix | ED829DE2A9BF7A457EDA560E7825B43E69B0B6B9CDC9EB7DFD959C76B0762DA4 | F41AC68943868A1F3C5DBA429703E4FDA36271E955A6EF434CC6D4FCECD62D53 |
| alltex.wad (70,406,882 -> 71,431,592 bytes) | 11CFDF62CFD36466883BF34BB8CC7A29527D6313CAF7F9450D269352BF4948FD | 13E4EF92F9C0988DFF792FE0B78F38A1566919CF37C0A6353B6FA30D24C156A3 |
| italian.pct | A9C395D66F4E1F9A8656A0D3E34E83776B6060B1195AD59F427F834E1ECC53DA | A4EFCE8B5B22C6610E9C8FDB26FFE44B3313565B8E47799BEF3E8D98FE8B1B20 |
| fontmain.fnt | 404E62F5CC00D5BB0F7AD7FFC05850C724487D933985B050C4A6BB1A14F58EF6 | 541AC40CBB57F83664E6978C6EF20C51348BC88051902673977057EFF16E9008 |
| fonthud.fnt | 6AC211D8763BC91EF13A8FC49133656E5557F94B0A64B6C2042F51B8897333F0 | 8310A5428D707EF0D0FAEA7D637F7AEDC09D8E8BB94564B0924A609A8E2BA76A |
| fontkid.fnt | 065A35BB8AEA30A99940BB8977AF6E9C189CF51F542B7EE6BFFEC7521F684EA5 | CED63FCACA0EE3F79B8EB334F6F4577937C6C92642819012C7A9480FE656019F |

The patched exe hash is also in `artifacts\spelunky\vi-exe-hash.txt` (the trainer's hash gate reads it).

## 8. Real-folder run
Done once, under `live.lock`, 2026-12-06 about 19:50 (script `vi\tools\real_install.ps1`, `real_start.ps1`, `real_end.ps1`).
- `Data\` (171,107,311 bytes) and `Spelunky.exe` backed up to `game-backup\spelunky\vi_real\` before the install; the backup size matched the folder.
- `install.ps1` ran on `E:\GOGGalaxy\Spelunky`: installed exe hash `BF97A3ED…8C69` equals `vi-exe-hash.txt`; italian.pct, the 3 fnt, alltex.wad and the wix match `patch.json`; all `*.VANILLA` copies match the vanilla hashes.
- One real start with `Language: 2` (config copied from scratch, removed afterwards): the Vietnamese intro story and the main menu ("Chơi game", "Chi số người chơi", "Trợ giúp & Tùy chọn", "Thoát game") draw correctly. Screenshots `vi\shots\r_title.png`, `r_menu2.png`. The game process was stopped by its own PID.
- Mistake and repair: my cleanup script also deleted the six installer `*.VANILLA` copies under `Data\`. I restored them from the vanilla backup and re-checked every hash. The script is fixed (`real_end.ps1` now skips `*.VANILLA`). Uninstall was not run on the real folder.
- Left installed: the pack stays installed in the real folder, as the trainer chat installs on top of it next. `Data\config.txt` is absent (as before); the player picks the third flag. Settings and the trainer overlay were not opened in this run.

## 9. Known limits
- Italian is unavailable while the pack is installed.
- Pictures with English words stay English.
- The Settings language row has no text label for Vietnamese (flag picture only).
- Translation was done by sub-agents and checked by script, not by a second human reader.

## 10. Suggested MODLOG text
`2026-12-06 Spelunky HD (GOG): Vietnamese pack v1 (route B). Spelunky.exe patched (48 bytes, hash BF97A3ED…8C69, vanilla F2C2D430…BE29) so italian.pct is read as UTF-8; Vietnamese replaces Italian (Language 2, third flag = red flag, yellow star). 1,259 keys (1,233 translated, 26 shopkeeper names kept), 102 new glyphs in fontmain/fonthud/fontkid (alltex.wad append-only). Installer tests 22/22, with and without the trainer, both orders. Pack: portable-patch\Spelunky-Vietnamese-v1(.zip). Report: artifacts\spelunky\vi-report.md.`
