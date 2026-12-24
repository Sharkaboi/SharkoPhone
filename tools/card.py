"""Get the stylophone's SD card ready: pack its sounds and turn GIFs into films.

Lives on the card, in STYLO. Put your files in:
  SAMPLES/<name>/     sounds for the keys: 13, one per key, or a single one, pitched across them
  TRACKS/             up to 5 backing tracks, one per touch pad
  SCREENSAVER/GIFS/   animations (GIF, WebP, APNG)
then run it. It makes SAMPLES/<name>.SND, TRACKS.SND and SCREENSAVER/FILMS/, and skips what is
already done. Any sound format will do. Needs ffmpeg, and: pip install numpy pillow
"""
import re
import struct
import subprocess
import zlib
from pathlib import Path

import numpy as np
from PIL import Image, ImageFilter, ImageOps, ImageSequence

HERE = Path(__file__).parent

# ---------------------------------------------------------------- sounds
# A .SND file is made of card blocks of 512 bytes. The first one: "SND1", the number of clips, then
# for each the block it starts at and its length in samples. The clips are mono, 32 kHz, in packets
# of 16 bytes = 30 samples: 1 byte = which guess and how many times to double the corrections, then
# 4 bits a sample, low half first (docs/LEARNING.md #50).
RATE, PACKET, IN_BLOCK = 32000, 30, 960
GUESS = [(0, 0), (32, 0), (48, 0), (60, 0), (63, 0), (80, -24), (96, -40), (104, -44), (115, -52), (98, -55),
         (112, -56), (118, -58), (122, -60), (124, -61), (126, -62), (72, -40)]  # 64ths of the last two samples


def attempt(wanted, guess, doublings, now, last):
    """Pack 30 samples one way. Returns how wrong they come out, the 4-bit numbers, the last two samples."""
    a, b = GUESS[guess]
    half = 1 << doublings >> 1
    error, fixes = 0, []
    for want in wanted:
        guessed = a * now + b * last >> 6
        fix = want - guessed + half >> doublings
        fix = -8 if fix < -8 else 7 if fix > 7 else fix
        last, now = now, guessed + (fix << doublings)
        now = -32768 if now < -32768 else 32767 if now > 32767 else now
        error += (want - now) ** 2
        fixes.append(fix & 15)
    return error, guess << 4 | doublings, fixes, now, last


def pack(path):
    """Any sound file, as (packets, number of samples)."""
    raw = subprocess.run(["ffmpeg", "-nostdin", "-v", "error", "-i", path, "-ac", "1", "-ar", str(RATE), "-f", "s16le", "-"],
                         capture_output=True, check=True).stdout
    sound = np.frombuffer(raw, np.int16).astype(int)
    x = np.pad(sound, (2, -len(sound) % IN_BLOCK))
    miss = np.stack([abs(64 * x[2:] - a * x[1:-1] - b * x[:-2]) for a, b in GUESS])  # each guess on each sample
    worst = miss.reshape(len(GUESS), -1, PACKET).max(2)
    guesses, worst = worst.argmin(0).tolist(), worst.min(0).tolist()
    packets, now, last = bytearray(), 0, 0
    for guess, most, wanted in zip(guesses, worst, x[2:].reshape(-1, PACKET).tolist()):
        need = 0  # doublings until the largest correction fits in 4 bits
        while need < 12 and 7 * 64 << need < most:
            need += 1
        # One fewer cuts off the largest corrections but makes all others finer: often better.
        _, head, fixes, now, last = min(attempt(wanted, guess, d, now, last) for d in {need, max(need - 1, 0)})
        packets.append(head)
        packets += bytes(low | high << 4 for low, high in zip(fixes[::2], fixes[1::2]))
    return bytes(packets), len(sound)


def places(files, most):
    """Which key or pad each file is for: the number its name starts with, or else its turn."""
    numbers = [int((re.match(r"\d+", file.name) or [0])[0]) for file in files]
    if not all(1 <= n <= most for n in numbers) or len(set(numbers)) < len(numbers):
        numbers = range(1, most + 1)
    return dict(zip(numbers, files))


def sounds(folder, out, most, alone=False):
    """A folder of sounds to one .SND file. alone = a single file gets no number: it is for all keys."""
    files = sorted(file for file in folder.iterdir() if file.is_file() and file.name[0] != ".")
    if not files:
        return
    mark = struct.pack("<I", zlib.crc32(repr([(f.name, f.stat().st_size, int(f.stat().st_mtime)) for f in files]).encode()))
    if out.exists() and out.read_bytes()[508:512] == mark:
        return  # made from these same files
    place = {1: files[0]} if alone and len(files) == 1 else places(files, most)
    count = 1 if alone and len(files) == 1 else most
    head, body = b"SND1" + struct.pack("<I", count), b""
    for i in range(1, count + 1):
        try:
            packets, samples = pack(place[i]) if i in place else (b"", 0)
        except subprocess.CalledProcessError as problem:
            print(f"{place[i].name}: skipped, {problem.stderr.decode(errors='replace').strip().splitlines()[-1]}")
            packets, samples = b"", 0
        head += struct.pack("<II", 1 + len(body) // 512, samples)
        body += packets
    out.write_bytes(head.ljust(508, b"\0") + mark + body)
    print(f"{out.name}: {len(place)} sound{'s' * (len(place) > 1)}, {len(body) // 1024} KB")


# ---------------------------------------------------------------- films
# A film is a list of screens, each: 2 bytes = how long it stays (ms), then 1024 bytes in the OLED's
# own order: 8 bands of 128 bytes, each byte a strip of 8 dots, lowest bit on top.
W, H = 128, 64
FASTEST = 50  # ms: the screen can't take more than 20 pictures a second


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


def films():
    for gif in sorted((HERE / "SCREENSAVER/GIFS").iterdir()):
        out = HERE / "SCREENSAVER/FILMS" / (gif.stem + ".flm")
        if out.exists() and out.stat().st_mtime >= gif.stat().st_mtime:
            continue  # done before
        try:
            screens = film(gif)
        except OSError as problem:  # not a picture, or a damaged one
            print(f"{gif.name}: skipped, {problem}")
            continue
        out.write_bytes(b"".join(screens))
        print(f"{gif.name}: {len(screens)} screens")


for folder in "SAMPLES", "TRACKS", "SCREENSAVER/GIFS", "SCREENSAVER/FILMS":
    (HERE / folder).mkdir(parents=True, exist_ok=True)
for bank in sorted((HERE / "SAMPLES").iterdir()):
    if bank.is_dir():
        sounds(bank, bank.with_name(bank.name + ".SND"), 13, alone=True)
sounds(HERE / "TRACKS", HERE / "TRACKS.SND", 5)
films()
input("Done. Press Enter to close.")
