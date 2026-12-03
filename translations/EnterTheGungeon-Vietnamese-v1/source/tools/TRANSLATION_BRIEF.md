# Translate Enter the Gungeon text, English -> Vietnamese

You get ONE chunk file `E:\002.Github\043.ReverseEngine\etg-vi\work\chunks\cNN.json` (NN given in your task).
It is a JSON list of `{"id": <int>, "key": "<#KEY of first use>", "en": "<English text>"}`.
Write `E:\002.Github\043.ReverseEngine\etg-vi\work\out\cNN.json`: one JSON object `{"<id>": "<Vietnamese text>", ...}` with EVERY id of the chunk, ids as strings. Valid UTF-8 JSON (escape `"` and backslashes). Use the file write tool, not shell redirection.
Then run `python E:\002.Github\043.ReverseEngine\etg-vi\check_chunk.py NN` and fix every reported problem until it prints OK. Report one line: chunk, count, OK. Do not edit any other file.

## Game
Enter the Gungeon: a funny pixel shoot-'em-up. Gungeoneers (hero names: Convict, Marine, Pilot, Hunter, Bullet, Robot, Paradox, Gunslinger) fight through the Gungeon (floors/"chambers"), meet NPCs (Ser Manuel, Old Man... , Ox, Cadence, Trorc, Bello shopkeeper, Cursula, Blacksmith, Gunsling King...) and beat bosses (Gatling Gull, Beholster, High Dragun...). Tone: jokey, gun/bullet puns, short punchy lines. Items are guns and passive/active items with short quote-like descriptions. Translate for meaning and humour in natural, concise Vietnamese (a Vietnamese player). Keep it SHORT: Vietnamese must not be much longer than English (text boxes are small). Casual "tôi/bạn" for the player; NPCs may use character-fitting voice (the old knight Ser Manuel is formal; "thee/thou" -> archaic-ish "ngươi/ta" is fine).

## Hard rules (the checker enforces these)
1. Keep every token EXACTLY as written, same count: `%NAME` tokens (e.g. `%PLAYER_NICK`, `%CONTROL_FIRE`, `%NPCNUMBER1`, `%CURRENCY_SYMBOL`), `{w}`, `{wq}`, `{wj}`, `{wb}`, `{wr}`, `{}`, `[sprite "..."]`, `[]`, `$` and `&` separators (dialogue splits on them: `text$answer1.$answer2.`), `\n`, `<...>` choice brackets (translate the words inside `<>` but keep the `<` `>`, and keep any `%TOKEN` inside).
2. A `%TOKEN` must be followed by a space, punctuation or end, never by a letter (the game reads letters after a token as part of the token). Put a space after a token when needed, e.g. `%NPCNUMBER1 %CURRENCY_SYMBOL`... only if the English has the tokens adjacent keep them adjacent as in English; just never put a letter right after a token.
3. No `|` character. No newline characters inside text (the text is one line), except where English has `\n` literally.
4. Keep leading and trailing spaces exactly as in English (some strings are fragments joined by code, e.g. "Now you have ").
5. Do not translate: token names, `%` words, symbols, URLs, the word "Gungeon" is kept as `Gungeon`.
6. Texts that are only a key name, a number, a file-like name or "RUBEL" stay as is.

## Glossary (keep consistent)
- Gungeon, Gungeoneer(s), Ammonomicon, Breach, Hegemony Credit(s), Bullet Kin and other enemy/boss NAMES, gun and item NAMES: keep English unless a Vietnamese name is short and clearly better (puns may be adapted). Descriptions and quotes are translated.
- casing(s) (money) = vỏ đạn; blank(s) = Blank (the item, keep English, capital B); key(s) = chìa khóa; armor = giáp; heart(s) = tim; ammo = đạn; gun = súng; bullet = viên đạn; shot = phát bắn; reload = nạp đạn; dodge roll = lăn né; chest = rương; shop = cửa hàng; shrine = đền thờ; boss = trùm; floor = tầng; room = phòng; door = cửa; pit = hố; curse = lời nguyền; synergy = hiệp lực; passive = bị động; active = chủ động; consumable = vật tiêu hao; semiautomatic = bán tự động; automatic = tự động; burst = loạt; charged = tích lực; beam = tia; cursed = bị nguyền; "Press Start"/"Play"/"Quit" = Nhấn Start / CHƠI / THOÁT; "Options" = TÙY CHỌN; "Controls" = ĐIỀU KHIỂN; "Back" = QUAY LẠI.
- Menu/UI strings in ALL CAPS in English stay ALL CAPS in Vietnamese.
- Controls names (Right Click, Left Mouse Button, Left Bumper, Square...) = translate common words (Chuột phải, Chuột trái, Nút vai trái) but keep letters/symbols (R, TAB, L1, X).
- Use correct Vietnamese diacritics (NFC precomposed characters).
