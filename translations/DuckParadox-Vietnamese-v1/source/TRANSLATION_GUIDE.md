# Duck Paradox Vietnamese Translation Guide

- Source: `sharedassets0.assets` -> `LanguageDictionary` (`315` keys across `STG_`, `GUI_`, `GMP_`, `HUB_`, `STS_`, `CTR_`, `SLD_`, `UPG_`, `QUO_`, `CDT_`, and `globalChars`).
- Keep `globalChars` (`0123456789.:/?_`) verbatim.
- `STG_LanguageOptions` -> `"TIẾNG VIỆT"` (displayed in Options -> Language).
- Proper nouns / terms:
  - `Duck Paradox` -> giữ nguyên `Duck Paradox`
  - `Quark` / `Quarck` -> giữ nguyên `Quark` (con vịt đồng hành)
  - `Dr. Cynthia Paraducks` -> `Tiến sĩ Cynthia Paraducks`
  - `Kronit` / `Kronits` -> giữ nguyên `Kronit` (hạt năng lượng thời gian)
  - `Time Machine` -> `Cỗ Máy Thời Gian`
  - `Krono-Time` / `Krono-Glitch` -> giữ nguyên `Krono-Time` / `Krono-Glitch`
  - `Rift Slasher` / `Mini Discoball` / `Pocket Duckinator` -> `Rift Slasher`, `Mini Discoball`, `Pocket Duckinator` (tên trang bị)
  - Boss names (`EL ALICANTERONTE`, `EL REY PATOTECA`, `EL PATO PARADOJA`) & upgrade puns (`PATO GONZALEZ`, `DUCK MOTION`, etc.): giữ tên riêng gốc hoặc chú thích tự nhiên.
  - Studio/Org names (`Magic Games`, `Midwest Games`, `Discord`, `Steam`, `Unity`, URLs): giữ nguyên.
- Formatting parity:
  - Preserve `{0}` format arguments and `<...>` TMP rich-text tags verbatim.
  - Preserve case convention cleanly: `ALL CAPS` buttons (`GUI_Play`, `GUI_Options`, `HUB_Start`, etc.) -> crisp Vietnamese `CHỮ HOA` matching the retro pixel button frame.
