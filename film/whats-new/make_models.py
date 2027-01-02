"""A models folder for the film's offscreen pages: the dev setup (no key, no AI), and a History holding what
`mochi try` wrote for the two clips, newest first, with the per-dictation timings left empty (no live dictation).
usage: python -I make_models.py SRC_MODELS OUT_DIR TRY_OUT_1 AUDIO_MS_1 TRY_OUT_2 AUDIO_MS_2
TRY_OUT_n: the saved stdout of `mochi try CLIP` (its `raw:` and `text:` lines); clip 1 is the newest.
SRC_MODELS gives mochi-setup.json; OUT_DIR needs the pack and helpers copied in by hand (../README.md)."""
import json, os, re, sys

src, out = sys.argv[1], sys.argv[2]
pairs = [(sys.argv[3], int(sys.argv[4])), (sys.argv[5], int(sys.argv[6]))]
os.makedirs(out, exist_ok=True)
# The dev setup, marked as done, so the app opens its pages instead of setup
setup = json.load(open(os.path.join(src, "mochi-setup.json"), encoding="utf-8"))
setup.update(onboarded=True, preset_chosen=True)
json.dump(setup, open(os.path.join(out, "mochi-setup.json"), "w", encoding="utf-8"))
# 2 January 2027, 9:41 and 9:38 in the morning, IST: a fixed, plausible time for the cards
t0 = 1798863060000  # 2027-01-02T04:11:00Z
items = []
for n, (path, audio_ms) in enumerate(pairs):
    o = open(path, encoding="utf-8").read()
    raw = re.search(r"^raw: (.*)$", o, re.M).group(1)
    text = re.search(r"^text: (.*)$", o, re.M).group(1)
    items.append({"ts": t0 - n * 180000, "app": "", "lang": "en", "raw": raw, "text": text,
                  "words": len(text.split()), "audio_ms": audio_ms, "engine_ms": 0, "vad_ms": 0, "enc_ms": 0,
                  "dec_ms": 0, "e2e_ms": 0, "device": "", "model": ""})
json.dump({"items": items}, open(os.path.join(out, "mochi-history.json"), "w", encoding="utf-8"), ensure_ascii=False)
for i in items: print(repr(i["raw"]), "->", repr(i["text"]))
