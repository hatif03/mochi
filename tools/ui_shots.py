"""Screenshots of Mochi's pages, rendered offscreen: nothing appears on screen, no key hook or
tray icon starts, and the microphone stays off (MOCHI_UI_TEST=1).

usage: python tools/ui_shots.py APP MODELS_DIR OUT_DIR PAGE...
  APP         the built app (app/mochi.exe, app/mochi)
  MODELS_DIR  a models folder to show (its settings, history and packs); never the real one
  PAGE        home, history, dictionary, languages, settings, welcome, keys, try

Writes OUT_DIR/PAGE.png for each page and OUT_DIR/bar.png. Exits 1 if a shot is missing.
"""
import os
import subprocess
import sys


def shoot(app, models, out, page):
    work = os.path.join(out, "_" + page)
    os.makedirs(work, exist_ok=True)
    env = dict(os.environ, MOCHI_UI_TEST="1", MOCHI_MODELS=models, MOCHI_SHOT=work, MOCHI_PAGE=page, MOCHI_SHOT_TALL="1")
    err = ""
    try:
        # No --frames: on macOS it counts polls that do not wait, so even 100000 of them end the
        # run in about a second, before the shot. The app quits by itself once the shot is saved.
        r = subprocess.run([app, "--headless-render", os.path.join(work, "frame.png")],
                           env=env, stdout=subprocess.DEVNULL, stderr=subprocess.PIPE, timeout=90)
        err = f"exit {r.returncode}: " + r.stderr.decode("utf-8", "replace").strip()[-600:]
    except subprocess.TimeoutExpired:
        print(f"{page}: timed out")
    ok = True
    for name, dest in (("main.png", page + ".png"), ("bar.png", "bar.png")):
        src = os.path.join(work, name)
        if os.path.exists(src) and os.path.getsize(src) > 0:
            os.replace(src, os.path.join(out, dest))
        elif name == "main.png":
            ok = False
    for f in os.listdir(work):
        os.remove(os.path.join(work, f))
    os.rmdir(work)
    print(f"{page}: {'ok' if ok else 'missing'}" + ("" if ok else f" ({err})"), flush=True)
    return ok


def main():
    if len(sys.argv) < 5:
        print(__doc__)
        return 2
    app, models, out = (os.path.abspath(a) for a in sys.argv[1:4])
    os.makedirs(out, exist_ok=True)
    results = [shoot(app, models, out, p) for p in sys.argv[4:]]
    return 0 if all(results) else 1


if __name__ == "__main__":
    sys.exit(main())
