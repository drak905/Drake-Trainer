import os
import shutil
import numpy as np
from PIL import Image, ImageDraw, ImageFont

ROOT_GAME = r"E:\GOGGalaxy\FRAMED Collection\assets"
OUT_MOD = r"E:\002.Github\043.ReverseEngine\artifacts\framed\vi\mod"
PREVIEW_DIR = r"E:\002.Github\043.ReverseEngine\artifacts\framed\vi"

FONT_PATH = r"E:\002.Github\043.ReverseEngine\portable-patch\DuckParadox-Vietnamese-v1\payload\BepInEx\plugins\DuckParadoxVI\BeVietnamPro-Bold.ttf"
if not os.path.exists(FONT_PATH):
    raise FileNotFoundError(FONT_PATH)

# Exact FRAMED Collection palette
CRIMSON = (227, 4, 15, 255)
CRIMSON_DARK = (161, 20, 27, 255)
CYAN = (57, 194, 223, 255)
CYAN_DARK = (41, 138, 160, 255)
WHITE = (255, 255, 255, 255)
GRAY_DOWN = (154, 154, 154, 255)
BLACK = (0, 0, 0, 255)


def measure_segments(segments, font_size, cond=0.76):
    font = ImageFont.truetype(FONT_PATH, font_size)
    # Render using consistent alphabet baseline so all lines share identical cap height!
    tmp = Image.new("RGBA", (3200, font_size * 4), (0, 0, 0, 0))
    drw = ImageDraw.Draw(tmp)
    # Measure standard cap baseline (ASCII 'H' top to 'H' bottom)
    hb = drw.textbbox((20, font_size * 2), "H", font=font, anchor="ls")
    cap_top, base_y = hb[1], font_size * 2
    x = 20
    for txt, col in segments:
        drw.text((x, base_y), txt, font=font, fill=col, anchor="ls")
        x += int(round(drw.textlength(txt, font=font)))
    arr = np.array(tmp)
    ys, xs = np.where(arr[:, :, 3] > 8)
    if len(xs) == 0:
        return Image.new("RGBA", (1, 1), (0, 0, 0, 0)), 0, 0
    x0, x1 = int(xs.min()), int(xs.max()) + 1
    # Keep fixed padding above cap_top (diacritic headroom) and below base_y (dot-below headroom)
    y0 = min(int(ys.min()), cap_top)
    y1 = max(int(ys.max()) + 1, base_y + 1)
    crop = tmp.crop((x0, y0, x1, y1))
    cw = max(1, int(round(crop.width * cond)))
    return crop.resize((cw, crop.height), Image.Resampling.LANCZOS), cap_top - y0, base_y - y0


def render_single_line(segments, width, height, pad_x=2, cap_h=30, align="left", cond=0.75, underline_col=None, underline_y=65):
    max_w = max(8, width - pad_x * 2)
    fs = int(cap_h * 1.45)
    img, c_off, b_off = measure_segments(segments, fs, cond=cond)
    # Shrink ONLY if horizontal width exceeds max_w OR vertical height exceeds canvas height
    while fs >= 14 and (img.width > max_w or img.height > height - 2):
        fs -= 1
        img, c_off, b_off = measure_segments(segments, fs, cond=cond)

    out = Image.new("RGBA", (width, height), (0, 0, 0, 0))
    if align == "center":
        px = (width - img.width) // 2
    elif align == "right":
        px = width - pad_x - img.width
    else:
        px = pad_x
    if underline_col is not None:
        # Leave crisp breathing room above underline bar so under-dots (Ạ/Ặ/Ộ) never touch the bar
        py = max(1, (underline_y - 14) - b_off)
        if py + img.height >= underline_y - 3:
            py = max(1, (underline_y - 4) - img.height)
        drw = ImageDraw.Draw(out)
        drw.rectangle([2, underline_y - 1, width - 3, underline_y + 1], fill=underline_col)
    else:
        # Center the capital-height band vertically while keeping diacritics inside canvas
        cap_mid = (c_off + b_off) // 2
        py = (height // 2) - cap_mid
        py = max(1, min(height - img.height - 1, py))
    out.paste(img, (px, py), img)
    return out


def render_two_lines(lines_segments, width, height, cap_h=28, cond=0.73):
    max_w = width - 16
    fs = int(cap_h * 1.45)
    res = None
    while fs >= 14:
        cands = [measure_segments(segs, fs, cond=cond) for segs in lines_segments]
        tot_h = sum(c[0].height for c in cands) + 6
        if max(c[0].width for c in cands) <= max_w and tot_h <= height - 2:
            res = cands
            break
        fs -= 1
    if res is None:
        res = [measure_segments(segs, 22, cond=cond) for segs in lines_segments]
    imgs = [c[0] for c in res]
    out = Image.new("RGBA", (width, height), (0, 0, 0, 0))
    gap = max(4, (height - sum(c.height for c in imgs)) // 3)
    y = max(1, (height - (sum(c.height for c in imgs) + gap)) // 2)
    for c in imgs:
        px = (width - c.width) // 2
        out.paste(c, (px, y), c)
        y += c.height + gap
    return out


def save_mod(rel_path, img):
    dst = os.path.join(OUT_MOD, rel_path.replace("/", os.sep))
    os.makedirs(os.path.dirname(dst), exist_ok=True)
    img.save(dst, "PNG")
    return dst


def main():
    if os.path.exists(OUT_MOD):
        shutil.rmtree(OUT_MOD)
    os.makedirs(OUT_MOD, exist_ok=True)

    written = []

    # 1. Keep crisp original iconic FRAMED / FRAMED 2 buttons & levelSelect headers from base/win
    #    Wait: keep exact 278x43 / 456x70 original textures for FRAMED & FRAMED 2 brand titles
    for mod_rel, game_rel in [
        ("ui/title/btn_f1.png", "base/ui/title/btn_f1.png"),
        ("ui/title/btn_f1_down.png", "base/ui/title/btn_f1_down.png"),
        ("ui/title/btn_f2.png", "base/ui/title/btn_f2.png"),
        ("ui/title/btn_f2_down.png", "base/ui/title/btn_f2_down.png"),
        ("ui/levelSelect/lbl_f1_Title.png", "win/ui/levelSelect/lbl_f1_Title.png"),
        ("ui/levelSelect/lbl_f2_Title.png", "win/ui/levelSelect/lbl_f2_Title.png"),
    ]:
        dst = os.path.join(OUT_MOD, mod_rel.replace("/", os.sep))
        os.makedirs(os.path.dirname(dst), exist_ok=True)
        shutil.copy2(os.path.join(ROOT_GAME, game_rel.replace("/", os.sep)), dst)
        written.append(mod_rel)

    # 2. Title label (BỘ SƯU TẬP FRAMED, 456x70 matching french/base width & underline y=65)
    save_mod("ui/title/lbl_collection.png", render_single_line(
        [("BỘ SƯU TẬP FRAMED", WHITE)], 456, 70, pad_x=2, cap_h=34, align="left", cond=0.70, underline_col=WHITE, underline_y=65
    ))
    written.append("ui/title/lbl_collection.png")

    # 3. Single-line buttons & labels (match french widths 517x43 / 278x43 / 380x43 safely!)
    #    Use base widths for short labels and french width (517) where longer Vietnamese needs breathing room cleanly left-aligned.
    singles = [
        ("ui/title/btn_settings.png", 380, 43, [("CÀI ĐẶT", WHITE)], "left"),
        ("ui/title/btn_settings_down.png", 380, 43, [("CÀI ĐẶT", GRAY_DOWN)], "left"),
        ("ui/title/btn_quit.png", 278, 43, [("THOÁT", WHITE)], "left"),
        ("ui/title/btn_quit_down.png", 278, 43, [("THOÁT", GRAY_DOWN)], "left"),

        ("ui/levelSelect/btn_mainmenu.png", 440, 43, [("MENU CHÍNH", WHITE)], "left"),
        ("ui/levelSelect/btn_mainmenu_down.png", 440, 43, [("MENU CHÍNH", GRAY_DOWN)], "left"),

        ("ui/settings/lbl_audio.png", 380, 43, [("ÂM THANH", WHITE)], "left"),
        ("ui/settings/lbl_windowed.png", 380, 43, [("CỬA SỔ", WHITE)], "left"),
        ("ui/settings/lbl_resolution.png", 420, 43, [("ĐỘ PHÂN GIẢI", WHITE)], "left"),
        ("ui/settings/lbl_reset.png", 517, 43, [("ĐẶT LẠI TIẾN TRÌNH", WHITE)], "left"),
        ("ui/settings/btn_controls.png", 380, 43, [("ĐIỀU KHIỂN", WHITE)], "left"),
        ("ui/settings/btn_controls_down.png", 380, 43, [("ĐIỀU KHIỂN", GRAY_DOWN)], "left"),
        ("ui/settings/btn_menu.png", 380, 43, [("MENU", WHITE)], "left"),
        ("ui/settings/btn_menu_down.png", 380, 43, [("MENU", GRAY_DOWN)], "left"),
        ("ui/settings/btn_menu_back.png", 380, 43, [("QUAY LẠI", WHITE)], "left"),
        ("ui/settings/btn_menu_backdown.png", 380, 43, [("QUAY LẠI", GRAY_DOWN)], "left"),
        ("ui/btn_menu_back.png", 380, 43, [("QUAY LẠI", WHITE)], "left"),
        ("ui/btn_menu_backdown.png", 380, 43, [("QUAY LẠI", GRAY_DOWN)], "left"),

        ("ui/btn_yes.png", 108, 42, [("CÓ", BLACK)], "center"),
        ("ui/btn_yesdown.png", 108, 42, [("CÓ", GRAY_DOWN)], "center"),
        ("ui/btn_no.png", 188, 42, [("KHÔNG", BLACK)], "center"),
        ("ui/btn_nodown.png", 188, 42, [("KHÔNG", GRAY_DOWN)], "center"),
    ]
    for rel, w, h, segs, al in singles:
        save_mod(rel, render_single_line(segs, w, h, pad_x=2, cap_h=30, align=al, cond=0.75))
        written.append(rel)

    # 4. Underlined Section Headings (455x70)
    for rel, txt in [
        ("ui/settings/lbl_settings.png", "CÀI ĐẶT"),
        ("ui/settings/lbl_controls.png", "ĐIỀU KHIỂN"),
    ]:
        save_mod(rel, render_single_line(
            [(txt, WHITE)], 455, 70, pad_x=2, cap_h=38, align="left", cond=0.75, underline_col=WHITE, underline_y=64
        ))
        written.append(rel)

    # 5. Two-line confirmation dialog prompts (black on light popup card)
    dialogs = [
        ("ui/lbl_quitconfimation.png", 720, 95, [
            [("BẠN CÓ CHẮC MUỐN", BLACK)],
            [("THOÁT TRÒ CHƠI?", BLACK)],
        ]),
        ("ui/settings/lbl_confirmchanges.png", 720, 95, [
            [("BẠN CÓ MUỐN XÁC NHẬN", BLACK)],
            [("CÁC THIẾT LẬP NÀY?", BLACK)],
        ]),
        ("ui/settings/lbl_resetF1.png", 760, 95, [
            [("BẠN CÓ CHẮC MUỐN XÓA", BLACK)],
            [("TIẾN TRÌNH ", BLACK), ("FRAMED", CRIMSON), ("?", BLACK)],
        ]),
        ("ui/settings/lbl_resetF2.png", 760, 95, [
            [("BẠN CÓ CHẮC MUỐN XÓA", BLACK)],
            [("TIẾN TRÌNH ", BLACK), ("FRAMED ", CRIMSON), ("2", CYAN), ("?", BLACK)],
        ]),
    ]
    for rel, w, h, lines_segs in dialogs:
        save_mod(rel, render_two_lines(lines_segs, w, h, cap_h=31, cond=0.73))
        written.append(rel)

    # 6. controls_pc.png (2880x1620): preserve exact gamepad artwork, red guide lines & keyboard keycaps!
    ctrl_src = Image.open(os.path.join(ROOT_GAME, r"base\ui\settings\controls_pc.png")).convert("RGBA")
    arr = np.array(ctrl_src)
    # Exact regions where English labels sit (preserve any red line pixels R > G + 35)
    erase_boxes = [
        (1380, 272, 1650, 322),  # PLAY / PAUSE (gamepad top-center)
        (1950, 286, 2360, 336),  # RESET SCENE / MENU (gamepad top-right)
        (1920, 380, 2240, 428),  # FAST FORWARD (gamepad upper-right)
        (1920, 548, 2240, 598),  # CANCEL / BACK (gamepad mid-right)
        (1920, 720, 2410, 770),  # SELECT / UNSELECT PANEL (gamepad lower-right)
        (460,  438,  885, 488),  # RESET SCENE / MENU (gamepad left)
        (600,  684,  885, 732),  # MOVE PANEL (gamepad lower-left)
        # Left keyboard column
        (980, 1160, 1480, 1365),
        # Right keyboard column
        (1618, 1160, 2050, 1365),
    ]
    for x0, y0, x1, y1 in erase_boxes:
        sub = arr[y0:y1, x0:x1]
        is_red = (sub[:, :, 0].astype(int) - sub[:, :, 1].astype(int)) > 35
        keep = is_red
        sub[~keep, 3] = 0
        arr[y0:y1, x0:x1] = sub

    ctrl_vi = Image.fromarray(arr)
    labels = [
        # (text, align, anchor_x, y_mid, height_px)
        ("CHƠI / TẠM DỪNG",    "center", 1519, 295, 31),
        ("LÀM LẠI MÀN / MENU", "left",  1960, 310, 31),
        ("TUA NHANH",          "left",  1931, 404, 30),
        ("HỦY / QUAY LẠI",     "left",  1931, 572, 31),
        ("CHỌN / BỎ CHỌN Ô",   "left",  1930, 745, 31),
        ("LÀM LẠI MÀN / MENU", "right",  872, 461, 31),
        ("DI CHUYỂN Ô",        "right",  874, 707, 30),

        ("CHƠI / TẠM DỪNG",    "left",   987, 1182, 30),
        ("CHỌN / BỎ CHỌN Ô",   "left",   987, 1234, 30),
        ("TUA NHANH",          "left",   987, 1287, 30),
        ("LÀM LẠI MÀN / MENU", "left",   987, 1338, 30),

        ("DI CHUYỂN Ô LÊN",    "left",  1625, 1183, 30),
        ("DI CHUYỂN Ô XUỐNG",  "left",  1625, 1235, 30),
        ("DI CHUYỂN Ô TRÁI",   "left",  1625, 1287, 30),
        ("DI CHUYỂN Ô PHẢI",   "left",  1624, 1339, 30),
    ]
    for txt, al, ax, ymid, th in labels:
        stamp, c_off, b_off = measure_segments([(txt, WHITE)], 42, cond=0.73)
        cap_px = max(1, b_off - c_off)
        scale = th / cap_px
        stamp = stamp.resize((max(1, int(round(stamp.width * scale))), max(1, int(round(stamp.height * scale)))), Image.Resampling.LANCZOS)
        cap_mid = int(round(((c_off + b_off) / 2.0) * scale))
        px = ax if al == "left" else (ax - stamp.width)
        if al == "center":
            px = ax - stamp.width // 2
        py = ymid - cap_mid
        ctrl_vi.paste(stamp, (px, py), stamp)

    save_mod("ui/settings/controls_pc.png", ctrl_vi)
    written.append("ui/settings/controls_pc.png")
    dark_bg = Image.new("RGBA", ctrl_vi.size, (24, 24, 28, 255))
    dark_bg.alpha_composite(ctrl_vi)
    dark_bg.resize((1280, 720), Image.Resampling.LANCZOS).save(os.path.join(PREVIEW_DIR, "controls_preview.png"))

    # 7. Contact sheet preview on dark backdrop (with light card behind black confirmation labels)
    sheet = Image.new("RGBA", (1400, 980), (24, 24, 28, 255))
    drw = ImageDraw.Draw(sheet)
    x, y = 20, 20
    col_w = 660
    for rel in written:
        if rel == "ui/settings/controls_pc.png" or rel.endswith("_down.png") or rel.endswith("down.png") or rel.startswith("ui/btn_menu_back"):
            continue
        im = Image.open(os.path.join(OUT_MOD, rel.replace("/", os.sep))).convert("RGBA")
        # Draw light box for black text
        is_black_txt = any(k in rel for k in ("lbl_quitconfimation", "lbl_confirmchanges", "lbl_resetF", "btn_yes", "btn_no"))
        bg_col = (232, 232, 235, 255) if is_black_txt else (42, 42, 48, 255)
        scale = min(1.0, (col_w - 20) / im.width)
        dw, dh = int(im.width * scale), int(im.height * scale)
        im_s = im.resize((dw, dh), Image.Resampling.LANCZOS)
        drw.rectangle([x, y, x + col_w - 10, y + dh + 16], fill=bg_col, outline=(85, 85, 95, 255))
        sheet.paste(im_s, (x + 8, y + 8), im_s)
        y += dh + 24
        if y > 880:
            y = 20
            x += col_w + 15
    sheet.save(os.path.join(PREVIEW_DIR, "preview_sheet.png"))
    print(f"Generated {len(written)} Vietnamese PNG assets into {OUT_MOD}")


if __name__ == "__main__":
    main()
