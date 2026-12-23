# ScourgeBringer Vietnamese translation guide

## Goal
Translate the English strings in the assigned `section-N.json` files into natural Vietnamese game-localization text.

## Input format
`D:\Developer\ScourgeBringer-Vietnamese\work\sections\section-N.json`

```json
{
  "section": 0,
  "source": "EN",
  "count": 104,
  "entries": [
    { "id": 0, "text": "SLUG KEBAB" },
    { "id": 1, "text": "Gives back 1 HP" }
  ]
}
```

## Required output format
Write exactly one JSON file per assigned section:

`D:\Developer\ScourgeBringer-Vietnamese\work\translations\section-N.json`

```json
{
  "section": 0,
  "translations": {
    "0": "KEBAB SÊN",
    "1": "Hồi 1 HP"
  }
}
```

Rules:
- Include **every** entry from the source section, keyed by the decimal id as a string.
- Output valid JSON only. No Markdown fence, no comments, no extra text in the file.
- Use UTF-8 Vietnamese text with precomposed diacritics (NFC), not combining marks.
- Do not change the section file or any other file.

## Preservation rules
- Preserve every `\n` newline, leading/trailing space, blank line, `<3`, `%`, number, punctuation mark, and uppercase/lowercase intent.
- There are no `{0}`-style placeholders in this game. If you see one anyway, keep it unchanged.
- Keep `MISSING_STRING` exactly as `MISSING_STRING`.
- Keep proper names unchanged: `Kyhra`, `Garo`, `Greed`, `Peppy`, `Xip'os`, `Lefanu`, `ScourgeBringer`, `BLAST.32`, `Nexus`, `Chaos Roots`.
- Keep `BLAST.32` exactly, including the dot and digits.
- For item/upgrade names written in ALL CAPS, keep the Vietnamese name in ALL CAPS.
- Enemy/boss names in ALL CAPS should also stay ALL CAPS when they are names.
- Do not add notes or explanations inside the translated string.

## Glossary (use consistently)
- Blood = Máu
- Blood droplets = giọt máu
- Judge Blood = Máu Thẩm phán
- Judge = Thẩm phán
- Blessing = Phước lành
- Altar of Blood = Bàn thờ Máu
- Fury = Cuồng nộ
- Smash = Cú đập / Đập
- Dash = Lướt
- HP = HP
- max HP = HP tối đa
- damage = sát thương
- stun / stunned = choáng
- cooldown = thời gian hồi
- reload = nạp đạn
- ammo = đạn
- Realm = Cõi
- Guardian = Hộ vệ
- Boss = trùm
- Mini-boss = tiểu trùm
- Devil = Ác quỷ
- Creature = Sinh vật
- Construct = Cỗ máy
- Spore = Bào tử
- Prism = Lăng kính
- Sentinel = Vệ binh
- bot = robot
- Jello = Thạch
- Slug = Sên
- Wasp = Ong bắp cày
- Bomb = Bom
- Weapon = vũ khí
- Skill = kỹ năng
- Mod = mod
- Combo = combo
- Room = phòng
- Shop = cửa hàng
- Trial = Thử thách
- Secret = Bí mật
- Fast travel = Dịch chuyển nhanh
- Save = lưu
- Profile = hồ sơ
- Achievement = thành tựu
- Trophy = cúp
- Challenge = thử thách
- Difficulty = độ khó
- Chaos = Hỗn mang

## Style
- Natural Vietnamese, concise enough for a game UI.
- Menus and buttons: short and imperative.
- Lore/dialogue: keep the speaker's tone. Greed is playful and sly; Garo is old, tired and coughing.
- Do not over-explain. Prefer common gaming terms Vietnamese players recognize.
- If an English pun cannot survive, write a natural Vietnamese line with the same intent.
