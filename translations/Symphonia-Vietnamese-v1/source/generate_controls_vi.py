"""Generate UI_ControlsVI_XBox.png (1920x1080 RGBA) from extracted UI_ControlsENG_XBox.png."""
import os
from PIL import Image, ImageDraw, ImageFont
import numpy as np

HERE = os.path.dirname(os.path.abspath(__file__))
ART_DIR = r"E:\002.Github\043.ReverseEngine\artifacts\symphonia"
SRC_PNG = os.path.join(ART_DIR, "UI_ControlsENG_XBox.png")
OUT_PNG = os.path.join(HERE, "UI_ControlsVI_XBox.png")
PREV_PNG = os.path.join(ART_DIR, "preview_UI_ControlsVI_XBox.png")

FONT_REG = r"C:\Windows\Fonts\pala.ttf"
if not os.path.exists(FONT_REG):
    FONT_REG = r"C:\Windows\Fonts\times.ttf"

im = Image.open(SRC_PNG).convert("RGBA")
arr = np.array(im)

# Erase ONLY the 7 original English text boxes (zero overlap with leader lines or ornaments)
clear_boxes = [
    (800, 72, 1120, 145),   # Controls
    (360, 340, 501, 400),   # LB: Poke
    (360, 615, 501, 675),   # LS/DPad: Move
    (1425, 270, 1580, 325), # Start: Pause
    (1425, 340, 1580, 400), # RB: Poke
    (1425, 445, 1665, 510), # Y: Play Violin
    (1422, 605, 1580, 670), # ABX: Jump
]
for x0, y0, x1, y1 in clear_boxes:
    arr[y0:y1, x0:x1] = 0

out = Image.fromarray(arr, mode="RGBA")
draw = ImageDraw.Draw(out)

f_title = ImageFont.truetype(FONT_REG, 68)
f_label = ImageFont.truetype(FONT_REG, 44)
white = (255, 255, 255, 255)

# Draw Vietnamese labels aligned to exact ENG/FR baselines
draw.text((960, 132), "Điều khiển", font=f_title, fill=white, anchor="ms")
draw.text((494, 386), "Đâm vĩ", font=f_label, fill=white, anchor="rs")
draw.text((493, 662), "Di chuyển", font=f_label, fill=white, anchor="rs")
draw.text((1431, 314), "Tạm dừng", font=f_label, fill=white, anchor="ls")
draw.text((1431, 386), "Đâm vĩ", font=f_label, fill=white, anchor="ls")
draw.text((1431, 491), "Chơi vĩ cầm", font=f_label, fill=white, anchor="ls")
draw.text((1425, 648), "Nhảy", font=f_label, fill=white, anchor="ls")

out.save(OUT_PNG)

bg = Image.new("RGBA", out.size, (26, 28, 36, 255))
bg.alpha_composite(out)
bg.save(PREV_PNG)
print(f"Wrote {OUT_PNG} ({os.path.getsize(OUT_PNG)} bytes) and preview {PREV_PNG}")
