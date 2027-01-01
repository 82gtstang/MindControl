"""Draw the menu lettering sheet and its glyph table.

usage: build_letters.py FONT_DIR CHROME

FONT_DIR holds grenzegotisch-wght-normal.ttf.woff2 and alegreyasans-500/700/800-normal.ttf.woff2
(both families are under the SIL Open Font License, see Content/MenuArt/OFL.txt).
Writes unreal/Content/MenuArt/Letters.png and unreal/Source/MindControl/RealmLetters.h.
"""
import io
import sys
from pathlib import Path

import numpy as np
from PIL import Image, ImageFilter
from playwright.sync_api import sync_playwright

ROOT = Path(__file__).resolve().parents[2]
WIDTH, HEIGHT, PAD = 2048, 512, 5
CHARS = [chr(c) for c in range(32, 127)]
FACES = [
    ("Title", "grenzegotisch-wght-normal.ttf.woff2", 700, 92),
    ("Lead", "grenzegotisch-wght-normal.ttf.woff2", 500, 84),
    ("Body", "alegreyasans-500-normal.ttf.woff2", 500, 50),
    ("Bold", "alegreyasans-700-normal.ttf.woff2", 700, 50),
    ("Heavy", "alegreyasans-800-normal.ttf.woff2", 800, 50),
]
LEAD = "Shadow of Ravenhollow"      # the one line set in the lighter blackletter
LOGO, LOGO_EM = "MindControl", 250  # drawn whole, at twice the size of the layout


def escape(c):
    return {"&": "&amp;", "<": "&lt;", ">": "&gt;", " ": "&#160;"}.get(c, c)


def real(x):
    digits = f"{round(float(x), 4):.10g}"
    return digits + ("f" if "." in digits else ".f")


def main(fonts, chrome):
    fonts = Path(fonts).resolve()
    used = {"Lead": [c for c in CHARS if c in LEAD]}
    with sync_playwright() as p:
        browser = p.chromium.launch(executable_path=chrome)
        page = browser.new_page(viewport={"width": 2000, "height": 1400})
        css = "".join(
            f"@font-face{{font-family:{n};src:url('{(fonts / f).as_uri()}');font-weight:{w}}}" for n, f, w, _ in FACES)
        base = (f"<style>{css}*{{margin:0;padding:0}}body{{background:transparent;color:#fff}}"
                "span{position:absolute;white-space:pre;line-height:1;font-variant-numeric:lining-nums;font-variant-ligatures:none}</style>")
        sheet = Path("/tmp/realm-letters.html")
        cells, faces = [], []

        def shot(markup):
            sheet.write_text("<!doctype html><meta charset=utf-8>" + base + markup, encoding="utf-8")
            page.goto(sheet.as_uri())
            page.evaluate("document.fonts.ready")
            return np.asarray(Image.open(io.BytesIO(page.screenshot(omit_background=True))).convert("RGBA"))[..., 3]

        for index, (name, _, weight, em) in enumerate(FACES):
            chars = used.get(name, CHARS)
            step = int(em * 1.5)
            per = 1900 // step
            style = f"font-family:{name};font-weight:{weight};font-size:{em}px"
            marks = "".join(
                f"<span style='{style};left:{40 + i % per * step}px;top:{40 + i // per * step}px'>{escape(c)}</span>"
                for i, c in enumerate(chars))
            alpha = shot(marks)
            # The baseline in a line box that is one em tall.
            baseline = page.evaluate(
                f"""() => {{document.body.insertAdjacentHTML('beforeend',"<span id=b style='{style};left:0;top:1000px'>x<i style='display:inline-block;width:1px;height:0'></i></span>");
                const r=document.querySelector('#b i').getBoundingClientRect();return r.bottom-1000}}""")
            pairs = page.evaluate(
                f"""(chars) => {{
                const s=document.createElement('span');s.style.cssText="{style};left:0;top:0";document.body.append(s);
                const w=t=>{{s.textContent=t;return s.getBoundingClientRect().width}};
                const one=chars.map(c=>(w('n'+c+'n')-w('nn'))),out=[];
                const solo=chars.map(c=>w(c));
                chars.forEach((a,i)=>chars.forEach((b,j)=>{{const k=w(a+b)-solo[i]-solo[j];if(Math.abs(k)>.4&&!'~^`'.includes(a)&&!'~^`'.includes(b))out.push([i,j,k])}}));
                return [solo,out]}}""", chars)
            glyphs = []
            for i, c in enumerate(chars):
                x0, y0 = 40 + i % per * step - 20, 40 + i // per * step - 20
                cell = alpha[y0:y0 + step, x0:x0 + step]
                ys, xs = np.nonzero(cell > 2)
                if len(ys):
                    l, r, t, b = xs.min(), xs.max() + 1, ys.min(), ys.max() + 1
                    cells.append((cell[t:b, l:r], index, i))
                    glyphs.append([c, l - 20, t - 20 - baseline, r - l, b - t, pairs[0][i], 0, 0])
                else:
                    glyphs.append([c, 0, 0, 0, 0, pairs[0][i], 0, 0])
            faces.append([name, em, round(baseline / em, 4), glyphs, [(chars[i], chars[j], k) for i, j, k in pairs[1]]])

        alpha = shot(f"<span style='font-family:Title;font-weight:700;font-size:{LOGO_EM}px;letter-spacing:{LOGO_EM / 124}px;left:60px;top:100px'>{LOGO}</span>")
        logo_width = page.evaluate("document.querySelector('span').getBoundingClientRect().width")
        logo_base = page.evaluate(
            f"""() => {{document.body.insertAdjacentHTML('beforeend',"<span id=b style='font-family:Title;font-weight:700;font-size:{LOGO_EM}px;left:0;top:900px'>x<i style='display:inline-block;width:1px;height:0'></i></span>");
            return document.querySelector('#b i').getBoundingClientRect().bottom-900}}""")
        browser.close()
    ys, xs = np.nonzero(alpha > 2)
    l, r, t, b = xs.min(), xs.max() + 1, ys.min(), ys.max() + 1
    logo = alpha[t:b, l:r]
    margin = 96
    soft = np.pad(logo, margin)
    soft = Image.fromarray(soft).filter(ImageFilter.GaussianBlur(22))
    soft = np.asarray(soft.resize((soft.width // 4, soft.height // 4), Image.LANCZOS))
    extra = {"Logo": logo, "LogoShade": soft, "White": np.full((12, 12), 255, np.uint8)}
    print("logo", logo.shape, "advance", logo_width)

    art = np.zeros((HEIGHT, WIDTH), np.uint8)
    boxes = {}
    todo = [(a, ("g", f, i)) for a, f, i in cells] + [(a, ("x", k, 0)) for k, a in extra.items()]
    x = y = PAD
    shelf = 0
    for a, key in sorted(todo, key=lambda q: -q[0].shape[0]):
        h, w = a.shape
        if x + w + PAD > WIDTH:
            x, y, shelf = PAD, y + shelf + PAD, 0
        if y + h + PAD > HEIGHT:
            raise SystemExit("sheet is full")
        art[y:y + h, x:x + w] = a
        boxes[key] = (x, y, w, h)
        x += w + PAD
        shelf = max(shelf, h)
    print("rows used", y + shelf, "of", HEIGHT)
    Image.fromarray(art).save(ROOT / "unreal/Content/MenuArt/Letters.png", optimize=True)

    out = ["#pragma once", "", "// Made by tools/realm_menu/build_letters.py. Sizes are pixels on Letters.png.",
           "namespace RealmLetters", "{",
           f"inline constexpr int Width={WIDTH},Height={HEIGHT};",
           "struct Glyph {short x,y,w,h;float left,top,advance;};",
           "struct Pair {char a,b;float shift;};",
           "struct Spot {short x,y,w,h;};", ""]
    for index, (name, em, _, glyphs, pairs) in enumerate(faces):
        table = {g[0]: (g, boxes.get(("g", index, i), (0, 0, 0, 0))) for i, g in enumerate(glyphs)}
        out.append(f"inline constexpr Glyph {name}Glyphs[{len(CHARS)}]={{")
        for c in CHARS:
            g, box = table.get(c, (["", 0, 0, 0, 0, 0], (0, 0, 0, 0)))
            out.append(" {%d,%d,%d,%d,%s,%s,%s}," % (*box, real(round(float(g[1]), 2)), real(round(float(g[2]), 2)), real(round(g[5], 2))))
        out[-1] = out[-1][:-1]
        out.append("};")
        q = lambda c: {"'": "'\\''", "\\": "'\\\\'"}.get(c, f"'{c}'")
        pairs = pairs or [(" ", " ", 0)]
        out.append(f"inline constexpr Pair {name}Pairs[]={{")
        row = [" {%s,%s,%s}" % (q(a), q(b), real(round(k, 2))) for a, b, k in sorted(pairs)]
        for i in range(0, len(row), 8):
            out.append("," .join(row[i:i + 8]) + ("," if i + 8 < len(row) else ""))
        out.append("};")
    out += ["",
            "struct Face {float em,base;const Glyph* glyphs;const Pair* pairs;int count;};",
            "enum class Type {" + ",".join(f[0] for f in faces) + "};",
            "inline constexpr Face Faces[]={"]
    for i, (name, em, base, _, _) in enumerate(faces):
        out.append(f" {{{em}.f,{real(base)},{name}Glyphs,{name}Pairs,int(sizeof({name}Pairs)/sizeof(Pair))}}" + ("," if i + 1 < len(faces) else ""))
    out.append("};")
    for k in extra:
        out.append("inline constexpr Spot %s{%d,%d,%d,%d};" % (k, *boxes[("x", k, 0)]))
    out += [f"inline constexpr float LogoEm={LOGO_EM}.f,LogoLeft={real(l - 60)},LogoTop={real(t - 100 - logo_base)};",
            f"inline constexpr float ShadeMargin={margin}.f;", "}"]
    (ROOT / "unreal/Source/MindControl/RealmLetters.h").write_text("\n".join(out) + "\n")


if __name__ == "__main__":
    main(*sys.argv[1:3])
