# Astral Ascent: English -> Vietnamese translation guide

Game: 2D action roguelite. You are one of 5 heroes (Ayla, Kiran, Calie, Yamat, Octave; Arven is a DLC hero) locked in a
prison-garden ("the Garden") and you fight to escape. The jailers are the 12 **Zodiacs** (Aries, Taurus, Gemini, Cancer, Leo, Virgo,
Libra, Scorpio, Sagittarius, Capricorn, Aquarius, Pisces) plus Ophiuchus, ruled by the "Star Guardians". Build = spells, **Auras**
(relics), **Gambits** (modifier cards), perks. Tone: space-fantasy, witty banter, a little melancholy in story; UI text is short.

## File format
Input  `work/chunks/chunk_NNN.in.json`  : `[{"id": 12, "ctx": "dialog_bossRoom_kiran_gemini_zodiacMeet_1", "en": "..."}, ...]`
Output `work/chunks/chunk_NNN.out.json` : `[{"id": 12, "vi": "..."}, ...]`, one entry per input id, UTF-8, valid JSON
(escape `"` as `\"`, a line break as `\n`; the same number of line breaks as English).
`ctx` is the game key of the string (it tells you who speaks to whom or which UI part). Never output `ctx`.
Check: `python E:\002.Github\043.ReverseEngine\artifacts\vi-3games\aa\validate_chunk.py NNN` must say `errors 0`.
The outer `[font=...]` wrapper was already removed; do not add it.

## Hard rules (the game breaks otherwise)
1. Keep ALL markup tokens exactly as in English, same count and spelling: `[color=#e9e176]`, `[color={gold}]`, `[/color]`, `[b]`, `[/b]`, `[i]`,
   `[font=Merriweather-Bold]`, `[/font]`, `{variable}` (e.g. `{heroes_kiran}`, `{zodiac}`, `{effectValue}`, `{mana}`, `{lb}`), `\[` and `]`
   used as a literal bracket, `⏳` and other symbols. Move tokens to wrap the matching Vietnamese words; never edit inside them.
2. `{variables}` are replaced by the game with a name or term (shown in the glossary below, in Vietnamese). Write the sentence so it reads
   naturally after the swap. Do not add a classifier that clashes ("{zodiac}" is already "Hoàng Đạo", so write "một {zodiac}" not "một vị Hoàng Đạo").
3. Do not add or drop line breaks. Keep leading/trailing spaces as in English. Do not add quotes/brackets that English does not have.
4. Numbers, `%`, `x2`, `+1`, time formats: keep as is.
5. Real Vietnamese with full diacritics, Unicode NFC (precomposed). No telex, no English leftovers except names/terms the glossary keeps.
6. Do not leave a string in English unless it is only a proper name, a sound effect or a symbol.
7. Duplicates were removed, so each string is translated once and used everywhere; keep it neutral about gender when the speaker is unknown.

## Style
- Natural, fluent game-localization Vietnamese, not word-for-word. UI space is tight: keep buttons, titles and menu words as short as you can
  (Vietnamese runs about 20-30% longer than English; prefer short words, drop filler). Keep UPPERCASE for strings that are UPPERCASE in English.
  Titles/names use Title Case like the English.
- Descriptions of spells, Auras, perks, effects: short imperative or plain statements without a subject
  ("Gây 20% sát thương lên kẻ địch yếu máu." / "Tăng sát thương của {effect_x} thêm {effectValue}%."). Address the player as "bạn" only when needed.
- Dialogue and barks (`dialog_*`, `context_*`, `ending_*`): the speaker is in the key (`context_ayla_*` = Ayla; `dialog_bossRoom_kiran_gemini_*` = Kiran
  talking to Gemini; `dialog_bossRoom_gemini_generic_*` = Gemini speaks). Keep each speaker consistent:
  - Heroes among themselves and to hub NPCs: **tôi – bạn**. Kiran (jokey, cocky): tôi – bạn, playful. Calie (cheerful): mình – cậu.
    Ayla (stoic, driven): tôi – cậu/bạn. Yamat (wild, proud): tôi/ta – ngươi to enemies. Octave (calm engineer): tôi – bạn. Arven (dry humor): tôi – bạn.
  - Heroes to Zodiacs, Star Guardians and enemies: **tôi – ngươi** (use "ta – ngươi" for Yamat).
  - Zodiacs, Star Guardians, ancient/mystic beings (Ophiuchus, Cetus, Pavo, Andromeda): **ta – ngươi** (to a hero: "ngươi"; to a friend: "ngươi/bạn cũ" by tone).
  - Hub NPCs (Ikki, Kat, Sova, Oloon, Zim-Zim, Ordan, Barbecue, Sire Bapy, peddlers) to heroes: **tôi – bạn** (Sire Bapy, pompous: "ta – ngươi" is ok).
  - Short hero barks ("Nice!", "I can't!"): the shortest natural spoken Vietnamese.
- Puns, jokes and pop-culture lines (the game quotes Clair Obscur: Expedition 33 and others in `e33summon_*`): adapt to something equally playful; keep names of
  outside characters as they are (Verso, Maelle, Sciel, Lune, Monoco, Gustave).
- Ellipses `…` and `...` stay as written. Curly quotes ’ “ ” may be replaced by plain quotes only if English used plain ones; otherwise keep them.

## Glossary (use these renderings so the whole game is consistent)
Names that stay unchanged: all hero/NPC/Zodiac/place names that are proper nouns: Ayla, Kiran, Calie, Yamat, Octave, Arven, Ikki, Kat, Sova, Oloon, Zim-Zim,
Ordan, Barbecue, Sire Bapy, Papa Yalee, Chamaeleon, Pavo, Andromeda, Cetus, Ophiuchus, the 12 Zodiac names, Orphnées, Basileus, Yalee, Golgra, Lune, Verso, etc.

| English | Vietnamese |
|---|---|
| Zodiac / Zodiacs | Hoàng Đạo |
| Master (Zodiac master) | Bậc Thầy |
| Star Guardians | Vệ Binh Tinh Tú |
| Aura / Auras (relic) | Aura |
| Gambit / Gambits | Gambit |
| Imprint / Imprints | Dấu Ấn |
| Signature Spell | Chiêu Đặc Trưng |
| Spell / spells | phép / Phép |
| Spell Refresh | Làm Mới Phép |
| Basic Attack | Đòn Đánh Thường |
| Critical Hit | Chí Mạng |
| Life / Max Life | Sinh Lực / Sinh Lực Tối Đa |
| Mana / Max Mana / Mana Regen | Mana / Mana Tối Đa / Hồi Mana |
| Armor | Giáp |
| Strength | Sức Mạnh |
| Enrage | Nổi Cuồng |
| Attack Speed / Movespeed | Tốc Độ Đánh / Tốc Độ Chạy |
| Dodge | Né Tránh |
| Damage / deals damage | sát thương / gây sát thương |
| Freeze / Frostbite | Đóng Băng / Tê Cóng |
| Burn | Thiêu Đốt |
| Poison | Độc |
| Electrify | Nhiễm Điện |
| Vulnerability | Dễ Tổn Thương |
| Pacification | Xoa Dịu |
| Shield / Barrier | Khiên / Rào Chắn |
| Fire / Ice / Electric / Neutral / Astral (elements) | Lửa / Băng / Sét / Trung Tính / Tinh Tú |
| Elite / Elites | Tinh Anh |
| Boss | Trùm |
| Escape attempt / run | lần vượt ngục |
| Garden (the hub) | Khu Vườn |
| Sun Pieces (currency) | Mảnh Mặt Trời |
| Quartz | Thạch Anh |
| Healing Shard(s) | Mảnh Hồi Phục |
| Destiny Level / Path of Destinies / Destiny Fragment | Cấp Định Mệnh / Con Đường Định Mệnh / Mảnh Định Mệnh |
| Blueprints | Bản Thiết Kế |
| Keys | Chìa Khóa |
| Echo | Hồi Âm |
| Yalee (cat creatures) | Yalee |
| Peddler / Merchant | Thương Nhân Rong / Thương Gia |
| Fragmented Plains / Red Barrens / Coral Archipelago / Crimson Highlands | Đồng Bằng Vỡ Vụn / Hoang Mạc Đỏ / Quần Đảo San Hô / Cao Nguyên Đỏ Thẫm |
| Room / Eclipse Room / Forge | Phòng / Phòng Nhật Thực / Lò Rèn |
| Options / Settings / Controls / Sound / Gameplay / Graphics | Tùy Chọn / Cài Đặt / Điều Khiển / Âm Thanh / Lối Chơi / Đồ Họa |
| Continue / New Game / Back / Yes / No / On / Off / Confirm / Cancel | Tiếp Tục / Trò Chơi Mới / Quay Lại / Có / Không / Bật / Tắt / Xác Nhận / Hủy |

For all other recurring terms, use the lexicon file `work/lexicon.tsv` (English term, tab, Vietnamese term) if it exists: it is the already translated
set of game terms and names that `{variables}` expand to. Follow it exactly.
