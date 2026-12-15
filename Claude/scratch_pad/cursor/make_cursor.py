from PIL import Image
rows = [
    "K...........",
    "KK..........",
    "KWK.........",
    "KWWK........",
    "KWWWK.......",
    "KWWWWK......",
    "KWWWWWK.....",
    "KWWWWWWK....",
    "KWWWWWWWK...",
    "KWWWWWWWWK..",
    "KWWWWWWWWWK.",
    "KWWWWWKKKKKK",
    "KWWKWWK.....",
    "KWK.KWWK....",
    "KK..KWWK....",
    "K....KWWK...",
    ".....KWWK...",
    "......KWWK..",
    "......KKKK..",
]
colors = {"K": (0, 0, 0), "W": (255, 255, 255), ".": (255, 0, 255)}
assert all(len(r) == 12 for r in rows) and len(rows) == 19
img = Image.new("RGB", (12, 19))
for y, r in enumerate(rows):
    for x, c in enumerate(r):
        img.putpixel((x, y), colors[c])
img.save("/home/user/FreeARDU/assets/cursor.bmp", format="BMP")
print("ok")
