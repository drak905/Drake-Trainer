# Wizard of Legend: English → Vietnamese translation guide

Game: a fast 2D top-down action roguelite. You are a young wizard in the **Chaos Trials**, fighting through elemental
dungeons with spells called **arcana**, helped by **relics** (items). Tone: playful, a bit cheeky, heroic. UI text is short
and punchy; item/spell descriptions are one or two short sentences with exclamation marks.

## File format
Input  `work/chunks/chunk_NN.in.json`  : `[{"id": 12, "ctx": "skillsinfo FlameStrikeBasic.description", "en": "..."}, ...]`
Output `work/chunks/chunk_NN.out.json` : `[{"id": 12, "vi": "..."}, ...]`: **one entry for every input id**, UTF-8, valid JSON
(escape `"` as `\"`, line breaks as `\n`; keep the same number of line breaks as the English).
`ctx` is only a hint (file, key, field, speaker). Do not translate or output `ctx`.
Check with: `python E:\002.Github\043.ReverseEngine\artifacts\vi-3games\wol\validate_chunk.py NN`. It must report 0 errors.

## Hard rules (the game breaks otherwise)
1. Keep every markup token exactly as in the English, same count: `<color=#FFCC00>`, `</color>`, `{0}`, `[...]` wrappers, `\n`.
   Move a tag to wrap the matching Vietnamese words, never change it. Numbers, `%`, `x2`, `+1` stay unchanged.
2. Do not add or drop line breaks. Keep leading and trailing spaces exactly as in the English (some UI strings end
   with a space, e.g. `'Enhanced: '`, `' Unlocked!'`, `' hits!'`; they are joined to another text at run time).
   Some strings are fragments that the game glues together (`'Stage'` + number + `'Cleared!'`); keep them short and neutral.
3. Output real Vietnamese with full diacritics (Unicode NFC, precomposed). No telex, no English leftovers except names below.
4. Never leave a string in English unless it is only a proper name, a sound effect, or has no letters.
5. UI space is tight. Keep sentences about as short as the English. Vietnamese runs 20 to 30 percent longer, so pick the
   shortest natural wording (menu entries and buttons: one or two words).

## Style
- Narrator / system / UI / item / spell text: address the player as **"bạn"**, or no pronoun when the English has none.
- Dialogue (the `ctx` shows `speaker`): friendly NPCs and the player: **"mình – bạn"**; the Council members and old
  masters: "tôi – cậu/cô"; bosses and villains: "ta – ngươi". Keep each speaker consistent. Museum placards and signs:
  neutral, no pronoun.
- Jokes and exclamations: adapt to something equally playful in Vietnamese, do not translate word for word.
- Spell / relic / outfit names: natural, short, Title Case like the English (Vietnamese: capitalise each word of the name).
  Phase B (descriptions, dialog) must use the same Vietnamese names as phase A: look names up in `work/names_glossary.json`
  (English name → Vietnamese name). When a description or dialog quotes an item or spell name, use that exact Vietnamese name.

## Glossary (use exactly)
| English | Vietnamese |
|---|---|
| Wizard of Legend | Pháp Sư Huyền Thoại |
| Wizard Council / Council | Hội Đồng Pháp Sư / Hội Đồng |
| Chaos Trials / Trials | Thử Thách Hỗn Loạn / Thử Thách |
| Chaos (element, mode) | Hỗn Loạn |
| arcana (spell; plural same) | arcana (giữ nguyên, viết thường trong câu; "Arcana" khi là tiêu đề) |
| spell / skill | phép / chiêu |
| Basic / Dash / Standard / Signature (arcana types) | Cơ Bản / Lướt / Tiêu Chuẩn / Tuyệt Chiêu |
| relic / Relics | di vật / Di Vật |
| outfit / Wardrobe | trang phục / Tủ Đồ |
| enhanced / Enhanced (empowered upgrade) | cường hóa / Cường hóa |
| Fire, Air, Earth, Lightning, Water | Lửa, Gió, Đất, Sét, Nước |
| gold / gems (platinum) | vàng / ngọc |
| health / max health / armor / defense | máu / máu tối đa / giáp / phòng thủ |
| damage / critical / cooldown | sát thương / chí mạng / thời gian hồi |
| enemy / enemies / boss / miniboss | kẻ địch / kẻ địch / trùm / trùm phụ |
| dash / evade / guard | lướt / né / đỡ |
| Stage / Level / Area | Màn / Tầng / Khu |
| Press Any Button | Nhấn nút bất kỳ |
| Start / Options / Credits / Quit / Back / Resume / Continue / Exit | Bắt đầu / Tùy chọn / Giới thiệu nhóm làm game / Thoát / Quay lại / Tiếp tục / Tiếp tục / Thoát |
| Yes / No / On / Off | Có / Không / Bật / Tắt |
| Single Player / Two Players / Versus | Một Người Chơi / Hai Người Chơi / Đối Kháng |
| Lanova (city) / Lanova Plaza / Lanova Museum | Lanova / Quảng Trường Lanova / Bảo Tàng Lanova |
| Chilling Dungeons / Living Courtyards / Burning Furnaces | Ngục Giá Lạnh / Sân Vườn Sống / Lò Lửa Rực Cháy |
| Sky Palace / Thundering Keep | Cung Điện Trên Mây / Pháo Đài Sấm Rền |
| Rush / Endless (modes) | Tốc Hành / Vô Tận |
| Flame Empress Zeal / Earth Lord Atlas / Frost Queen Freiya | Nữ Hoàng Lửa Zeal / Lãnh Chúa Đất Atlas / Nữ Hoàng Băng Freiya |
| Master Sura / Wind Sovereign Shuu / Thunder Twins | Bậc Thầy Sura / Quân Vương Gió Shuu / Song Sinh Sấm Sét |

Character names (Tomi, Mimi, Ward, Anna, Lanova...) and the enemy/boss personal names stay unchanged.
Descriptive English words inside item and spell names are translated ("Insulated Vest" → "Áo Vest Cách Điện").
