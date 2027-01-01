"""Draw the app icons from assets/avatar/mochi.json: mochi.ico (Windows), mochi.icns (macOS),
and the website's PNG icons. Run from the repo root: python scripts/make-icons.py (needs Pillow)."""
import json
import pathlib
import re

from PIL import Image, ImageDraw

ROOT = pathlib.Path(__file__).resolve().parent.parent
ANKO, ANKO_DEEP, RICE, INK, BLUSH = "#7A1F2B", "#5C1520", "#FBF7F0", "#1C1417", "#C9475A"
SS = 4  # supersampling factor


def shapes(path):
    """Flatten an M/C/L/Z path into closed polygons (lists of (x, y) in the 0..100 box)."""
    tokens = re.findall(r"[MCLZ]|-?\d*\.?\d+", path)
    polys, cur, i, cmd = [], [], 0, None
    while i < len(tokens):
        t = tokens[i]
        if t in "MCLZ":
            cmd = t
            i += 1
            if cmd == "Z":
                polys.append(cur)
                cur = []
            continue
        nums = [float(x) for x in tokens[i:i + (6 if cmd == "C" else 2)]]
        i += len(nums)
        if cmd in "ML":
            cur.append((nums[0], nums[1]))
        else:
            (x0, y0), (x1, y1, x2, y2, x3, y3) = cur[-1], nums
            for k in range(1, 25):
                s = k / 24
                u = 1 - s
                cur.append((u**3 * x0 + 3 * u * u * s * x1 + 3 * u * s * s * x2 + s**3 * x3,
                            u**3 * y0 + 3 * u * u * s * y1 + 3 * u * s * s * y2 + s**3 * y3))
    return polys


def mascot(size, body, leaf, eye, bg=None, pad=0.0):
    """One square image. pad is the share of the side kept empty on each edge."""
    spec = json.loads((ROOT / "assets/avatar/mochi.json").read_text())
    body_poly, leaf_poly = shapes(spec["body"]["path"])
    n = size * SS
    img = Image.new("RGBA", (n, n), (0, 0, 0, 0))
    d = ImageDraw.Draw(img)
    if bg:
        d.rounded_rectangle([0, 0, n - 1, n - 1], radius=int(n * 0.225), fill=bg)
    xs = [p[0] for p in body_poly + leaf_poly]
    ys = [p[1] for p in body_poly + leaf_poly]
    span = max(max(xs) - min(xs), max(ys) - min(ys))
    scale = n * (1 - 2 * pad) / span
    cx, cy = (max(xs) + min(xs)) / 2, (max(ys) + min(ys)) / 2

    def at(p):
        return (n / 2 + (p[0] - cx) * scale, n / 2 + (p[1] - cy) * scale)

    d.polygon([at(p) for p in leaf_poly], fill=leaf)
    d.polygon([at(p) for p in body_poly], fill=body)
    e = spec["eyes"]
    w, h = 4.0 * e["scale"], 11.0 * e["scale"]
    for ex in (e["x"] - e["spacing"] / 2, e["x"] + e["spacing"] / 2):
        a, b = at((ex - w / 2, e["y"] - h / 2)), at((ex + w / 2, e["y"] + h / 2))
        d.rounded_rectangle([a, b], radius=(b[0] - a[0]) / 2, fill=eye)
    return img.resize((size, size), Image.LANCZOS)


def main():
    out = ROOT / "assets/icons"
    out.mkdir(parents=True, exist_ok=True)
    # Windows: the mascot alone, as Explorer and the taskbar expect.
    plain = mascot(256, ANKO, ANKO_DEEP, RICE, pad=0.03)
    plain.save(out / "mochi.ico", sizes=[(s, s) for s in (16, 24, 32, 48, 64, 128, 256)])
    # macOS: rice mascot on an anko tile, inside Apple's 824/1024 icon grid.
    tile = mascot(1024, RICE, BLUSH, INK, bg=ANKO, pad=0.2)
    framed = Image.new("RGBA", (1024, 1024), (0, 0, 0, 0))
    framed.paste(tile.resize((824, 824), Image.LANCZOS), (100, 100))
    framed.save(out / "mochi.icns", sizes=[(s, s) for s in (16, 32, 64, 128, 256, 512, 1024)])
    framed.save(out / "mochi-1024.png")
    # Website: favicon PNG and the home-screen icon.
    site = ROOT / "site"
    site.mkdir(exist_ok=True)
    mascot(32, ANKO, ANKO_DEEP, RICE, pad=0.02).save(site / "favicon-32.png")
    mascot(180, RICE, BLUSH, INK, bg=ANKO, pad=0.18).save(site / "apple-touch-icon.png")
    print("wrote", out / "mochi.ico", out / "mochi.icns", site / "favicon-32.png", site / "apple-touch-icon.png")


if __name__ == "__main__":
    main()
