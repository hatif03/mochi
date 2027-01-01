"""Time AI formatting through the shipped `mochi polish` path: python tools/polish_bench.py APP MODELS RUNS.

MODELS is a models folder whose setup turns AI formatting on and holds a saved key (`mochi ai-key`).
Every run is a real request to that provider, so the times are its model plus the network, not this computer."""
import json, os, subprocess, sys, statistics
app, models, runs = os.path.abspath(sys.argv[1]), sys.argv[2], int(sys.argv[3])
texts = {
    "en": "um so for friday we need three things first the slides second the budget and third the guest list",
    "hi": "तो शुक्रवार के लिए हमें तीन चीज़ें चाहिए पहली स्लाइड्स दूसरी बजट और तीसरी मेहमानों की सूची",
    "ar": "حسنا يوم الجمعة نحتاج ثلاثة أشياء أولا الشرائح ثانيا الميزانية وثالثا قائمة الضيوف",
}
env = dict(os.environ, MOCHI_MODELS=models)
for lang, text in texts.items():
    ms, outs = [], []
    for _ in range(runs):
        p = subprocess.run([app, "polish"], input=(json.dumps({"text": text}, ensure_ascii=False) + "\n").encode("utf-8"),
                           capture_output=True, env=env, timeout=60)
        line = p.stdout.decode("utf-8").strip().splitlines()[-1]
        o = json.loads(line)
        if not o.get("ok"):
            print(lang, "FAILED:", o.get("error")); continue
        ms.append(o["ms"]); outs.append(o["text"])
    if ms:
        print(f"{lang}: n={len(ms)} min={min(ms)} median={statistics.median(ms)} max={max(ms)} model={o.get('model')}")
        print("   ", json.dumps(outs[-1], ensure_ascii=False))
