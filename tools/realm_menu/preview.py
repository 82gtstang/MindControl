"""Draw the game's menus to PNG files. usage: preview.py OUT_DIR [WIDTH HEIGHT [PAGE ...]]"""
import struct
import subprocess
import sys
import tempfile
from pathlib import Path

from PIL import Image

HERE = Path(__file__).resolve().parent
ART = HERE.parents[1] / "unreal/Content/MenuArt"
PAGES = ["start", "graphics", "sound", "controls", "pause", "panel"]


def main(out, width="1600", height="720", *pages):
    out = Path(out)
    out.mkdir(parents=True, exist_ok=True)
    with tempfile.TemporaryDirectory() as tmp:
        tmp = Path(tmp)
        subprocess.run(["g++", "-std=c++17", "-O2", "-Wall", "-Wextra", "-Wshadow", "-pedantic",
                        f"-I{HERE.parents[1] / 'unreal/Source/MindControl'}", str(HERE / "preview.cpp"), "-o", str(tmp / "preview")], check=True)
        raws = []
        for name in ("Letters.png", "Dawn.jpg", "Oak.jpg"):
            image = Image.open(ART / name)
            if name == "Letters.png":
                mask = image.convert("L")
                image = Image.merge("RGBA", [Image.new("L", mask.size, 255)] * 3 + [mask])
            else:
                image = image.convert("RGBA")
            raw = tmp / (name + ".raw")
            raw.write_bytes(struct.pack("<ii", *image.size) + image.tobytes())
            raws.append(str(raw))
        for page in pages or PAGES:
            page, _, focus = page.partition(":")
            ppm = tmp / "out.ppm"
            subprocess.run([str(tmp / "preview"), *raws, str(ppm), page, width, height, *([focus] if focus else [])], check=True)
            Image.open(ppm).save(out / f"{page}-{width}x{height}.png")


if __name__ == "__main__":
    main(*sys.argv[1:])
