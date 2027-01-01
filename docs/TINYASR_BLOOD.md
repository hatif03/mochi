# Starting Blood port study

Date: 2027-01-01. Shipping engine: `engine/`. The frozen snapshot this study describes was `third_party/tinyasr.blood/`; it is no longer in the tree, and git history keeps it (`git show 30e400e:third_party/tinyasr.blood/README.md`).

Starting Blood port referenced from [tinyasr.blood](https://github.com/mahimairaja/tinyasr.blood) by Mahimai Raja.

## What it is

A Blood port of TinyASR's Zipformer2 transducer. The model files are unchanged TinyASR `.tzf` packs. The encoder was rebuilt for the Mac GPU with hand-written Metal kernels. CPU encoder, VAD, fbank, RNN-T, live session, and TZF reader are Blood ports of the TinyASR Rust sources.

License of the engine: Apache-2.0. Metal bridge adapted from whisper.blood / llama.blood (MIT). TinyASR: Apache-2.0. Silero VAD: MIT.

## Why Mochi uses it

- Same models the product will download
- Already in Blood, which is the application language
- Metal path is the Apple Silicon speed story (published ~3 s for 10 min on M4)
- CPU encoder and emulator exist as numeric references
- Live session, VAD cuts, and end-of-turn are already ported

## CLI

From `gmain.blood`:

- `transcribe MODEL.tzf FILE.wav [--vad silero_vad.onnx] [--time] [--cpu] [--batch N]`
- `live MODEL.tzf --vad silero_vad.onnx [--mic | FILE.wav]`
- `check`, `check2`, `bench`, `fbcheck`, plus hidden `headcheck`, `beambench`, `vadcheck`

Default transcribe without `--vad` cuts every 20 s. `--vad` is the accurate path. `--cpu` runs the encoder on CPU. Live needs the end-of-turn head in the pack.

## Pipeline

1. WAV 16 kHz mono 16-bit (`wav.blood`)
2. Optional Silero VAD (`vad.blood`), 40 ms frames (`FR = 640`)
3. Fbank 80 bins (`fbank.blood`)
4. Zipformer2 encoder, full context, output 25 Hz x 512
5. RNN-T beam 4 (`rnnt.blood` / `gdec.blood`)
6. Text tidy (`text.blood`)

File pieces (`pieces.blood`): end-of-turn after 0.24 s pause, 3 s silence ends a piece, 20 s cap, left context on recut.

Live (`live.blood`): second-pass mode, 4 s left context, re-decode on pause or every 0.32 s of new speech, EOU at 0.24 s and 0.48 s silence.

## References the project uses

| Reference | Role |
| --- | --- |
| TinyASR Rust `c2e03f2` | Correctness and timing oracle (`reference/`) |
| `transcribe20.rs` | 20 s pieces, beam 4 |
| `filetx.rs` | `--vad` file path |
| `livetx.rs` + `TA_SKIP_STREAM=1` | live second-pass compare |
| `kernels.metal` | Metal encoder/decoder |
| `python/tinyasr_transformers` | PyTorch port checked against Blood f32 |
| Hugging Face TinyASR models | Unchanged weights |
| Silero VAD ONNX | Silence cuts |

## Gaps Mochi must close

| Gap | Evidence |
| --- | --- |
| Windows unsupported | README; `package.blood` has no `windows` link; local `blood build` failed with undefined `tb_*` |
| Language 0 only | `encoder.blood` `lang_vec: le[0..d0]`; `rnnt.blood` `ids` for language 0; comments say "language 0" |
| English-tested only in that README | Pack `en-es-it-pt` mentioned; Mochi must test every installed pack |
| Live mic is Mac AVFoundation | `tb_mic_*` in `metal_bridge.m`; stub returns failure |
| CPU path is slow f32 | `encoder.blood` header; `--cpu` help text |
| tinylid / tinypar not in the Blood CLI | Product setup and paragraphs need them; TinyASR Rust already has both |
| `blood check` is not `blood build` | Check passed on Windows; link did not |

## Local Windows results

See [METRICS.md](METRICS.md) L1 and L2.

## Files to read before editing the engine

`README.md`, `package.blood`, `gmain.blood`, `encoder.blood`, `gpu_encoder.blood`, `dev.blood`, `live.blood`, `rnnt.blood`, `tzf.blood`, `metal_bridge.h`, `metal_stub.c`, `reference/README.md`.
