#!/usr/bin/env python3
"""Convert a PCM WAV to 16 kHz mono 16-bit."""

from __future__ import annotations

import argparse
import wave
from pathlib import Path


def read_wav(path: Path) -> tuple[int, int, bytes]:
    with wave.open(str(path), "rb") as r:
        ch, sw, sr, n, _, _ = r.getparams()
        raw = r.readframes(n)
    if sw != 2:
        raise SystemExit(f"{path}: need 16-bit PCM, got sample width {sw}")
    if ch == 2:
        import array

        samples = array.array("h")
        samples.frombytes(raw)
        mono = array.array("h")
        for i in range(0, len(samples), 2):
            mono.append((samples[i] + samples[i + 1]) // 2)
        raw = mono.tobytes()
    elif ch != 1:
        raise SystemExit(f"{path}: unsupported channel count {ch}")
    return sr, 2, raw


def resample(raw: bytes, src: int, dst: int) -> bytes:
    if src == dst:
        return raw
    import array

    samples = array.array("h")
    samples.frombytes(raw)
    n = len(samples)
    if n == 0:
        return raw
    out_n = max(1, int(round(n * dst / src)))
    out = array.array("h")
    for i in range(out_n):
        x = i * (n - 1) / (out_n - 1) if out_n > 1 else 0.0
        j = int(x)
        f = x - j
        a = samples[j]
        b = samples[j + 1] if j + 1 < n else a
        out.append(int(a + (b - a) * f))
    return out.tobytes()


def main() -> int:
    p = argparse.ArgumentParser()
    p.add_argument("src")
    p.add_argument("dst")
    args = p.parse_args()
    sr, sw, raw = read_wav(Path(args.src))
    raw = resample(raw, sr, 16000)
    dst = Path(args.dst)
    dst.parent.mkdir(parents=True, exist_ok=True)
    with wave.open(str(dst), "wb") as w:
        w.setnchannels(1)
        w.setsampwidth(sw)
        w.setframerate(16000)
        w.writeframes(raw)
    print(f"wrote {dst} ({dst.stat().st_size} bytes)")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
