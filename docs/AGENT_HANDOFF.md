# Agent handoff

Read this first when picking up Mochi. Then read [PRD.md](PRD.md), [ARCHITECTURE.md](ARCHITECTURE.md), [RUNTIME.md](RUNTIME.md), and [METRICS.md](METRICS.md).

Date of this handoff: 2027-01-01.

## Goal

Build Mochi: a local-first, open-source Wispr Flow alternative. The shipping application is written in Blood. Speech uses TinyASR models and the Mochi engine in `engine/`. Setup lets the user add any TinyASR language. Windows and Apple Silicon both need a fast path.

## What already exists

- Skills: `generate-avatar`, `blood`, `tinyasr` under `.agents/skills/`
- Speech engine source: `engine/` (Mochi-owned Blood engine, adapted from the starting Blood port)
- Frozen upstream snapshot: `third_party/tinyasr.blood/`
- TinyASR Rust vendor tree: `vendor/tinyasr/`
- Smoke binary: `tools/tinyasr-smoke/`
- Pack census: `docs/PACK_CENSUS.json` and `tools/pack_census.py`
- Local models: `models/en-ru-uk.tzf`, `models/hi-mr-ur.tzf`, `models/zh.tzf`, `models/ja.tzf`, `models/vi.tzf`, `models/silero_vad.onnx`, `models/tinylid.bin`, `models/tinypar.tpar`
- WAV fixtures and TinyASR oracles: `fixtures/*.wav`, `fixtures/oracle/*.txt`
- Paragraph fixtures: `fixtures/para_en.txt`, `fixtures/para_long.txt`
- Product docs in `docs/`
- Avatar: `assets/avatar/mochi.json`
- License: Apache-2.0 (`LICENSE`, `NOTICE`)
- Setup app: `app/` (`mochi catalog`, `mochi fetch`, `mochi helpers`, setup window)
- Windows dictation: WASAPI mic, Ctrl+Win hold-to-talk, overlay, clipboard paste

Starting Blood port referenced from [tinyasr.blood](https://github.com/mahimairaja/tinyasr.blood) by Mahimai Raja. See `NOTICE`.

## Machine used for this work

HP Laptop 14s-dy5xxx, Windows, Intel Core i5-1235U (10 cores / 12 threads, 2P+8E), Intel Iris Xe, 16 GB RAM (16,835,264,512 bytes reported). Clang 23.1.7. Blood 0.0.28. CPU has AVX2 and AVX-VNNI. No AVX-512.

Blood and Clang are installed but may be missing from a fresh agent PATH:

```
%LOCALAPPDATA%\Programs\Blood\bin
C:\Program Files\LLVM\bin
```

## Hard constraints

1. Load the matching skill before writing Blood, TinyASR, or avatar code. Do not invent syntax.
2. The shipping app is Blood. TinyASR Rust is the correctness and speed oracle, and the Windows baseline until the Blood engine is fast enough.
3. Select language from `--lang` / setup, not index 0. After load, trust the pack language list.
4. Metal is Apple-only. Windows uses the CPU encoder and CPU decoder first. GPU on Windows is a later DirectCompute / HLSL or Vulkan path.
5. One language code per session. Unknown language: tinylid, then restrict candidates to packs the user installed.
6. After every performance change, append a row to `docs/METRICS.md` with machine, command, and raw numbers.
7. Reuse `assets/avatar/mochi.json`. Do not generate a second mascot.
8. Develop in `engine/` and `app/`. Do not keep developing in `tinyasr.blood/`.

## Commands

```powershell
$env:PATH = "$env:LOCALAPPDATA\Programs\Blood\bin;C:\Program Files\LLVM\bin;" + $env:PATH
blood --version
cd engine
blood check
blood build --release -o mochi-engine
.\mochi-engine.exe transcribe ..\models\en-ru-uk.tzf ..\fixtures\en.wav --lang en --cpu --time
.\mochi-engine.exe lid ..\models\tinylid.bin ..\fixtures\en.wav --vad ..\models\silero_vad.onnx
.\mochi-engine.exe para ..\models\tinypar.tpar ..\fixtures\para_long.txt --lang en
cd ..\app
blood check
blood build --release -o mochi
.\mochi.exe catalog
.\mochi.exe status
.\mochi.exe fetch vi
.\mochi.exe dictate-file ..\fixtures\en.wav
.\mochi.exe dictate
cd ..
cd engine
.\mochi-engine.exe micprobe
cd ..
cargo run --release --manifest-path tools/tinyasr-smoke/Cargo.toml -- models
cargo run --release --manifest-path tools/tinyasr-smoke/Cargo.toml -- lid fixtures/en.wav models
cargo run --release --manifest-path tools/tinyasr-smoke/Cargo.toml -- para fixtures/para_long.txt en models
node .agents/skills/generate-avatar/scripts/validate.mjs --strict assets/avatar/mochi.json
python .agents/skills/tinyasr/scripts/fetch_models.py --pack en-ru-uk --out models
python tools/pack_census.py
```

## Mac friend checklist

- Build `engine/` with Blood 0.0.28 on Apple Silicon macOS 15+.
- Run Metal transcribe/live on the shared WAV fixtures.
- After decoder parity, confirm `en`, `ru`, `hi` language selection on Metal.
- Run `ja.tzf` with `fixtures/ja.wav` on the Mac CPU path (`--lang ja`, `ja-Hira`, `ja-Kana`). Metal Zapformer is not ported yet.
- Confirm mic permission, Accessibility paste, overlay, hotkey.
- Windows already has WASAPI, Ctrl+Win, overlay, and clipboard paste. Port the same loop with AVFoundation and an event tap.
- Record wall clock, peak RAM, transcript diff versus TinyASR Rust and versus previous Mochi Mac build.
- Do not claim a speed win unless the ledger has the new Mac numbers.

## Current engine status

Windows CPU file transcribe matches TinyASR on `en`, `ru`, `hi`, `hi-Deva`, `ur`, `zh-Hans`, `ja`, `ja-Hira`, and `ja-Kana` (METRICS L17–L22, L30–L32). `--lang` selects the pack row. Packs with `joiner.duration_linear` use TDT greedy/beam. Language writing rules (`ends`, `full_stop`, `units=char`) are applied. Zapformer (`arch=1`) packs load through `engine/zapformer.blood`; Japanese uses decoder conv2 and `lang_size=0`. Zapformer currently runs on the CPU encoder only.

Blood tinylid (`engine/lid.blood`) matches TinyASR top-1 on `en`, `hi`, `ja`, `ru`, and `zh-Hans`, including restrict-to-installed codes (METRICS L38–L43). Auto language uses VAD speech and the installed candidate list.

Blood tinypar (`engine/para.blood`) matches TinyASR break probabilities and the `para_long.txt` format (METRICS L46–L47). Paragraph breaks start at 300 characters.

Language setup lives in `app/`. The catalog lists all 38 census packs. `mochi fetch` downloads `.tzf.gz` plus helpers over HTTPS (`http` + `tls.awslc`), gunzips with `std.compress.gzip`, and writes `models/`. The setup window searches by name or code, adds a missing pack, and stores default language, Auto, pin, and the resident pack in `models/mochi-setup.json`. First HTTPS pack download on this laptop: `vi.tzf` 41,179,177 bytes in 4.924 s (METRICS L51).

Windows dictation is in `app/`. WASAPI captures 16 kHz mono (`micprobe`, METRICS L57–L58). Hold Ctrl+Win to record, release to transcribe with `mochi-engine transcribe --cpu --vad` and paste. `dictate-file fixtures/en.wav` matches the English oracle and copies the transcript (METRICS L59). The overlay shows Mochi, the language chip, and hold-to-talk status (METRICS L60). Mac overlay, mic, and Accessibility paste stay on the friend's machine.

Still open: rewrite P0. The Metal GPU decoder still runs the older RNN-T path without LSTM, `lang_dec`, or TDT; CPU is the Windows path. Friend should re-check Metal after those GPU ports, and run the Japanese fixture on the Mac CPU path.

## Do not claim yet

- That Mochi is faster than Wispr Flow, Handy, or TinyASR on this Windows laptop
- That Blood is faster than TinyASR Rust on Windows
- End-to-end dictation latency until the app shell is measured

Published Apple Silicon numbers from the starting Blood port README may be cited as upstream results, labeled as M4 / not this machine.
