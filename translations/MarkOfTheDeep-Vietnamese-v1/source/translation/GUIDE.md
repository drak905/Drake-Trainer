# Mark of the Deep: English -> Vietnamese translation guide

Game: a 2D/3D action-adventure about pirates ("Rookie" is the player, crew of the *Angry Mermaid*) on a cursed island. Tone: weathered pirates, old-world, a little archaic and poetic for the Old Folk and priests, plain for UI.

## Rules (hard)
1. Translate the whole `en` text into natural Vietnamese WITH full tone marks (UTF-8). No English left except names listed below.
2. Keep every markup piece exactly as in the source and in the same count: `{0}` `{1}` `{CurrentGold}` `{AbyssalOre}` `{LeviathanScale}` `{VersionNumber}` (any `{...}`), `<Emphasis>` `</>` `<Light>` (any `<...>`), `[remove]` (any `[...]`), `%s`-style tokens. Do not translate text inside `{}` `<>` `[]`.
3. Keep every line break (`\n`, also blank lines `\n\n`) at the same place in the same number. Do not add or drop leading/trailing spaces or newlines.
4. Names stay unchanged: people (Rookie, Okiros, Rolf, Mei, Takon, Faidon, Joren, Ortega, Patches, Pepperoni, Rascal, Rusty, Screech, Tim, Yonis, Zinovia, Beatriz, Blackeye, Eurydara, Hangman, Captain James Ramsey, Captain Sulen, Nereida, Calanthus, Glaucus, Halcyon, Stygianos, Erebusian, Barnacle Bess, ...), "Angry Mermaid", "Leviathan", "Houfeng", Monty Pollock, and any sailor first name. Keep titles/roles translated: "Captain" -> "Thuyền trưởng", "Sailor X" -> "Thủy thủ X", "Guru" -> "Đạo sư".
5. Keyboard/mouse/pad key names stay as they are (e.g. "Space", "Shift", "Ctrl", "Esc", "F1", "A", "B", "LMB", "RMB", "Enter", "Tab").
6. UI labels (short strings) must stay short: about the same length as English, at most about 1.5x. Prefer short words ("Quay lại", "Tiếp tục", "Thoát"). Text like `Best_Time` that uses underscores instead of spaces keeps underscores between words: `Thời_gian_tốt_nhất`.
7. Do not translate the keys, do not invent or merge entries, one output entry per input id.
8. Dialogue: keep the speaker's voice. Pirates: rough, salty ("ta/mày/lão/các chú em"; "Ye" -> "mày/ngươi" depending on rank; swearing mild). Old Folk, priests, ancient ghosts and Okiros: archaic, solemn ("ngươi", "ta", "chớ", "hỡi"). Rookie and crew friends: informal "tôi/anh/cậu". Pick one pronoun pair per speaker (the key prefix such as `Rolf_Dialogue_05_Line_02` names the speaker) and keep it.
9. Never output Chinese, Russian, etc. Only Vietnamese (and the allowed names/keys/markup).

## Glossary (use these)
| English | Vietnamese |
|---|---|
| Old Folk(s) | Cổ Nhân |
| Opposition Villager / Opposition Village | Dân làng Đối Lập / Làng Đối Lập |
| Abyssal | Vực Thẳm (Abyssal Woods = Rừng Vực Thẳm, Abyssal Coast = Bờ Biển Vực Thẳm, Abyssal Ore = Quặng Vực Thẳm) |
| Desolated Coast / Desolated Beach | Bờ Biển Hoang Tàn / Bãi Biển Hoang Tàn |
| Ancient Crossroads | Ngã Tư Cổ Xưa |
| Capital | Kinh Đô |
| Cathedral of the Deep | Thánh Đường Biển Sâu |
| Fishing Village | Làng Chài |
| Flooded Ruins | Tàn Tích Ngập Nước |
| Forgotten Passageway | Lối Đi Bị Lãng Quên |
| Haven of the Free People | Chốn Trú Ẩn Của Người Tự Do |
| High Peaks | Đỉnh Cao |
| Leviathan Temple | Đền Leviathan |
| Mausoleum | Lăng Mộ |
| Old Folk Vaults / True Vaults | Hầm Cổ Nhân / Hầm Chân Chính |
| Royal Garden | Vườn Hoàng Gia |
| Tidal Stronghold | Pháo Đài Thủy Triều |
| Under Ruins | Tàn Tích Ngầm |
| Volcano | Núi Lửa |
| Western Ruins | Tàn Tích Phía Tây |
| Grand Plateau | Cao Nguyên Lớn |
| Shrine / Fast Travel | Đền thờ / Di chuyển nhanh |
| Coliseum | Đấu Trường |
| Soul(s) | Linh Hồn |
| Gold | Vàng |
| Trinket(s) | Bùa Vật |
| Curse | Lời Nguyền |
| Journal | Nhật Ký |
| Wildlife | Sinh Vật Hoang Dã |
| Tablet | Bia Đá |
| Quest | Nhiệm Vụ |
| Biome | Vùng Đất |
| Blunderbuss | súng Blunderbuss |
| Pistol | Súng Lục |
| Hand Cannon | Pháo Cầm Tay |
| Hook Shot | Móc Câu |
| Firearms | Súng |
| Roll (dodge) | Lăn |
| Heal | Hồi Máu |
| Melee Attack | Cận Chiến |
| Pause / Resume / Settings / Options | Tạm dừng / Tiếp tục / Cài đặt / Tùy chọn |
| New Run | Lượt Chơi Mới |
| Controller / Keyboard | Tay cầm / Bàn phím |

If a term is not in the table, pick a natural Vietnamese rendering and keep it consistent across your chunks.
