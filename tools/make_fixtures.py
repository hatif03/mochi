#!/usr/bin/env python3
"""Write 16 kHz mono WAV fixtures with edge-tts, then resample if needed.

usage: python tools/make_fixtures.py [--rules]
--rules makes only RULE_CLIPS, the dictations for the rewrite rules, and leaves the committed
fixtures alone."""

from __future__ import annotations

import asyncio
import subprocess
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
FIX = ROOT / "fixtures"
TMP = FIX / "_tts"

CLIPS = [
    ("en", "en-US-JennyNeural", "Please call Stella. Ask her to bring these things with her from the store."),
    ("ru", "ru-RU-SvetlanaNeural", "Пожалуйста, позвоните Стелле и попросите её принести документы из магазина."),
    ("hi", "hi-IN-SwaraNeural", "नमस्ते, आज मौसम बहुत अच्छा है। कृपया दरवाजा बंद कर दीजिए।"),
    ("hi-Deva", "hi-IN-SwaraNeural", "नमस्ते, आज मौसम बहुत अच्छा है। कृपया दरवाजा बंद कर दीजिए।"),
    ("ur", "ur-PK-UzmaNeural", "براہ کرم دروازہ بند کر دیں اور اسٹیلہ کو فون کریں۔"),
    ("zh-Hans", "zh-CN-XiaoxiaoNeural", "请给斯特拉打电话，让她把商店里的文件带来。"),
    ("ja", "ja-JP-NanamiNeural", "ステラに電話して、お店からこれらのものを持ってきてもらってください。"),
]

# Hindi dictations for the rewrite rules: kept in fixtures/_tts (ignored by git) with their text,
# as tools/tts_clips.ps1 keeps the English ones. The last two must come out unchanged.
RULE_CLIPS = [
    ("hi-correction-day", "hi-IN-SwaraNeural", "रिव्यू मंगलवार को रखते हैं, नहीं, बुधवार को।"),
    ("hi-correction-time", "hi-IN-SwaraNeural", "कॉफ़ी दो बजे पीते हैं, नहीं, तीन बजे।"),
    ("hi-correction-mid", "hi-IN-SwaraNeural", "मीटिंग गुरुवार को, नहीं, शुक्रवार को रखते हैं।"),
    ("hi-not-a-correction", "hi-IN-SwaraNeural", "मैं मंगलवार को नहीं आ सकता।"),
    ("hi-not-a-correction-2", "hi-IN-SwaraNeural", "मैं दो बजे नहीं आऊँगा, तीन बजे आऊँगा।"),
]


async def synth(voice: str, text: str, dest: Path) -> None:
    import edge_tts

    dest.parent.mkdir(parents=True, exist_ok=True)
    comm = edge_tts.Communicate(text, voice)
    await comm.save(str(dest))


def main() -> int:
    FIX.mkdir(parents=True, exist_ok=True)
    TMP.mkdir(parents=True, exist_ok=True)
    resample = ROOT / "tools" / "resample_wav.py"
    rules = "--rules" in sys.argv[1:]
    for code, voice, text in (RULE_CLIPS if rules else CLIPS + RULE_CLIPS):
        mp3 = TMP / f"{code}.mp3"
        wav = FIX / f"{code}.wav"
        print(f"synth {code}", flush=True)
        asyncio.run(synth(voice, text, mp3))
        raw = TMP / f"{code}.wav"
        subprocess.check_call(["ffmpeg", "-y", "-i", str(mp3), "-ac", "1", "-ar", "16000", "-sample_fmt", "s16", str(raw)])
        if (code, voice, text) in RULE_CLIPS:
            (TMP / f"{code}.txt").write_text(text + "\n", encoding="utf-8")
            print(f"wrote {raw}", flush=True)
            continue
        wav.write_bytes(raw.read_bytes())
        print(f"wrote {wav} ({wav.stat().st_size} bytes)", flush=True)
        _ = resample
    return 0


if __name__ == "__main__":
    sys.exit(main())
