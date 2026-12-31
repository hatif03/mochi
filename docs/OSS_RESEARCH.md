# Open-source Wispr Flow alternatives

Date: 2027-01-01. Used to design Mochi. Star counts move; treat them as snapshots.

## What Flow users are buying

Hold, speak, release, cleaned text at the cursor. The differentiator is rewrite and structure: fillers, Backtrack, lists, dictionary, app-aware style. Cloud ASR is the privacy cost. Electron RAM is the resource cost.

Teardown from the previous session: Flow Smart Formatting turns sequence speech into numbered lists without requiring the words "bullet point." Reviews like the result and complain when list formatting is unpredictable. An alternative needs a visible formatting mode and undo rewrite.

## Projects

### Handy

- Repo: https://github.com/cjpais/Handy
- License: MIT
- Stack: Rust + Tauri, Mac / Windows / Linux
- Loop: shortcut, Silero VAD, Whisper or Parakeet, paste at cursor
- Strength: simple, offline, cross-platform, easy to fork
- Gap vs Flow: cleanup is not the product; no list engine, Backtrack, styles, or dictionary depth

Take: the hold/toggle paste loop, VAD, and Windows support.

### VoiceInk

- Repo: https://github.com/Beingpax/VoiceInk
- License: GPL-3.0
- Stack: native macOS
- Loop: local Whisper / Parakeet, optional AI enhancement, per-app modes, vocabulary, word replacements, Auto-Learn, assistant mode, custom commands
- Strength: closest Mac feature set to Flow / Superwhisper
- Gap: Mac only; signed builds are a paid license; rewrite is optional LLM, not a dedicated list engine

Take: modes, dictionary vs replacements, clipboard restore, 2 s enhancement ceiling from local-clone writeups.

### OpenWhispr

- Repo: https://github.com/OpenWhispr/openwhispr
- Stack: Electron, React, whisper.cpp, Parakeet via sherpa-onnx, optional cloud
- Loop: overlay + control panel, local history, rewrite transforms, meeting notes
- Strength: cross-platform rewrite and notes
- Gap: Electron weight; some cloud/sync surfaces

Take: dual window (overlay + settings), transforms, local history. Avoid Electron as Mochi's shell.

### Whispering

- Provider-agnostic transcription, optional polish, AGPL
- Take: provider split. Mochi still standardizes on TinyASR for v1.

### local-flow research

- https://github.com/CatMizu/local-flow `WISPRFLOW_RESEARCH.md` (2026-07-14)
- Local clone pipeline: hotkey, mic, local STT, Ollama cleanup, insert
- Latency budget ~1–2 s
- Mac insert: AX first, clipboard fallback
- Fn hold needs an event tap; a normal chord is simpler for v1

Take: latency budget, insert fallback, keep rewrite warm, fail open to raw transcript.

## Comparison for Mochi

| | Flow | Handy | VoiceInk | OpenWhispr | Mochi plan |
| --- | --- | --- | --- | --- | --- |
| Where speech runs | Cloud | Local | Local, cloud optional | Local or cloud | Local TinyASR |
| Rewrite / lists | Yes | No default | Optional LLM | Transforms | Rules first, optional local model |
| Windows | Yes | Yes | No | Yes | Yes, v1 |
| Apple Silicon | Yes | Yes | Yes | Yes | Yes, Metal |
| Shell | Electron-class RAM in rival benches | Tauri | Native Mac | Electron | Blood `ui` |
| Models | Proprietary Canto | Whisper / Parakeet | Whisper / Parakeet | Whisper / Parakeet | TinyASR ~30–38 MiB packs |
| Languages | 100+ | Model-dependent | Model-dependent | Model-dependent | TinyASR 75 + setup downloads |

## Design choices that follow

1. Native Blood UI, not Electron
2. TinyASR for size, RAM, and 75-language setup
3. Rewrite and lists as P0, unlike Handy
4. Windows + Apple Silicon in v1, unlike VoiceInk
5. Local history with raw vs rewritten
6. Measure RAM and latency; Flow's resource cost is part of the opening

## Sources read

- Handy README
- VoiceInk README and docs (modes, vocabulary, replacements)
- OpenWhispr README / architecture notes
- local-flow Wispr Flow research
- Wispr Flow help: system requirements, languages, Smart Formatting (via prior teardown)
- TinyASR README and benchmark page
- `tinyasr.blood` README and sources
