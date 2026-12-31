# tinyasr API notes

Current library version is 10: one language per recognition. Prefer the headers and `src/lib.rs` in the checkout you are building over older docs.rs snippets that still show `Session::new(..., &["en"], ...)`.

## Audio

- Sample rate: 16_000 Hz
- Layout: mono `f32` in `[-1, 1]`
- Convert WAV/MP3/Opus/WebM before calling the library. `ffmpeg` is the usual converter:

```bash
ffmpeg -i input.webm -ac 1 -ar 16000 -f f32le out.f32
```

## Load

Need uncompressed bytes or paths:

- recognizer: `<pack>.tzf`
- VAD: `silero_vad.onnx` (v5 or v6)
- optional paragraphs: `tinypar.tpar`
- optional LID: `tinylid.bin`

C:

```c
tinyasr_models *m = tinyasr_load_file("models/en-ru-uk.tzf", "models/silero_vad.onnx", err, sizeof err);
tinyasr_set_para_file(m, "models/tinypar.tpar", err, sizeof err);
tinyasr_set_threads(m, 4);
```

Rust:

```rust
let models = tinyasr::Models::load(tinyasr::Files { asr: &asr, vad: &vad })?;
models.set_threads(4);
```

A corrupt or wrong-version model makes load fail with a reason. It should not crash.

## Language

`tinyasr_session_new` / `tinyasr_file_new` and Rust `Session::new` / `Transcription::new` take **one** code.

If unknown:

```c
tinylid_set_vad(lid, vad, vad_len);
tinylid_detect(lid, pcm, n, "en,ru,uk", lang, sizeof lang, &p);
```

tinylid hears the first 30 s. Restrict candidates to languages you actually ship. Spelling variants sound the same; list the script the user writes first.

To change language, start a new session or file pass.

## Live session events

`push` / `finish` return a JSON array (C) or `Vec<Event>` (Rust):

- `commit`: final words, append them
- `partial`: replace the previous partial (`open` + `tail`)
- `eou`: end-of-turn at a pause; `p > 0.5` means the sentence ended
- `replace`: when tinypar is loaded, finish may replace committed words with paragraphed text

Returned C strings live until the next call on that object. Session and file objects are not thread-safe; loaded models can serve several of them.

## File / recording pass

Use this for anything already recorded. RAM stays around 2–3 MiB of audio even for long files.

1. `tinyasr_file_new` / `Transcription::new`
2. push chunks
3. drain ready pieces
4. `tinyasr_file_finish`
5. drain until no more pieces

Default beam is 4. Beam 1 is greedy and fastest.

## Threads

Call `tinyasr_set_threads` after load and before the first session. Use the performance-core count, not every logical CPU. On Android, pin the calling thread to big cores first. Details are in `tinyasr.h`.

## Word fields

Each word has `text` (punctuation included), `start`, `end` in seconds, and `join`. When `join` is true, write the token with no leading space (Chinese characters, Khmer syllables).
