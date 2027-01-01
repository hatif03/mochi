"""Publish a rendered demo film: the site's video and poster, and the README's poster.

usage: python film/publish.py RENDER.mp4 REPO_DIR [--poster-at SECONDS]

Writes site/img/demo.mp4 (the render's streams, moov first so it plays while it downloads),
site/img/demo-poster.webp (the poster frame) and docs/media/demo-poster.png (the same frame at
1280 x 720 with a play mark, since GitHub shows the README's film as a linked image).
"""
import argparse
import subprocess
import tempfile
from pathlib import Path

from PIL import Image, ImageDraw

ap = argparse.ArgumentParser()
ap.add_argument("render", type=Path)
ap.add_argument("repo", type=Path)
ap.add_argument("--poster-at", default="2.7", help="seconds; the default is the bar close-up with the first caption in")
args = ap.parse_args()
repo = args.repo

with tempfile.TemporaryDirectory() as tmp:
    still = Path(tmp, "poster.png")
    subprocess.run(["ffmpeg", "-hide_banner", "-loglevel", "error", "-y", "-ss", args.poster_at, "-i", str(args.render),
                    "-frames:v", "1", str(still)], check=True)
    frame = Image.open(still).convert("RGB")
assert frame.size == (1920, 1080), frame.size

frame.save(repo / "site/img/demo-poster.webp", quality=90, method=6)  # the browser draws its own controls

# The play mark sits in the empty notes window above the bar; move it if another cut's frame differs.
big = frame.copy()
d = ImageDraw.Draw(big)
cx, cy, r = 960, 360, 92
d.ellipse([cx - r, cy - r, cx + r, cy + r], fill=(122, 31, 43))
t = 38
d.polygon([(cx - t * 0.8, cy - t), (cx - t * 0.8, cy + t), (cx + t * 1.05, cy)], fill=(251, 247, 240))
big.resize((1280, 720), Image.LANCZOS).save(repo / "docs/media/demo-poster.png", optimize=True)

# HyperFrames renders 1080p H.264 yuv420p already: copy the streams as they are and move the index to
# the front. A voiceover stays in: the site starts the film muted, and its controls can unmute it.
out = repo / "site/img/demo.mp4"
subprocess.run(["ffmpeg", "-hide_banner", "-loglevel", "error", "-y", "-i", str(args.render),
                "-c", "copy", "-movflags", "+faststart", str(out)], check=True)
for p in [out, repo / "site/img/demo-poster.webp", repo / "docs/media/demo-poster.png"]:
    print(p.relative_to(repo), p.stat().st_size)
