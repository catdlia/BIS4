# Створює тестові зображення для лабораторної роботи 4.
# Великі однотонні області потрібні для порівняння ECB і CBC.
#
#   python3 tests/make_images.py

import os
from PIL import Image, ImageDraw, ImageFont

W, H = 320, 240

img = Image.new("RGB", (W, H), (255, 255, 255))
d = ImageDraw.Draw(img)

d.rectangle((0, 0, W, 60), fill=(20, 40, 160))
d.rectangle((0, 180, W, H), fill=(30, 140, 60))
d.ellipse((190, 70, 300, 170), fill=(200, 30, 30))
d.rectangle((30, 80, 150, 160), fill=(0, 0, 0))
d.polygon([(30, 80), (90, 40), (150, 80)], fill=(240, 200, 0))

font = ImageFont.load_default(size=36)
d.text((60, 10), "BIS LAB 4", fill=(255, 255, 255), font=font)

out = os.path.join(os.path.dirname(__file__), "data")

img.save(os.path.join(out, "sample.bmp"))
img.save(os.path.join(out, "sample.png"))
