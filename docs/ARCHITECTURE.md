# Mochi architecture

Date: 2027-01-01. Status: engine CPU path, onboarding with downloads, Windows dictation, rewrite P0, the hub, the Windows installer and the macOS DMG are in the tree. Metal vs CPU transcripts match on GitHub's Mac runner (METRICS V3–V5). A physical Mac run is still required for permissions, the event tap and paste.

## Thesis

Wispr Flow is cloud STT plus a rewrite layer plus system-wide insert. Open-source clones usually stop at local STT and paste. Mochi keeps the Flow loop, runs it locally, and implements the product in Blood.

```
[hotkey] -> [mic 16 kHz mono] -> [Silero VAD]
    -> [tinylid if language is Auto]
    -> [TinyASR pack for one language code]
    -> [rewrite rules, optional local rewrite]
    -> [insert at cursor]
    -> [local history: raw + rewritten]
```

## Process shape

Two native Blood processes (see [ROADMAP.md](ROADMAP.md) for the diagram and the plan):

- `Mochi` (`app/`): the main window (onboarding, then Home / History / Dictionary / Languages / Settings), the floating bar with `assets/avatar/mochi.json`, the talk-key hook, mic capture, rewrite, paste, and the local store (JSON files in the models folder).
- `mochi-engine serve` (`engine/`): one resident child per language pack, loaded once, fed one `T clip.wav` line per dictation, answering one JSON line. The pipe costs about 2 ms (METRICS L74).

A separate engine process keeps the UI responsive during a 0.3–2 s transcription and an engine crash costs only a restart on the next dictation (`ensure_engine`). A sidecar rewrite model, if added later, is optional and local. Core dictation does not depend on it.

## Blood packages to use

Search again at implementation time. As of Blood 0.0.28:

| Need | Package |
| --- | --- |
| Windows and windows | `ui`, `ui.app` |
| Dialogs, links, notifications | `ui.desktop` |
| Settings | `config` |
| History / dictionary | `kv` or `bsqlite` / `sql` |
| GPU host helpers | `gpu` (simulator for tests; not a drop-in Metal replacement) |
| Headers from Blood structs | `abi` (C, Metal, WGSL, HLSL) |
| macOS interop | `objc` (workspace-only) |

`audio` in Blood is synthesis, not microphone capture. Mic capture stays FFI: AVFoundation on Mac (already in `engine/metal_bridge.m`) and WASAPI on Windows.

## Speech engine

Mochi engine in `engine/`:

| Module | Role |
| --- | --- |
| `tzf.blood` | Read TZF1–TZF7 packs; INT4/INT8 dequantized to f32 on load |
| `fbank.blood` | 80-bin features |
| `vad.blood` | Silero VAD, 512-sample chunks |
| `encoder.blood` | CPU Zipformer2, language vector added to encoder frames |
| `zapformer.blood` | CPU Zapformer for `arch=1` packs; `SpeechEnc` picks Zipformer2 or Zapformer |
| `gpu_encoder.blood` / `gdec.blood` / `kernels.metal` | Metal (or CPU emulator) encoder and RNN-T |
| `rnnt.blood` | Decoder + joiner; language rows, LSTM, `lang_dec`, TDT |
| `pieces.blood` | File pipeline, cut at sentence ends |
| `live.blood` | Live session, 40 ms frames, re-decode every 0.32 s, end-of-turn head |
| `head.blood` | End-of-turn |
| `text.blood` | Token tidy-up |
| `lid.blood` | tinylid TLID v1 language ID; VAD speech; restrict to installed codes |
| `para.blood` | tinypar TPAR4 paragraph and line breaks |
| `dev.blood` / `metal_bridge.*` | Device + mic FFI |
| `gmain.blood` | CLI: transcribe, live, lid, para, check, bench |

Oracle: TinyASR Rust at commit `c2e03f2`, via `engine/reference/`. Local smoke: `tools/tinyasr-smoke`.

Engine work still open before product claims:

1. WASAPI mic with the same 16 kHz mono float32 contract
2. Keep `--cpu` as the numeric check against GPU output (`check` wants max abs diff < 0.01)
3. Metal GPU decoder still needs LSTM, `lang_dec`, and TDT; CPU already has them
4. Metal Zapformer encoder; Windows CPU Zapformer already matches Japanese TinyASR

Audio contract from the tinyasr skill: mono float32, 16 kHz, samples in [-1, 1]. File mode for recordings. Session / live mode for the microphone.

## Language manager

- Catalog: [LANGUAGES.md](LANGUAGES.md)
- Download: Hugging Face `TelegramMessenger/TinyASR`, gunzip `.tzf.gz`
- Shared files: `silero_vad.onnx`, `tinylid.bin`, `tinypar.tpar`
- Resident set: one pack at a time unless the user pins more
- Auto language: tinylid on VAD speech, candidates = installed codes only, first 30 s
- Changing language starts a new session

## Rewrite

Rules in Blood, always local:

1. Dictionary and snippets
2. Spoken punctuation and line breaks
3. Filler removal
4. Backtrack heuristics
5. List detector (ordinals and sequence words)
6. tinypar when loaded and text is long
7. Style by focused app (P1)
8. Surrounding-text casing and spacing

Optional P1 model rewrite sits after rules, with a 2 s budget. Failure pastes the last good text.

## Insert and hotkeys

Windows:

- Low-level keyboard hook or `RegisterHotKey` for the chord
- Paste with clipboard save/restore; `SendInput` Ctrl+V
- Detect password / secure fields and refuse to read them

macOS:

- Event tap for hold-to-talk if a bare modifier is required; Accessibility
- AX selected-text insert, clipboard fallback (Google Docs, Electron, and similar)

Linux is P2. Flow already ships it; Mochi v1 is Windows + Apple Silicon as requested.

## Overlay

Small always-on-top Blood window: Mochi avatar, level meter, partial text, language chip. Hidden when idle.

## Privacy

- No telemetry default
- History on disk, user-deletable
- Context Awareness off by default if added
- Model downloads are explicit

## Testing

- Engine: TinyASR Rust oracle, `tinyasr.blood` `check` / `live` event compare
- Product fixtures: list speech, Backtrack speech, `en` and `hi` utterances, one script variant
- Perf: append [METRICS.md](METRICS.md) after each change
