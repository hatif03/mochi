# Agent handoff

Read this first when picking up Mochi. Then read [PRD.md](PRD.md), [ARCHITECTURE.md](ARCHITECTURE.md), [RUNTIME.md](RUNTIME.md), and [METRICS.md](METRICS.md).

Date of this handoff: 2027-01-01.

## Goal

Build Mochi: a local-first, open-source Wispr Flow alternative. The shipping application is written in Blood. Speech uses TinyASR models and the Mochi engine in `engine/`. Setup lets the user add any TinyASR language. Windows and Apple Silicon both need a fast path.

## What already exists

- Skills: `generate-avatar`, `blood`, `tinyasr` under `.agents/skills/`
- Speech engine source: `engine/` (Mochi-owned Blood engine, adapted from the starting Blood port)
- Starting Blood port: [tinyasr.blood](https://github.com/mahimairaja/tinyasr.blood). The snapshot Mochi started from was `third_party/tinyasr.blood/`, removed once `engine/` replaced it; it is still in git history (`git show 30e400e:third_party/tinyasr.blood/README.md`)
- TinyASR Rust vendor tree: `vendor/tinyasr/`
- Smoke binary: `tools/tinyasr-smoke/`
- Pack census: `docs/PACK_CENSUS.json` and `tools/pack_census.py`
- Local models: `models/en-ru-uk.tzf`, `models/hi-mr-ur.tzf`, `models/zh.tzf`, `models/ja.tzf`, `models/vi.tzf`, `models/silero_vad.onnx`, `models/tinylid.bin`, `models/tinypar.tpar`
- WAV fixtures and TinyASR oracles: `fixtures/*.wav`, `fixtures/oracle/*.txt`
- Paragraph fixtures: `fixtures/para_en.txt`, `fixtures/para_long.txt`
- Product docs in `docs/`
- Avatar: `assets/avatar/mochi.json`
- License: Apache-2.0 (`LICENSE`, `NOTICE`)
- App: `app/` (onboarding that downloads models and lets you try dictation, then the hub; CLI `catalog`, `fetch`, `helpers`, `try`, `status`)
- Windows dictation: WASAPI mic, Ctrl+Win / Right Ctrl / Caps Lock hold-to-talk, floating bar, clipboard paste and restore
- Resident engine: `mochi-engine serve`, driven by `app/engine_client.blood`
- Rewrite P0, anko/rice theme, history and time-saved stats
- Packaging: `scripts/package-windows.ps1` (installer + zip), `scripts/package-macos.sh` (DMG); site in `site/`
- Benchmarks: `scripts/bench.py`, results in `bench/results/`; plan in [ROADMAP.md](ROADMAP.md)
- Mac sources, `scripts/mac-build.sh`, `docs/MAC.md`
- Download docs, CONTRIBUTING, SECURITY, CI workflows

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
6. After every performance change, append a row to `docs/METRICS.md` with the full machine spec, command, and raw numbers. Attach a screenshot of the system and of RAM use when the measurement is local.
7. Reuse `assets/avatar/mochi.json`. Do not generate a second mascot.
8. Develop in `engine/` and `app/`. Do not keep developing in `tinyasr.blood/`.
9. `main` is protected. Work on a branch, push it, and open a pull request ([CONTRIBUTING.md](../CONTRIBUTING.md)). Never push to `main` or create, move, or delete `v*` tags: a tag publishes a release.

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

The Mac sources are already in the tree. Build once, then run and debug. See [MAC.md](MAC.md).

```sh
./scripts/mac-build.sh
./scripts/mac-debug.sh
```

- Confirm mic permission, Accessibility paste, overlay, Control+Option hotkey.
- Compare fixtures to `fixtures/oracle/`.
- Run Metal and `--cpu` on the same WAV.
- Japanese stays on the CPU encoder until Metal Zapformer lands.
- Packs with LSTM, `lang_dec`, conv2, or TDT use the CPU decoder.
- Record wall clock, peak RAM, and the Mac model, chip, RAM, macOS, Blood, and Clang in [METRICS.md](METRICS.md).
- Do not claim a speed win unless the ledger has the new Mac numbers.
- On a physical Mac, run the release check in [MAC.md](MAC.md) and record the demo film's Mac footage ([film/README.md](../film/README.md)).

## Current engine status

Windows CPU file transcribe matches TinyASR on `en`, `ru`, `hi`, `hi-Deva`, `ur`, `zh-Hans`, `ja`, `ja-Hira`, and `ja-Kana` (METRICS L17–L22, L30–L32). `--lang` selects the pack row. Packs with `joiner.duration_linear` use TDT greedy/beam. Language writing rules (`ends`, `full_stop`, `units=char`) are applied. Zapformer (`arch=1`) packs load through `engine/zapformer.blood`; Japanese uses decoder conv2 and `lang_size=0`. Zapformer currently runs on the CPU encoder only.

Blood tinylid (`engine/lid.blood`) matches TinyASR top-1 on `en`, `hi`, `ja`, `ru`, and `zh-Hans`, including restrict-to-installed codes (METRICS L38–L43). Auto language uses VAD speech and the installed candidate list.

Blood tinypar (`engine/para.blood`) matches TinyASR break probabilities and the `para_long.txt` format (METRICS L46–L47). Paragraph breaks start at 300 characters.

Language setup lives in `app/`. The catalog lists all 38 census packs. `mochi fetch` downloads `.tzf.gz` plus helpers over HTTPS (`http` + `tls.awslc`), gunzips with `std.compress.gzip`, and writes `models/`. The setup window searches by name or code, adds a missing pack, and stores default language, Auto, pin, and the resident pack in `models/mochi-setup.json`. First HTTPS pack download on this laptop: `vi.tzf` 41,179,177 bytes in 4.924 s (METRICS L51).

Windows dictation is in `app/`. WASAPI captures 16 kHz mono (`micprobe`, METRICS L57–L58). Hold Ctrl+Win to record, release to transcribe and paste. Rewrite P0 drops fillers, applies spoken punctuation, Backtrack, lists, dictionary, and snippets. `dictate-file fixtures/en.wav` matches the English oracle after rewrite (METRICS L62). The hub is the default window after setup (METRICS L64, L68).

Mac sources are in `app/mac_input.m` and `app/metal_bridge.m`. CI builds the Apple Silicon DMG, and every release attaches it. The teammate can also build with `scripts/mac-build.sh` and debug with `scripts/mac-debug.sh`.

Still open: Metal GPU decoder LSTM, `lang_dec`, and TDT; Metal Zapformer; live spoken-utterance latency.

## Do not claim yet

- That Mochi is faster than Wispr Flow, Handy, or TinyASR on this Windows laptop
- That Blood is faster than TinyASR Rust on Windows
- End-to-end spoken dictation latency until a live utterance is timed
- Any Apple Silicon speed number until a Mac run is in the ledger

Published Apple Silicon numbers from the starting Blood port README may be cited as upstream results, labeled as M4 / not this machine.
