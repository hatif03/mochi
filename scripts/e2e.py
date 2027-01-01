"""Mochi end to end on any OS, with a fixture instead of the microphone and offscreen rendering
instead of a display. No key hook, tray icon or paste runs, so it is safe on a desktop too.

usage: python scripts/e2e.py APP ENGINE MODELS OUT
  APP, ENGINE  the release builds (app/mochi[.exe], engine/mochi-engine[.exe])
  MODELS       holds en-ru-uk.tzf, silero_vad.onnx, tinylid.bin and tinypar.tpar
               (`mochi helpers --models M` and `mochi fetch en-ru-uk --models M`); only read
  OUT          gets a PNG of every page

1. `mochi try fixtures/en.wav` gives TinyASR's own transcript (fixtures/oracle/en.txt).
2. tools/serve_stream.py: text streamed half a second at a time equals one pass over the file.
3. tools/ui_shots.py: the setup pages as a new user sees them, then the app's pages after setup.
Exits 1 if any of them fails.
"""
import json
import os
import shutil
import subprocess
import sys
import tempfile

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
FILES = ("en-ru-uk.tzf", "silero_vad.onnx", "tinylid.bin", "tinypar.tpar")
SETUP = {
    "langs": ["en"], "default_lang": "en", "auto": False, "pinned": False, "resident": "", "literal": False,
    "preset": 1, "keep_history": True, "history_days": 0, "onboarded": True, "preset_chosen": True,
    "show_bar": True, "sounds": True, "ai_on": False, "ai_provider": "openai", "ai_url": "", "ai_model": "",
    "ai_key_hint": "",
}


def read_text(path):
    raw = open(path, "rb").read()
    if raw[:2] in (b"\xff\xfe", b"\xfe\xff"):
        return raw.decode("utf-16").strip()
    return raw.decode("utf-8-sig").strip()


def models_copy(models, dest):
    os.makedirs(dest)
    for f in FILES:
        shutil.copy(os.path.join(models, f), dest)
    return dest


def main():
    if len(sys.argv) != 5:
        sys.exit(__doc__)
    app, engine, models, out = (os.path.abspath(a) for a in sys.argv[1:5])
    os.makedirs(out, exist_ok=True)
    work = tempfile.mkdtemp(prefix="mochi-e2e-")
    failed = []
    try:
        clip = os.path.join(ROOT, "fixtures", "en.wav")
        ready = models_copy(models, os.path.join(work, "ready"))
        with open(os.path.join(ready, "mochi-setup.json"), "w", encoding="utf-8") as f:
            json.dump(SETUP, f)

        r = subprocess.run([app, "try", clip], env=dict(os.environ, MOCHI_MODELS=ready),
                           capture_output=True, text=True, encoding="utf-8", errors="replace", timeout=600)
        print(r.stdout.strip())
        raw = next((line[len("raw: "):].strip() for line in r.stdout.splitlines() if line.startswith("raw: ")), None)
        want = read_text(os.path.join(ROOT, "fixtures", "oracle", "en.txt"))
        if raw == want:
            print("transcript: matches TinyASR")
        else:
            print(f"transcript: got {raw!r}, TinyASR gives {want!r}")
            failed.append("transcript")

        r = subprocess.run([sys.executable, os.path.join(ROOT, "tools", "serve_stream.py"), engine, ready,
                            os.path.join(work, "chunks"), clip], timeout=600)
        if r.returncode != 0:
            failed.append("streaming")

        shots = os.path.join(ROOT, "tools", "ui_shots.py")
        fresh = models_copy(models, os.path.join(work, "fresh"))
        for folder, pages in ((fresh, ["welcome", "keys", "try"]),
                              (ready, ["home", "history", "dictionary", "languages", "settings"])):
            r = subprocess.run([sys.executable, shots, app, folder, out] + pages, timeout=900)
            if r.returncode != 0:
                failed.append("screens")
    finally:
        shutil.rmtree(work, ignore_errors=True)
    print("e2e: ok" if not failed else f"e2e: failed: {', '.join(failed)}")
    return 1 if failed else 0


if __name__ == "__main__":
    sys.exit(main())
