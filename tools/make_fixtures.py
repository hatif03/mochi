#!/usr/bin/env python3
"""Write 16 kHz mono WAV fixtures with edge-tts, then resample if needed."""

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


async def synth(voice: str, text: str, dest: Path) -> None:
    import edge_tts

    dest.parent.mkdir(parents=True, exist_ok=True)
    comm = edge_tts.Communicate(text, voice)
    await comm.save(str(dest))


def main() -> int:
    FIX.mkdir(parents=True, exist_ok=True)
    TMP.mkdir(parents=True, exist_ok=True)
    resample = ROOT / "tools" / "resample_wav.py"
    for code, voice, text in CLIPS:
        mp3 = TMP / f"{code}.mp3"
        wav = FIX / f"{code}.wav"
        print(f"synth {code}", flush=True)
        asyncio.run(synth(voice, text, mp3))
        raw = TMP / f"{code}.wav"
        subprocess.check_call(["ffmpeg", "-y", "-i", str(mp3), "-ac", "1", "-ar", "16000", "-sample_fmt", "s16", str(raw)])
        wav.write_bytes(raw.read_bytes())
        print(f"wrote {wav} ({wav.stat().st_size} bytes)", flush=True)
        _ = resample
    return 0


if __name__ == "__main__":
    sys.exit(main())
