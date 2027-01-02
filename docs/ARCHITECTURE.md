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
- `mochi-engine serve` (`engine/`): one resident child per language pack, loaded once, answering one JSON line per request line. While the key is held the app sends `A OFFSET chunk.wav` every half second; the engine runs VAD on the new audio and transcribes each stretch of speech that has ended (`Engine.stream_push` in `engine/pieces.blood`). On release `F clip.wav` carries the whole recording: if it starts with the streamed samples the engine transcribes only the rest (`stream_finish`), otherwise it makes one pass. `T clip.wav` is one pass, `C` drops a dictation, `L CODE` switches language. Replies carry the text on one line and, with `--para tinypar.tpar`, the same text with tinypar's breaks (`para`). The pipe costs about 2 ms (METRICS L74); `tools/serve_stream.py` checks that streamed and one-pass text match.

A separate engine process keeps the UI responsive during a 0.3–2 s transcription and an engine crash costs only a restart on the next dictation (`ensure_engine`).

AI formatting, off by default, is a third, short-lived process: `mochi polish` (`app/polish.blood`). The app writes one JSON line, `{"text": ...}`, to the child's stdin and reads one back (`ok`, `text`, `error`, `ms`, `model`); the app itself still has no `http.Client` in its effect rows. The child reads the key (DPAPI on Windows, Keychain on macOS, as `std.Redacted`), builds the provider's request (OpenAI-style `/chat/completions`, or Anthropic `/messages`), and hands it to the system `curl` as a config on stdin (`curl -q -K -`), so the key never appears in a process's arguments. It uses curl rather than Blood's `http` because `tls.awslc` speaks only TLS 1.3, and some servers people point this at (IFM, many self-hosted ones) speak only TLS 1.2. A reply is used only if its word count is within 0.3×–1.6× of the dictation (`polish_sane`); otherwise, on an error, or after 15 s, the app pastes its own text. Core dictation does not depend on it.

Updates are one more short-lived process, and only when the person asks. **Check for updates** in Settings → About runs `mochi update --progress` (`app/update.blood`), which asks `api.github.com` for the latest release and prints `latest X.Y.Z`. An installed Windows copy, the one with Inno Setup's `unins000.exe` beside `Mochi.exe`, then offers **Update to X.Y.Z**, which runs `mochi update get --progress`. That child downloads `Mochi-Setup-x64.exe` into `models\update`, from a URL it builds from the version number rather than one taken from GitHub's answer. It keeps the file only if its SHA-256 is the `digest` GitHub lists for that asset, and prints `ready PATH`. The app starts the installer with `/SILENT` and quits. The installer replaces the program files, leaves `models` alone and opens the new Mochi (the `skipifnotsilent` entry in `packaging/windows/mochi.iss`). A Mac, Linux or portable copy opens the release page instead. The release workflow's Windows job checks the installer half on its VM: it installs, runs the installer again over the running copy, and checks that the old Mochi quit, the models folder stayed and the new one opened.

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
| `tzf.blood` | Read TZF1–TZF7 packs; INT4/INT8 weights stay codes until taken: encoder matrices and the decoder embedding stay int8 in memory, the rest become f32 |
| `fbank.blood` | 80-bin features |
| `vad.blood` | Silero VAD, 512-sample chunks |
| `encoder.blood` | CPU Zipformer2, language vector added to encoder frames; its integer layers run on `int8_x86.c` when the CPU has AVX2 |
| `int8_x86.c` | TinyASR's x86 integer products: int8 activations times the int4/int8 codes, AVX-VNNI or AVX2 picked by CPUID (`MOCHI_INT8=0` or `avx2` to choose), every level the same bits; other CPUs keep the f32 products |
| `zapformer.blood` | CPU Zapformer for `arch=1` packs; `SpeechEnc` picks Zipformer2 or Zapformer; its integer layers use `int8_x86.c` too |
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
- Download: Hugging Face `TelegramMessenger/TinyASR` at the commit in `HF_BASE` (`app/fetch.blood`), each `.tzf.gz` checked against its SHA-256 from the catalog (the file's Git LFS id at that commit), then gunzipped
- Shared files: `silero_vad.onnx`, `tinylid.bin`, `tinypar.tpar`
- Resident set: one pack at a time unless the user pins more
- Auto language: tinylid on VAD speech, candidates = installed codes only, first 30 s
- Changing language starts a new session

## Rewrite

Rules in Blood, always local:

In `app/rewrite.blood`, over words with line and paragraph breaks kept as tokens, in this order:

1. tinypar's breaks, from the engine (`para`), when the text is 300 characters or more
2. Spoken punctuation and line commands, skipped after a determiner or before "of"
3. Fillers and "you know," asides
4. Dictionary and snippets
5. Spoken corrections of a number, time, day or month ("at 2, actually 3"; cue words in a row count as one, "Thursday, actually no, Friday", but a bare "no" before a noun is not a cue, "actually no Friday slots are left"; Hindi "नहीं")
6. "scratch that": the sentence before it goes
7. Lists: punctuated markers of one family counting up from 1
8. Chat tone in chat apps (in `app.blood`, after the rules)
9. Surrounding-text casing and spacing (P1)

Two taped property tests fuzz the rules with trigger words (`blood test -k "the rules" --fuzz 60s`): they never invent a word and never leave stray spaces.

AI formatting (above) sits after the rules, with a 15 s budget, because a network model takes 1–4 s. Failure pastes the rules' text.

## Insert and hotkeys

Windows:

- Low-level keyboard hook or `RegisterHotKey` for the chord
- Paste with a save and restore of every clipboard format that is memory, and enhanced metafiles (`ms_clip_save` / `ms_clip_restore`); `SendInput` Ctrl+V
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
- AI formatting is off by default, sends text only (never audio) to the server the user picked, and keeps the key sealed by the OS

## Testing

- Engine: TinyASR Rust oracle, `tinyasr.blood` `check` / `live` event compare
- Product fixtures: list speech, Backtrack speech, `en` and `hi` utterances, one script variant
- Perf: append [METRICS.md](METRICS.md) after each change
