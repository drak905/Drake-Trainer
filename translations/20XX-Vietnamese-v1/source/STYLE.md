# Vietnamese style guide for 20XX (robot platformer / roguelite, sci-fi, jokey corporate tone)

You translate game text from English into natural Vietnamese. Input: a JSON list of {"id","ctx","en"}. Output: a JSON object {id: vietnamese text} for EVERY id, nothing else, valid UTF-8 JSON, written to the output file you are told.

## Hard rules (a checker rejects the chunk if one is broken)
1. Keep every markup mark exactly as many times as in the English: `#` (line break), `##` (paragraph), `>`, `~`, `*`, `$1`/`$2`... (variables), `%`, `+`, `&`, and every digit/number (same numbers, same count). Keep each `#` where the sentence break is.
2. Keep leading and trailing spaces exactly as in English (some cells end with two spaces).
3. Never write the pipe character `|`. Never put a real line break in the text (only `#`).
4. Use only plain straight quotes `"` and `'` and normal Vietnamese letters. No curly quotes, no emoji, no other scripts.
5. The `ctx` tells the file and row: `c:<id>:1` = item name, `:2` = short description, `:3` = long description; `m:` menu/messages, `opt:` options screen, `ph:` help/shop lines, `l:` dialogue, `tip:` loading tips, `sk`/`sku` skulls and bosses, `od`, `sns` short labels.
6. Short labels (names, buttons, `opt:`, `od:`, `sns:`) must stay about as short as the English: prefer 1 to 3 syllables more at most. Menu space is tight.

## Tone
- Natural spoken Vietnamese, light humor kept where the English jokes. Address the player as "bạn". Robots/characters speak casually.
- Sentences stay short. Do not add explanations.
- Item and boss proper names may stay in English when Vietnamese would read badly (see glossary).

## Glossary (use these consistently)
| English | Vietnamese |
|---|---|
| Nina, Ace, Draco, Hawk, Peng, Flapp, Oxjack, Owlhawk, Armatort, Dracopent, Maceknight, Rollster, Cloudbolt, Skytemple, Maintcore, Shatterbeak, Arlan, Kur | keep (proper names) |
| 20XX, LGVP, HGVP, Repro, Blastjump, Dracocharge | keep |
| Aug / Augment / Augs | Aug (keep the word "Aug") |
| Power / Powers | Năng lực |
| Core (Aug) | Lõi |
| Damage | Sát thương |
| Attack Damage / Power Damage | Sát thương đòn đánh / Sát thương năng lực |
| Energy / NRG | Năng lượng / NRG |
| Health / HP / Max HP | Máu / HP / HP tối đa |
| Nuts (currency) | Nuts (keep) |
| Soul Chip(s) | Soul Chip (keep) |
| Contractor(s) | Nhà thầu |
| Corp / The Corp | Tập đoàn |
| Project | Dự án |
| Boss | Trùm |
| Armor | Giáp |
| Unit(s) | Đơn vị |
| Blueprint | Bản thiết kế |
| Dash | Lướt |
| Jump | Nhảy |
| Combo | Combo |
| Board, Department, Bureau | Hội đồng, Phòng, Cục |
| YES / NO | CÓ / KHÔNG |
| TIP: | MẸO: |
| Language (menu caption) | Ngôn ngữ |
| Resolution, Fullscreen, Volume... | Độ phân giải, Toàn màn hình, Âm lượng |

If a term is not in the glossary, translate it naturally and use the same Vietnamese everywhere in your chunk.

## Output
Write JSON: {"01-001": "Không có gì", ...}. Same ids as the input. If an English cell is only a name, number or symbol that must not change, copy it unchanged.

## Extra notes
- Spaced-out text like "C O N T R A C T O R" or "HELLO  C O N T R A C T O R": keep the same style in Vietnamese (letters separated by single spaces, a double space where the English has it). Keep the same count of spaces between groups. Vietnamese accented capitals are allowed (e.g. "X I N  C H À O").
- Cells that are all caps in English stay all caps in Vietnamese.
- Allowed letters: ASCII plus the Vietnamese letters (a-z with á à ả ã ạ ă ắ ằ ẳ ẵ ặ â ấ ầ ẩ ẫ ậ đ é è ẻ ẽ ẹ ê ế ề ể ễ ệ í ì ỉ ĩ ị ó ò ỏ õ ọ ô ố ồ ổ ỗ ộ ơ ớ ờ ở ỡ ợ ú ù ủ ũ ụ ư ứ ừ ử ữ ự ý ỳ ỷ ỹ ỵ and their capitals). No other symbols beyond what the English uses.
- Write the output file with a UTF-8 JSON writer (python json.dump with ensure_ascii=False, or escape as \uXXXX). Check it loads with json.load and has every id.
