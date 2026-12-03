# Neon Abyss: English to Vietnamese translation guide

Game: Neon Abyss (roguelike shooter, black humour). You are the dungeon crew of the god Hades' company; bosses are gods, items are silly. Tone: light, short, in-game wording, like a game UI. Not a literal word-for-word text.

## Task
You get a JSON file: a list of `{"id": N, "term": "Category/Name", "en": "English text"}`.
Write the Vietnamese file (path is given in your task) as a JSON object `{"<id>": "<vietnamese>"}` with one entry for EVERY id of the input. Write real UTF-8 (not \u escapes is fine, escapes are fine too). Do not add, drop or merge ids.

## Hard rules (a script checks them, a failure sends the chunk back)
1. Keep EVERY markup piece exactly as in English, same text, same count:
   - `{0}`, `{1}`, `{[k:Passive]}`, `{[Version]}`, `{[UnlockCost]}` (anything inside `{ }`)
   - tags with `< >` such as `<br>`, `<color=#ff0000>`, `</color>`, `<size=..>`
   - platform tags `[i2s_PS4]`, `[i2s_PC]`, `[i2s_XBox]` etc. (anything like `[i2s_..]`, `[i3s_..]`)
   - line breaks (`\n`) in the same places, same number of them
   - leading and trailing spaces, and the trailing `\n` if there is one
   - numbers (digits) stay as digits
2. Square-bracket labels like `[Active Item]`, `[Passive]`, `[Active]`, `[Characteristics]` are visible text. Translate them but keep the brackets, with these fixed forms:
   `[Active Item]` = `[Vật phẩm chủ động]`, `[ACTIVE ITEM]` = `[VẬT PHẨM CHỦ ĐỘNG]`, `[Active]` = `[Chủ động]`, `[Passive]` = `[Bị động]`, `[Passive+Active]` = `[Bị động+Chủ động]`, `[Active + Passive]` = `[Chủ động + Bị động]`, `[Characteristics]` = `[Đặc tính]`. Any other bracket label: translate and keep the brackets.
3. If English is ALL CAPITALS (names, titles, buttons), write Vietnamese in ALL CAPITALS too (with the right diacritics, for example `QUAY LẠI`). If English is Title Case or a sentence, use normal Vietnamese case.
4. Do not translate: the game name, `Neon Abyss`, company `Smirk Co.`, `DLC`, `Hades` and other proper names of people that are not common words (Anna, Aaron, Kaka ...), key names on devices, URLs, `Steam`, `Epic`.
5. Keep length close to English. These are UI boxes: if a short Vietnamese form exists, use it. Buttons and menu labels must be as short as possible.
6. Use a consistent word for one thing (glossary below).

## Glossary (fixed)
| English | Vietnamese |
|---|---|
| heart | tim |
| crystal / crystal heart / shield | pha lê |
| coin | xu |
| key | chìa khóa |
| bomb | bom |
| egg | trứng |
| pet | thú cưng |
| weapon / gun | vũ khí / súng |
| Boss | Boss |
| Abyss | Vực Thẳm |
| dungeon | hầm ngục |
| power-up / item | vật phẩm |
| level up / unlock | mở khóa |
| achievement | thành tựu |
| seed | hạt giống (map seed: "seed") |
| shop | cửa hàng |
| room | phòng |
| damage | sát thương |
| speed | tốc độ |
| jump | nhảy |
| God of X / Goddess of X | Thần X / Nữ thần X |
| mana | mana |
| Continue | TIẾP TỤC |
| Back | QUAY LẠI |
| Options | TÙY CHỌN |
| Quit | THOÁT |
| Start | BẮT ĐẦU |

## Names
Item, boss and character names (short capital texts) are translated in a first pass. In the second pass you also receive the finished name list `names_glossary.json` (English to Vietnamese). When a long text quotes a name, use exactly the glossary form.
Jokes and pop-culture names: keep the joke idea in Vietnamese when it is easy; otherwise a clear plain meaning is fine. Never invent a markup piece.

## Output check
Run `python E:\002.Github\043.ReverseEngine\artifacts\neonabyss\vi\tools\validate_chunk.py <input chunk> <your output>` before you finish. It must print `OK`. Fix every line it reports.
