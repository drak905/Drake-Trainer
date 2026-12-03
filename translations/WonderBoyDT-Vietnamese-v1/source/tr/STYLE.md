# Wonder Boy: The Dragon's Trap - Vietnamese translation guide

Game: 2017 remake of the Master System platformer. A hero (boy or girl) is cursed into animal forms
(Lizard, Mouse, Piranha, Lion, Hawk) in Monster Land and fights six dragons. Tone: light, friendly,
a little jokey (the pig shopkeeper, the nurse, the old-timers). Players are all ages.

## Hard rules (a checker enforces them)
1. Output is a JSON object with exactly the same keys as the input, values in Vietnamese.
2. Keep every markup tag exactly: [b] [/b] [h1]..[h4] [small] [love] [img]..[/img] etc. Keep every placeholder exactly:
   %(YEAR) %(ACTION) %(NAME) %(NUMBER) %(HOURS) %(MINUTES) %(MONTH) %(BUTTON) %(HERO) %(LOCATION) %(VERSION) %(NO)
   %(NewPlayer) %(CurrentPlayer) %d, and tokens in angle brackets like <default language> or <support@dotemu.com>.
   Placeholders stand for a word or number inserted by the game: write the sentence so it still reads well with it.
3. Keep the same number of line breaks (real newline characters, written "\n" in JSON) as the English value.
   Do not add or remove lines. Do not write a literal backslash-n.
4. Do not leave a value empty. A value that is a placeholder or symbol only (for example "%(YEAR)") stays as is.
5. If the English is ALL CAPS, answer in ALL CAPS Vietnamese (with tone marks). If it is lowercase (menu items), answer in lowercase.
   Otherwise use normal sentence case. Keep trailing punctuation style (… ! ?).
6. Use only normal Unicode Vietnamese (NFC, precomposed letters). No emoji.
7. Space is tight: menus and boxes are sized for English. Translate concisely. Prefer the shortest natural wording.
   Short prompts: 1-2 words. Long sentences: no more than about 1.25x the English length.

## Voice
- Address the player as "bạn". Narration in the neutral voice. No honorific like "quý khách".
- Dialogue (pig_chat_*, nurse_chat_*, hospital, shop thanks): natural spoken Vietnamese, each speaker keeps their personality
  (pig: gruff, salesman; nurse: kind, a bit fussy). In dialogue the speaker says "tôi" and calls the player "cậu"
  (never anh/chị/cô/em). Girl variants (*_girl) use the same words; only adapt the parts that name the hero's sex.
- Jokes: keep the joke idea in Vietnamese if you can; if a pun cannot work, use a short natural equivalent. Do not explain jokes.
- Game and brand names stay: Wonder Boy, The Dragon's Trap, Monster Land, Dotemu, Lizardcube, SEGA, Steam, Epic, Xbox, PlayStation, Nintendo, Switch.
- Key names and button names (Enter, Esc, Tab, Shift, Ctrl, F1, A/B/X/Y, L1/R2) stay as in English.

## Glossary (use exactly; add nothing new without listing it in your "terms" note)
| English | Vietnamese |
|---|---|
| Hu-Man / Hu-Girl | Hu-Man / Hu-Girl (keep, pun) |
| Lizard-Man / Lizard-Girl | Người Thằn Lằn / Cô Thằn Lằn |
| Mouse-Man / Mouse-Girl | Người Chuột / Cô Chuột |
| Piranha-Man / Piranha-Girl | Người Cá Piranha / Cô Cá Piranha |
| Lion-Man / Lion-Girl | Người Sư Tử / Cô Sư Tử |
| Hawk-Man / Hawk-Girl | Người Chim Ưng / Cô Chim Ưng |
| Boy / Girl (hero select) | Chàng trai / Cô gái |
| Meka Dragon | Rồng Meka |
| Mummy Dragon | Rồng Xác Ướp |
| Dragon Zombie | Rồng Zombie |
| Captain Dragon | Rồng Thuyền Trưởng |
| Daimyo Dragon | Rồng Daimyo |
| Vampire Dragon | Rồng Ma Cà Rồng |
| Charm Stone / Stone | Đá Bùa / Đá |
| Sword / Shield / Armor | Kiếm / Khiên / Giáp |
| Legendary, Ivory, Mithril, Shogun, Crystal | Huyền Thoại, Ngà, Mithril, Shogun, Pha Lê |
| Fireball, Tornado, Arrow, Boomerang, Thunder | Cầu Lửa, Lốc Xoáy, Mũi Tên, Boomerang, Sấm Sét |
| Key | Chìa Khóa |
| Potion | Bình Thuốc |
| Heart / Large Heart / Small Heart / Heart Container | Tim / Tim Lớn / Tim Nhỏ / Bình Chứa Tim |
| Gold | Vàng |
| attack / defense (stats) | tấn công / phòng thủ |
| Nurse / Pig | Y tá / Lợn |
| Hospital / Shop / Village | Bệnh viện / Cửa hàng / Làng |
| save / save slot / load | lưu / ô lưu / tải |
| New game / Continue | Trò chơi mới / Tiếp tục |
| Options / Settings | Tùy chọn / Cài đặt |
| Video / Audio / Controls | Hình ảnh / Âm thanh / Điều khiển |
| Keyboard / Gamepad | Bàn phím / Tay cầm |
| Pause / Resume / Return to title | Tạm dừng / Tiếp tục / Về màn hình chính |
| Select / Buy / Close / Equip / Exit / Back / Yes / No | Chọn / Mua / Đóng / Trang bị / Thoát / Quay lại / Có / Không |
| Easy / Normal / Hard / Extreme | Dễ / Bình thường / Khó / Cực khó |
| Trophy / Achievement | Cúp / Thành tựu |
| Gallery | Thư viện |
| Retro (mode) | Retro |
| Fullscreen / Windowed | Toàn màn hình / Cửa sổ |
| Language | Ngôn ngữ |

## Delivery
Write the translated JSON to the output path you are given, UTF-8, `ensure_ascii=False`.
Then run: python E:\002.Github\043.ReverseEngine\artifacts\wbdt\vi\parity.py chunk <en.json> <vi.json>
and fix everything it reports until it prints "PARITY OK".
In your final message list: the number of keys, any terms you had to invent (English -> Vietnamese), and any keys where you were unsure.
Do not edit any other file.
