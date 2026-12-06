# Spelunky HD -> Vietnamese: rules and glossary (read fully before translating)

Game: Spelunky HD (Mossmouth). A cave explorer with whip, bombs, ropes. Playful, short, a little jokey text. Menu and HUD text must stay SHORT (small boxes, a bitmap font).

## Hard rules (a checker enforces them)
1. Keep every `@X` mark exactly (`@A @B @X @Y @L @S @-` ...), same count, usually same place (they are button pictures). Keep `*` (line break), `#`, `$`, `&`, `{ } [ ] < >` and digits exactly as in English, same count.
2. Keep leading and trailing spaces exactly (e.g. `Whip/Action: ` ends with a space; ` to build this shortcut.` starts with a space). Some lines are sentence halves joined by the game: translate each half so the pair reads right (the checker only checks spaces).
3. One line out for one line in. No tab, no line break inside a text.
4. Use only Vietnamese letters with the 134 standard Vietnamese letters plus ASCII and the punctuation already in the English text (`! . ' , - ? : / ( ) &`). Use the plain apostrophe ' and three dots `...` as in English. No curly quotes, no emoji, no em dash.
5. Length: UI lines should be at most about 1.4x the English length (menus, buttons, HUD, settings, controls, shop). Long story and journal text may be about 1.3x. If a good Vietnamese word is long, pick a shorter one.
6. All capitals stay capitals: if English is `HIGH SCORES`, write `ĐIỂM CAO` (all caps, with marks).
7. Shopkeeper names (IDS_SHOPKEEPER_NAME*) are not translated and are not in your files. Proper names inside text stay: Ahkmed, Bob, Cosmo, Dirk, Frank, ... Olmec, Yama, Kali, Anubis, Spelunky, Xbox LIVE.

## Style
- The player is addressed as `bạn`. The narrator in the intro and in "I ..." lines (game over, level feelings) is the explorer: `tôi`.
- Shopkeepers speak to the player: friendly, short: `Chào mừng đến Tiệm Tạp Hóa của Ahkmed!`.
- Keep the jokes; do not explain them.
- Natural Vietnamese, not word by word. Sentence case like English (English capitals in a title -> Title case words are fine).

## Glossary (use these exact words)
| English | Vietnamese |
|---|---|
| Spelunky | Spelunky |
| cave / caves | hang / hang động |
| adventure | Phiêu lưu |
| Deathmatch | Đấu Sinh Tử |
| bomb / bombs | bom |
| rope / ropes | dây thừng |
| whip | roi da |
| health / hearts | máu |
| damsel | tiểu thư |
| golden idol | tượng vàng |
| treasure / loot | kho báu / chiến lợi phẩm |
| gold, gems | vàng, đá quý |
| crate | thùng gỗ |
| chest | rương |
| shop / shopkeeper | cửa hàng / chủ tiệm |
| General Store | Tiệm Tạp Hóa |
| Specialty Shop | Tiệm Đặc Biệt |
| Clothing Shop | Tiệm Quần Áo |
| Bomb Shop | Tiệm Bom |
| Weapon Shop | Tiệm Vũ Khí |
| Kissing Parlor | Tiệm Hôn |
| Hired Hands | Tiệm Thuê Người |
| Wheel of Prizes | Vòng Quay Trúng Thưởng |
| Black Market | Chợ Đen |
| Tunnel Man | Người Đào Hầm |
| Journal | Nhật ký |
| Places / Monsters / Items | Địa điểm / Quái vật / Vật phẩm |
| Mines / Jungle (Lush) / Ice Caves / Temple / Hell | Hầm Mỏ / Rừng Rậm / Hang Băng / Đền Thờ / Địa Ngục |
| score / best score | điểm / điểm cao nhất |
| leaderboard(s) | bảng xếp hạng |
| gamertag | Gamertag |
| level | màn |
| player | người chơi |
| Resume / Restart / Exit Game | Tiếp tục / Chơi lại / Thoát game |
| Settings / Options / Controls | Cài đặt / Tùy chọn / Điều khiển |
| Back | Quay lại |
| Yes / No | Có / Không |
| yeti | yeti |
| caveman | người tiền sử |
| snake / spider / bat / frog | rắn / nhện / dơi / ếch |
| shotgun / pistol / compass | súng săn / súng lục / la bàn |
| ankh | ankh |
| udjat eye | mắt udjat |
| jetpack / cape | jetpack / áo choàng |
| mattock / pickaxe | cuốc chim / cuốc |
| Kali | Kali (altar = bàn thờ, sacrifice = hiến tế) |

If a term is not here, choose one natural term and use it the same way everywhere in your files.
