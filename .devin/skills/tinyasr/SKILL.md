---
name: tinyasr
description: Build, integrate, and run tinyasr on-device speech-to-text for 75 languages. Use when adding offline ASR, transcribing local audio, choosing a TinyASR language pack or code, calling the C or Rust API, running tinylid language identification, or working with .tzf models, 16 kHz mono audio, Session, or Transcription.
license: Apache-2.0
compatibility: Requires a C or Rust toolchain to build the library, plus downloaded .tzf / VAD model files. Recognition itself is offline.
metadata:
  source: https://github.com/dkaraush/tinyasr
  docs: https://tinyasr.net/
---

# tinyasr

tinyasr is an on-device speech recognition library (Rust + C API, Apache-2.0). Audio stays on the machine. There is no hosted app and no cloud endpoint.

Use this skill when the task is to transcribe speech locally, ship tinyasr in an app, pick a language pack, or debug recognition quality. Official overview: https://tinyasr.net/ and https://github.com/dkaraush/tinyasr.

## Rules that prevent most failures

- Feed **mono float32 PCM at 16 kHz**, samples in `[-1, 1]`. Resample and downmix first.
- Pass **exactly one language code** per session or file pass. Lists such as `"en,ru"` are errors. If the language is unknown, run tinylid first.
- Load the **uncompressed** `.tzf` pack. Hugging Face ships `.tzf.gz`; gunzip before `tinyasr_load` / `Models::load`.
- Always load `silero_vad.onnx` with the pack.
- Use **file / Transcription mode** for recordings. Use **Session** only for live microphone audio.
- Match thread count to **fast cores**. Mixing in slow cores often slows a phone down.
- Keep audio on device. Do not upload recordings to a speech API when this skill is in use.

## Choose the pack and code

1. Identify the spoken language, or detect it with tinylid.
2. Look up the pack and exact code in [references/languages.md](references/languages.md).
3. Download only that pack plus the shared helpers:

```bash
python scripts/fetch_models.py --pack en-ru-uk --out models
```

Shared files: `silero_vad.onnx`, `tinylid.bin`, and optionally `tinypar.tpar` for paragraph breaks.

Prefer the exact variant when script matters: `zh-Hans` vs `zh-Hant`, `uz-Latn` vs `uz-Cyrl`, `ku-Kurmanji` vs `ku-Sorani`, `ja` vs `ja-Hira`. A bare `"uz"` selects the model's first Uzbek variant.

## Get the library

Do **not** clone the full GitHub repo unless you need the bundled models. That checkout is about 1.3 GiB. Prefer crates.io or a sparse source checkout, then fetch models from Hugging Face.

```bash
# Rust crate
cargo add tinyasr

# Or source without the 1.3 GiB model tree
git clone --depth 1 --filter=blob:none --sparse https://github.com/dkaraush/tinyasr.git
git -C tinyasr sparse-checkout set include src Cargo.toml README.md LICENSE web
```

Native C library:

```bash
cargo build --release --features c-api
# produces target/release/libtinyasr.a (tinyasr.lib / tinyasr.dll layout depends on the target)
```

Headers: [references/tinyasr.h](references/tinyasr.h) and [references/tinylid.h](references/tinylid.h). API notes: [references/api.md](references/api.md).

WebAssembly (from `web/wasm` in the source tree):

```bash
rustup target add wasm32-unknown-unknown
RUSTFLAGS="-C target-feature=+simd128" cargo build --release --target wasm32-unknown-unknown
```

## Recognize

Rust, current API (`Session::new` takes one language string):

```rust
let asr = std::fs::read("models/en-ru-uk.tzf")?;
let vad = std::fs::read("models/silero_vad.onnx")?;
let models = tinyasr::Models::load(tinyasr::Files { asr: &asr, vad: &vad })?;
models.set_threads(4);

let pcm: Vec<f32> = /* 16 kHz mono */;
let mut lid = tinyasr::lid::Model::from_bytes(&std::fs::read("models/tinylid.bin")?)?;
lid.set_vad(&vad)?;
let lang = lid.detect(&pcm, &models.langs()).map(|(code, _p)| code).unwrap_or_else(|| "en".into());

let mut file = tinyasr::Transcription::new(&models, &lang, tinyasr::DEFAULT_BEAM)?;
file.push(&pcm);
file.finish();
for words in file {
    // words: Vec<tinyasr::Word> with text, start, end, join
}
```

Live audio uses `tinyasr::Session::new(&models, &lang, Default::default())`, then `push` / `finish`.

C file pass: `tinyasr_load` → `tinyasr_file_new` → `tinyasr_file_push` → `tinyasr_file_finish` → drain `tinyasr_file_next`. Live: `tinyasr_session_new` / `tinyasr_session_push` / `tinyasr_session_finish`.

Optional context biasing (`title`, `description`, `caption`) helps names and uncommon words.

## After recognition

- Return punctuated text. Keep word timestamps when the caller wants captions or SRT.
- If tinylid confidence is low, say so and keep the guessed code visible.
- If the transcript is empty, check sample rate, channel count, silence, and whether the pack actually contains that language.
- Treat dictated agent prompts as drafts: map mangled identifiers to repo names and ask before destructive actions.

## Where to read next

| Need | Read |
| --- | --- |
| Pack ↔ language ↔ code | [references/languages.md](references/languages.md) |
| C / Rust call sequence, events, threads | [references/api.md](references/api.md) |
| Full C headers | [references/tinyasr.h](references/tinyasr.h), [references/tinylid.h](references/tinylid.h) |
| Download / unpack models | `python scripts/fetch_models.py --help` |
| Accuracy tables | https://github.com/dkaraush/tinyasr#models and https://dkaraush.github.io/tinyasr/benchmark.html |
