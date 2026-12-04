# Guacamelee! 2 — English → Vietnamese translation guide

Game: sequel to Guacamelee! (Metroidvania beat-'em-up, Mexican folklore, lucha libre). You are **Juan Aguacate**, luchador with a magic mask,
fighting skeletons (calacas) and swapping between the world of the living and the dead. In G2 the story spans the **Mexiverse**
(many timelines / "Otromundo"), the villain **Salvador** (a huge dark-clouded luchador) and the **Illuminati**; **Tostada** is Juan's
partner; **Uay Chivo** is the goat spirit mentor; **Lupita**, **Panchito**, **Cactuardo**, **Pek**, **Alegre** are townsfolk/NPC names.
Tone: jokey, meme-y, puns, video-game references, silly NPC chatter, Spanish words sprinkled in ("amigo", "¡Pa'su mecha!").
Menu/UI text is short and functional.

## File format
Input  `tools/guac2/vi/data/chunks/chunk_NN.in.json`  : `[{"id": 12, "ctx": "Villachula | Key | note", "en": "..."}, ...]`
Output `tools/guac2/vi/data/chunks/chunk_NN.out.json` : `[{"id": 12, "vi": "..."}, ...]` — **one entry for every input id**, UTF-8,
valid JSON (a backslash is `\\` in JSON, a quote `\"`). `ctx` is only a hint (file | key | note). Never output ctx.
(Some English cells actually contain French or other text: translate whatever the meaning is into Vietnamese.)
Check your work with: `python E:\002.Github\043.ReverseEngine\tools\guac2\vi\vi_validate.py NN` — it must report 0 errors.
Write the output file with a script or file tool (valid JSON!). Do NOT print the translation into the chat instead.

## Hard rules (the game breaks otherwise)
1. The text uses engine escape sequences written as **a literal backslash + letter** in the English string:
   `\n` = line break, `\p` = page break (next text box). In the JSON they appear as `\\n` and `\\p`. Keep every `\p` exactly
   (same count, same position in the story flow, including a trailing `\p`). `\n` line breaks: re-wrap the Vietnamese yourself;
   use about the same number of lines (±1), **each line at most ~55 characters** (English median 32, p95 57, max 85; Vietnamese is longer, so
   re-wrap rather than stretch one line) and never more lines per page than the longest page of the English string. Short UI strings: no `\n` unless English has one.
2. Keep ALL placeholders/tags unchanged, same count: `{X}`, `{CROSS}`, `{WAVEY}...{/WAVEY}`, `{LSTICKRIGHT}`, `{TOGGLEMAP}` …
   (anything in braces, including paired tags: translate only the words between them), printf codes `%d`, `%u`, `%s`, `%.0f`, `[circle]`-style bracket tokens.
3. No real tab / carriage-return / line feed characters inside a string. Do not add quotes that are not in the English.
   Keep leading/trailing spaces as in the English. Keep the same ASCII punctuation style (`...` stays `...`). Typographic ’ ‘ may be kept or replaced by '.
4. Output only real Vietnamese in Unicode **NFC** (precomposed, e.g. `ế` not `e` + combining marks), full diacritics. No telex/romanised text.
5. If the English is only a name, sound effect or onomatopoeia ("BAWK! BAWK!", "Trolololol", "Ay ay ay"), translate it only if there is a natural
   Vietnamese equivalent; otherwise keep it. Never leave ordinary sentences in English.
6. If the English is an internal ID or debug text, not a sentence (e.g. `DIALOG - 03 - Skeleton_2`), return it unchanged.

## Style
- Natural, fluent, funny game-localisation Vietnamese — not word-for-word. Adapt puns/jokes to something equally playful.
- Narrator / UI / tutorial / system text addresses the player as **"bạn"**. Button imperatives: "Nhấn {X} để tấn công."
- Characters: friendly townsfolk ↔ Juan: "tôi – cậu/bạn" (cheerful: "mình – cậu"); old/wise characters (Uay Chivo, Olmec heads, elders): "ta – ngươi/con";
  villains (Salvador, Calaca, Jaguar Javier, Xtabay, skeleton bosses): arrogant "ta – ngươi" / "tao – mày" for thugs.
  Chickens (Pollo) may be silly: "gà ta – mày". Keep one speaker consistent (the ctx file/key shows who).
- Keep length close to the English (UI space is tight). Menu entries, buttons and titles: as short as possible, Title Case like the English.
- Numbers, `x2`, `+1`, `%`, times and money formats stay as they are.

## Glossary (use these exact renderings)
| English | Vietnamese |
|---|---|
| Guacamelee!, Juan Aguacate, Juan, Tostada, Salvador, El Presidente, Carlos Calaca / Calaca, Xtabay / X'tabay, Flame Face, Jaguar Javier, Uay Chivo, Lupita, Panchito, Cactuardo, Pek, Alegre, Villachula, Pueblucho, Pico de Gallo, Mexiverse, Otromundo, Illuminati, Olmec | keep unchanged (Olmec head → đầu Olmec) |
| luchador / luchadora / lucha libre | keep |
| Skeleton / calaca (generic enemy) / esqueleto | bộ xương / calaca (keep "esqueleto(s)" when the English keeps it) |
| Chicken, Pollo, Pollo form | Gà, dạng Pollo (Pollo = keep) |
| Intenso / EL INTENSO | EL INTENSO / Intenso (keep) |
| Dimension swap, Living World, Dead World | Hoán đổi chiều không gian, Thế giới người sống, Thế giới người chết |
| Timeline, Timeline Rift, Relic, Chosen One | Dòng thời gian, Khe nứt thời gian, Cổ vật, Người được chọn |
| Mask, Luchador mask | mặt nạ, mặt nạ luchador |
| Health, Stamina, Gold, Silver, Platinum, Pesos | Máu, Thể lực, Vàng, Bạc, Bạch kim, Peso |
| Orb / Power Orb | Quả cầu / Quả cầu sức mạnh |
| Combo, Hit(s), Max combo | Combo, đòn, Combo cao nhất |
| Upgrades, Shop, Buy, Purchase, Cost | Nâng cấp, Cửa hàng, Mua, Mua, Giá |
| Chest, Treasure, Collectible | Rương, Kho báu, Vật phẩm sưu tầm |
| Checkpoint / Save Point / Altar | Điểm kiểm tra / Điểm lưu / Bàn thờ |
| Temple, Cave, Forest, Desert, Canal, Mansion, Town, Swamp, Prison, Hell | Đền, Hang động, Rừng, Sa mạc, Kênh đào, Dinh thự, Thị trấn, Đầm lầy, Nhà tù, Địa ngục |
| Achievement(s), Trophy/Trophies | Thành tựu, Cúp |
| Options, Settings, Controls, Audio, Video, Language | Tùy chọn, Cài đặt, Điều khiển, Âm thanh, Hình ảnh, Ngôn ngữ |
| Start, Continue, New Game, Load, Save, Quit, Back, Yes, No, Ok, Cancel, On, Off | Bắt đầu, Tiếp tục, Trò chơi mới, Tải, Lưu, Thoát, Quay lại, Có, Không, OK, Hủy, Bật, Tắt |
| Player 1 … 4 / PLAYER ONE … FOUR | Người chơi 1…4 / NGƯỜI CHƠI MỘT … BỐN |
| Paused, Resume, Restart, Difficulty | Tạm dừng, Tiếp tục, Chơi lại, Độ khó |
| Uppercut / Headbutt / Slam / Dash Punch / Frog Slam / Rooster Uppercut | Móc ngược / Húc đầu / Đập / Đấm lướt / Đập Ếch / Móc Gà Trống |
| Spanish phrases in the English ("amigo", "gracias", "señor", "¡Pa'su mecha!") | keep as in English |

Always use the same rendering for the same term in every chunk. Pop-culture references (Zelda, Mario, Metroid, Dalí…) stay recognisable.
Before you start, optionally read `tools/guac2/vi/data/reuse.json` (already translated STCE strings) to match the tone and terms.
