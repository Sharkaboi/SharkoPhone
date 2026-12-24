"""Turn GIFs into films for the stylophone's screensaver.

Lives on the SD card, in STYLO/SCREENSAVER. Put animations (GIF, WebP, APNG) in GIFS/, then run it:
each new one becomes a .flm file in FILMS/. Needs Pillow: pip install pillow

A film is a list of screens, each: 2 bytes = how long it stays (ms), then 1024 bytes in the OLED's
own order: 8 bands of 128 bytes, each byte a strip of 8 dots, lowest bit on top.
"""
from pathlib import Path
from PIL import Image, ImageFilter, ImageOps, ImageSequence

W, H = 128, 64
FASTEST = 50  # ms: the screen can't take more than 20 pictures a second
HERE = Path(__file__).parent


def shrink(picture):
    """Fill the screen, but cut off a third at most."""
    w, h = picture.size
    wide, high = W / w, H / h
    scale = min(max(wide, high), 1.5 * min(wide, high))
    small = picture.convert("RGBA").resize((round(w * scale), round(h * scale)), Image.BOX)
    screen = Image.new("RGBA", (W, H), "black")
    screen.alpha_composite(small.crop(((small.width - W) // 2, (small.height - H) // 2,
                                       (small.width + W) // 2, (small.height + H) // 2)))
    return screen.convert("L")


def dots(grey):
    """Grey to black and white. Stretch the contrast, sharpen, then make each dot plainly black or
    white and hand part of the error to its neighbours (Atkinson's method, LEARNING #47)."""
    grey = ImageOps.autocontrast(grey, cutoff=6).filter(ImageFilter.UnsharpMask(1.5, 200, 0))
    left = {(x, y): float(grey.getpixel((x, y))) for y in range(H) for x in range(W)}
    screen = bytearray(W * H // 8)
    for y in range(H):
        for x in range(W):
            lit = left[x, y] > 127
            screen[y // 8 * W + x] |= lit << y % 8
            share = (left[x, y] - 255 * lit) / 8
            for spot in (x + 1, y), (x + 2, y), (x - 1, y + 1), (x, y + 1), (x + 1, y + 1), (x, y + 2):
                if spot in left:
                    left[spot] += share
    return bytes(screen)


def film(path):
    screens, wait = [], 0
    for picture in ImageSequence.Iterator(Image.open(path)):
        ms = picture.info.get("duration", 0)
        wait += ms if ms >= 20 else 100  # "as fast as you can": browsers take 0.1 s
        if wait >= FASTEST or not screens:  # too quick: skip it, and let the next one stay longer
            screens.append(min(int(wait), 65535).to_bytes(2, "little") + dots(shrink(picture)))
            wait = 0
    return screens


(HERE / "GIFS").mkdir(exist_ok=True)
(HERE / "FILMS").mkdir(exist_ok=True)
for gif in sorted((HERE / "GIFS").iterdir()):
    out = HERE / "FILMS" / (gif.stem + ".flm")
    if out.exists() and out.stat().st_mtime >= gif.stat().st_mtime:
        continue  # done before
    try:
        screens = film(gif)
    except OSError as problem:  # not a picture, or a damaged one
        print(f"{gif.name}: skipped, {problem}")
        continue
    out.write_bytes(b"".join(screens))
    print(f"{gif.name}: {len(screens)} screens")
input("Done. Press Enter to close.")
