"""Drive `mochi-engine serve` with the lines the app sends while you dictate, then check the result.

For each clip: `A OFFSET chunk.wav` every half second of audio (back to back, not paced), then
`F clip.wav`, then `T clip.wav` for the same clip. The streamed reply must match the file pass in
`text` and `para`. Then the error paths: an out-of-step offset, `C` then `F`, a missing file and
an unknown request. No microphone, no paste. Exit code 0 when everything matches.

usage: python tools/serve_stream.py ENGINE MODELS_DIR SCRATCH_DIR CLIP.wav...
  MODELS_DIR holds en-ru-uk.tzf, silero_vad.onnx and tinypar.tpar; SCRATCH_DIR gets the chunk files.
"""
import json
import os
import subprocess
import sys
import wave

eng, models, scratch = (os.path.abspath(a) for a in sys.argv[1:4])
clips = sys.argv[4:]
if not clips:
    sys.exit(__doc__)
os.makedirs(scratch, exist_ok=True)
p = subprocess.Popen(
    [eng, "serve", os.path.join(models, "en-ru-uk.tzf"), "--vad", os.path.join(models, "silero_vad.onnx"),
     "--para", os.path.join(models, "tinypar.tpar"), "--lang", "en"],
    stdin=subprocess.PIPE, stdout=subprocess.PIPE, stderr=subprocess.DEVNULL, text=True, encoding="utf-8")


def ask(line):
    p.stdin.write(line + "\n")
    p.stdin.flush()
    return json.loads(p.stdout.readline())


def write(path, frames, params):
    w = wave.open(path, "wb")
    w.setparams(params)
    w.writeframes(frames)
    w.close()


load = json.loads(p.stdout.readline())
print(f"load ok={load['ok']} device={load['device']} {load['load_ms']} ms")
ok = load["ok"]
full = os.path.join(scratch, "full.wav")
chunk = os.path.join(scratch, "chunk.wav")
t = {}
for clip in clips:
    r = wave.open(clip, "rb")
    params = r.getparams()
    frames = r.readframes(params.nframes)
    r.close()
    at = 0
    while at + 8000 <= params.nframes:
        write(chunk, frames[at * 2:(at + 8000) * 2], params)
        a = ask(f"A {at} {chunk}")
        if not a["ok"]:
            print("A refused:", a["error"])
            ok = False
            break
        at += 8000
    write(full, frames, params)
    f = ask(f"F {full}")
    t = ask(f"T {full}")
    same = f["ok"] and t["ok"] and f["text"] == t["text"] and f["para"] == t["para"]
    ok = ok and same
    print(f"{os.path.basename(clip)}: F {f['total_ms']} ms after the end ({f['pieces']} pieces early, "
          f"{f['streamed_ms']} ms streamed, {f['live_ms']} ms of work before it) vs T {t['total_ms']} ms; "
          f"same text and para: {same}")

bad = ask(f"A 123 {chunk}")
ask(f"A 0 {chunk}")
cancelled = ask("C")
after = ask(f"F {full}")
missing = ask(f"F {os.path.join(scratch, 'missing.wav')}")
unknown = ask("Z")
checks = {
    "out-of-step offset refused": not bad["ok"] and bad["error"] == "stream out of step",
    "C answers": cancelled["ok"],
    "F after C is a file pass": after["ok"] and after["pieces"] == 0 and after["text"] == t.get("text"),
    "missing file refused": not missing["ok"],
    "unknown request refused": not unknown["ok"],
}
for name, good in checks.items():
    print(f"{name}: {good}")
    ok = ok and good
p.stdin.write("Q\n")
p.stdin.flush()
p.wait(timeout=10)
for name in ("full.wav", "chunk.wav"):
    path = os.path.join(scratch, name)
    if os.path.exists(path):
        os.remove(path)
print("ok" if ok else "MISMATCH")
sys.exit(0 if ok else 1)
