# Midnight Fight Express: English -> Vietnamese (translator brief)

Game: top-down brawler, dark humour, 90s action-movie slang, lots of swearing. You play **Babyface**, a brainwashed
sleeper-agent mercenary. A drone voice ("Droney", a friendly guide) wakes him up and sends him to clean up the **City of
Tomorrow** from crooks (the **Boss** / **Guy-On-High**, **Mr. Kingsworthy**, **Arlena**, **Lil' Tony**, the **Rat King** ...).
Text is shown in game menus, a pause screen, skill cards, enemy cards, hints, cutscene dialogue, interrogation scenes.

## Files
- Input: `E:\002.Github\043.ReverseEngine\artifacts\mfe\vi\chunks\in_NN.tsv` (one line per key: `key<TAB>English`).
- Output: `E:\002.Github\043.ReverseEngine\artifacts\mfe\vi\chunks\out_NN.tsv`, same keys, same order, `key<TAB>Tiếng Việt`.
  Write it with the file-write tool as UTF-8 (no BOM needed). Never edit `in_NN.tsv`. Do not touch any other file.
- Escapes in the files: a line break is the two characters `\n`, a backslash is `\\`. Keep them exactly as in the English line.
- When done, run `python E:\002.Github\043.ReverseEngine\artifacts\mfe\vi\check_chunk.py NN` and fix every ERROR until it prints `TOTAL ERRORS 0`.
  Do not start the game, do not run anything else heavy.

## Hard rules (the checker enforces the first four)
1. Keep every tag and placeholder exactly: `<b>` `</b>` `<i>` `</i>` `<color=#3186D6>` `<color="red">` `<color="green">` `<color="yellow">`
   `<color=\"orange\">` `</color>` `{0}` `{1}` `{0:N1}` `[HOLD]`. Same count of each. Move them with the words they wrap.
2. Same number of `\n` as the English line.
3. Never leave a line empty. Never add a tab.
4. One line per key, no extra keys, no missing keys.
5. Many lines are fragments of one sentence around a button icon, for example `Press` ... `to try again.`. Translate each fragment so
   they still read right when the icon sits between them (Vietnamese verb first: `Nhấn` ... `để thử lại.`).
6. Keep it short. Vietnamese runs 10-25 percent longer than English and some boxes are small: use the shortest natural wording
   for buttons, tabs, labels, skill titles (title case is not used in Vietnamese; keep ALL CAPS where English is ALL CAPS).
7. Use real Vietnamese with full tone marks, NFC (precomposed letters). Straight or curly quotes are both fine.
8. Keep numbers, `{0}`, units, URLs, button names as they are.

## Voice
- Menus and system text: neutral, polite, short ("Cài đặt", "Quay lại", "Bạn có muốn giữ các thiết lập này không?").
- Hints, tips, tutorials: address the player as `bạn`, plain and friendly.
- Dialogue and cutscenes: keep the swagger and jokes. The drone/guide speaks to Babyface as `cậu` and calls himself `tôi`
  (friendly, cocky). Villains are rough: `tao/mày` is allowed for villains, thugs and enemies shouting at the hero; allies and
  narrators use `tôi/cậu/anh bạn`. Keep swearing at the same strength (`đ.m` is too strong; use `khốn kiếp`, `chết tiệt`, `mẹ kiếp`, `đồ khốn`).
  Stay consistent for the same speaker across all chunks.
- Do not explain the translation, do not add notes, do not censor.

## Keep in English (proper names, puns, brands)
All `CharacterName.*` values, enemy group names (`Enemy.Name.*`: Bozos, Tone-Dawgs, PlagueBearers, RatBoys, Smugglies, Poindexters ...),
bosses and people (Babyface, Dex, Arlena, Lil' Tony, Mr. Kingsworthy, Jeff, Wesley, Chef Favreau, Droney, Rat King / The Rat King,
Guy-On-High, Assbros / Assbruhs, Mission Killitary, Ninth Street Tower, City of Tomorrow), brands, song/band names, the pun place
`Bro-tel`. Generic words inside a name may be translated only if the whole name reads naturally; when unsure keep English.
Names of clothes, skins, tattoos, body items: translate the generic item (Beanie -> `Mũ len`), keep pop-culture / pun names in English.

## Glossary (use exactly these)
| English | Tiếng Việt |
|---|---|
| Boss / The Boss / The Big Guy | Ông Trùm (Boss as a title: `Trùm`) |
| Focus (the scan ability) | Tập trung |
| Rage | Thịnh nộ |
| Parry | Gạt đòn |
| Block | Đỡ đòn |
| Counter | Phản đòn |
| Finisher | Đòn kết liễu |
| Grapple / Grab | Quặp / Tóm (enemy "grapple" attack: `đòn tóm`) |
| Roll | Lăn |
| Sprint | Chạy nước rút |
| Slide | Trượt |
| Combo | Combo |
| Light attack / Heavy attack | Đòn nhẹ / Đòn nặng |
| Secondary gun / Secondary weapon | Súng phụ / Vũ khí phụ |
| Weapon, Melee, Pistol, Rifle, Shotgun | Vũ khí, Cận chiến, Súng lục, Súng trường, Shotgun |
| Gold tooth / Golden tooth | Răng vàng |
| Hideout | Căn cứ |
| Playground | Sân tập |
| Sandbox | Sandbox |
| Dummy / Dummies | Hình nhân |
| Skills & Upgrades | Kỹ năng & Nâng cấp |
| Skill / Skill Point | Kỹ năng / Điểm kỹ năng |
| Perk | Perk |
| Progression | Tiến trình |
| Appearance | Ngoại hình |
| Levels (tab) | MÀN CHƠI |
| Level | Màn |
| Checkpoint | Điểm lưu |
| Challenge(s) | Thử thách |
| Achievement(s) | Thành tựu |
| Leaderboard | Bảng xếp hạng |
| Photo Mode | Chế độ chụp ảnh |
| Settings | Cài đặt |
| Resume / Continue | Tiếp tục |
| Restart Level | Chơi lại màn |
| Quit Game | Thoát game |
| Exit to Main Menu | Về menu chính |
| Back | Quay lại |
| Hint / Tip | Gợi ý / Mẹo |
| Unlocked / Unlock | Đã mở khóa / Mở khóa |
| Enemies / Enemy | Kẻ địch / Kẻ địch |
| Drone | Drone |
| Rank / S Rank | Hạng / Hạng S |
| Score / Time | Điểm / Thời gian |
| Health | Máu |
| Stamina (if met) | Thể lực |
| Ammo | Đạn |
| Mercenary | Lính đánh thuê |
| Sleeper agent | Điệp viên nằm vùng |
| Tattoo | Hình xăm |
| Skin | Skin |
| Cutscene | Cảnh phim |

If a term you need is not listed, pick a natural one and keep it the same inside your chunk. Do not mention the glossary in the output.
