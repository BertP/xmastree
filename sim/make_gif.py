import sys, glob
from PIL import Image
d, out = sys.argv[1], sys.argv[2]
S = 10  # Pixelvergroesserung; LEDs als runde Punkte auf schwarz
frames = []
for p in sorted(glob.glob(d + "/f*.ppm")):
    im = Image.open(p).convert("RGB")
    big = Image.new("RGB", (im.width * S, im.height * S), (8, 8, 8))
    px = im.load(); bp = big.load()
    for y in range(im.height):
        for x in range(im.width):
            c = px[x, y]
            for dy in range(1, S - 1):
                for dx in range(1, S - 1):
                    if (dx - S/2) ** 2 + (dy - S/2) ** 2 <= (S/2 - 0.5) ** 2:
                        bp[x * S + dx, y * S + dy] = c
    frames.append(big)
frames[0].save(out, save_all=True, append_images=frames[1:], duration=40, loop=0)
