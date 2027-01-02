# Mochi PRD

| Field | Value |
| --- | --- |
| Product | Mochi |
| Status | Windows app runs on the development laptop. Apple Silicon sources are ready for a Mac debug pass |
| Date | 2027-01-01 |
| License | Apache-2.0. See repository `LICENSE` and `NOTICE` |
| Platforms v1 | Windows 10/11 x64 and Apple Silicon macOS 15+ |
| Implementation language | Blood for the application. OS capture, hotkeys, paste, and GPU backends through FFI |

## 1. Problem

Wispr Flow made system-wide dictation feel like writing. Hold a shortcut, speak, release, and cleaned-up text lands in the focused field. The useful part is the rewrite: fillers drop, mid-sentence repairs apply, numbered lists form, names stick, and tone follows the app.

That loop currently costs a cloud pipeline, a heavy desktop shell, and a subscription. Open-source tools cover pieces of it. Handy pastes local transcripts on Mac, Windows, and Linux, and stops at transcription. VoiceInk adds Mac modes, dictionary, and optional LLM cleanup. OpenWhispr adds rewrite and meetings on an Electron stack. None of them is a small, inspectable, local Flow replacement that also runs well on a Windows laptop and an Apple Silicon Mac.

Mochi exists to close that gap with TinyASR models, a Blood engine, and a rewrite layer that treats structure as a product feature.

## 2. Product

Mochi is a tray dictation app. The user holds a shortcut, speaks, and releases. Mochi transcribes on device, rewrites the utterance into usable writing, and inserts it at the cursor. Audio stays on the machine. No account is required for the core loop.

The mascot is the validated avatar in `assets/avatar/mochi.json`. Use that same definition in setup, the recording overlay, the tray, and empty states.

## 3. Who it is for

- People who already use Wispr Flow and want the same hold-speak-paste habit without sending audio to a server
- Windows laptop users, including this development machine (i5-1235U, 16 GB, Iris Xe)
- Apple Silicon Mac users, where `tinyasr.blood` already has a Metal path
- Multilingual speakers who need to add TinyASR languages during setup, including script variants such as `zh-Hans` / `zh-Hant` and `hi` / `hi-Deva`

## 4. Constraints

1. The shipping application is Blood 0.0.28. Load `.agents/skills/blood/SKILL.md` before writing `.blood` code. Search existing Blood packages before adding helpers.
2. Speech uses TinyASR `.tzf` packs, Silero VAD, tinylid, and tinypar. Load `.agents/skills/tinyasr/SKILL.md`. One language code per session.
3. `engine/` is the Mochi speech engine, adapted from the starting Blood port, with the TinyASR Rust reference at commit `c2e03f2`.
4. Metal stays on Apple Silicon. Windows is brought up on this machine with a CPU path first. See [RUNTIME.md](RUNTIME.md).
5. Every speed, RAM, size, or accuracy claim is recorded in [METRICS.md](METRICS.md) before it is used in marketing or README copy.
6. Core dictation works offline after models are downloaded.

## 5. Setup

First launch is a short Blood UI flow:

1. Microphone permission and a 3-second level check
2. Language setup: browse TinyASR languages, add one or more, download the matching pack plus shared helpers
3. Default speaking language, or Auto with tinylid restricted to installed packs
4. Hotkey: hold-to-talk and optional hands-free toggle
5. Insertion permission (macOS Accessibility; Windows microphone plus paste)
6. Optional dictionary import

Language rules:

- Show human names and exact codes from [LANGUAGES.md](LANGUAGES.md)
- After a pack loads, trust the pack's own language list over the table
- Script variants are separate choices
- English lives in `en-ru-uk`. Spanish / Italian / Portuguese use `en-es-it-pt` even though that pack name includes `en`
- The user can add another language later without reinstalling the app

Currently on disk for development: English pack and Hindi pack, plus VAD, tinylid, and tinypar.

## 6. Core loop

```
hold hotkey -> capture 16 kHz mono -> every 0.5 s to the engine: VAD -> TinyASR on each
  finished stretch of speech -> release: the rest -> tinypar paragraphs
  -> rewrite (fillers, spoken commands, corrections, Backtrack, dictionary, lists, chat tone)
  -> insert at cursor -> keep raw + rewritten in local history
```

Push-to-talk is the default. Hands-free is a second shortcut. Escape cancels. Paste-last-transcript is available from the tray.

The keys match Wispr Flow's defaults so people can switch without relearning: Caps Lock (Windows) or fn (Mac) to talk, Ctrl + Win + Space or fn + Space for hands-free, a double tap of the talk key or a click on the bar for hands-free too, Alt + Shift + Z or Control + Command + V to paste the last one again. Mochi is always on like Flow: a resting bar at the bottom of the screen, a tray or menu bar icon with Open, Copy last transcript, Hide the bar for 1 hour and Quit, a window that only hides when closed, and a start at sign-in with no window.

Partial text may show in the Mochi overlay while speaking. The focused app receives the finished rewrite on release, matching Flow's paste-on-release habit, with an option to insert live commits later.

## 7. Features

### P0 — required for a direct Flow alternative

| Feature | Requirement |
| --- | --- |
| Global hold-to-talk and hands-free | Configurable shortcut, cancel, paste last |
| Insert into the focused field | Editors, browsers, chat, terminals. Restore the clipboard |
| Local TinyASR | Installed packs, VAD, punctuation from the model, word timestamps kept internally |
| Language setup | Add any TinyASR language the user navigates to; one code per utterance |
| Rewrite on by default | Fillers, punctuation, capitalization, paragraph breaks via tinypar when text is long |
| Backtrack | "actually", "scratch that", "never mind", restatements. Keep genuine uses of those words. Rules ship "scratch that" (drops the sentence before it) and one narrow "actually": a number, time, day or month followed by a cue ("actually", "no", "sorry", "wait", "I mean", "rather", or several in a row in any order: "actually no", "no wait, actually", "sorry, no") and another value of the same kind, where the new value closes the thought ("at 2, actually 3" → "at 3"). In Hindi "नहीं", "मतलब", "सॉरी" and "बल्कि" are cues, and the correction can follow the verb ("मंगलवार को रखते हैं, नहीं बुधवार को" → "बुधवार को रखते हैं"); "नहीं आ सकता" and "नहीं तो" stay. A rule cannot tell other uses of "actually" from "this is actually good", so the rest waits for the P1 model |
| Lists | Sequence speech ("first / second", "one / two", "1. / 2.") becomes a numbered list, separated from surrounding prose: markers with punctuation, counting up from 1, the first at a sentence start; the sentence before gets a colon, and what follows the last item becomes its own paragraph |
| Spoken punctuation | "period", "comma", "question mark", "colon", "new line", "next line", "line break", "new paragraph", "skip a line" win over automatic marks; not after "a" or "the" or before "of" ("a new line of credit") |
| Chat tone | In chat apps a one-line message of one or two sentences loses its final full stop |
| Streaming | While the key is held the engine transcribes each stretch of speech as it ends, so release waits only for the last one. The text must equal one pass over the same clip |
| Literal mode and undo rewrite | Raw transcript always stored. One action restores it |
| Personal dictionary | Add, replace, import, export |
| Surrounding-text insert | Match casing and spacing; continue mid-sentence |
| Offline core | No network after models are present |
| Windows + Apple Silicon | Both are v1 platforms |
| Low idle cost | Native Blood process. Record idle RAM in the ledger |

### P1 — needed to feel like Flow

| Feature | Requirement |
| --- | --- |
| Per-app styles | Chat, email, docs, terminal, AI prompt. Terminals default to literal |
| Snippets | Spoken trigger expands to saved text |
| Command mode | Select text, speak an instruction, replace the selection |
| Prompt Engineer | Turn a rambling brief into a structured prompt |
| Developer vocabulary | Identifiers, flags, file names |
| History | Local search. Raw vs rewritten |
| Live overlay partials | Mochi avatar plus partial transcript |
| Custom rewrite instructions | User-editable cleanup prompt or rule set |

### P2 — later

Linux desktop, mobile clients, encrypted sync, meeting notetaker, MCP, team dictionaries, Hinglish / code-switching beyond TinyASR's one-language-per-utterance limit.

## 8. Rewrite design

TinyASR already emits punctuation and capitalization. Flow's advantage is intent. Mochi therefore splits rewrite into two local stages:

1. **Rules (v1, Blood):** fillers, spoken punctuation, list detection, dictionary, snippets, surrounding-text casing, tinypar paragraphs
2. **Optional model rewrite (shipped as AI formatting):** lists, paragraphs and corrections when rules are not enough, from a model the user picks with their own key (OpenAI, Anthropic, Gemini, OpenRouter, Ollama, or any OpenAI-compatible server). Off by default; text only, never audio. If it fails, looks wrong, or takes over 15 s, paste the rule output and keep the raw text

Always keep the raw transcript. If rewrite fails, paste the raw transcript.

List behavior to match, from Flow's documented Smart Formatting:

Spoken: "There are three things we need to ship this week. First finish the pricing page. Second get legal to sign off. Third tell support about the Monday slip."

Written:

```
There are three things we need to ship this week.
1. Finish the pricing page.
2. Get legal to sign off.
3. Tell support about the Monday slip.
```

A visible formatting mode and undo rewrite address the review complaint that list formatting is hard to predict.

## 9. Non-goals for v1

- Cloud ASR as the default path
- Account system
- Meeting bot / Notetaker
- Training new ASR models
- Shipping the TinyASR Rust library as the app engine (it remains the oracle and Windows speed baseline)
- Claiming Windows GPU speed before a backend is measured

## 10. System design summary

See [ARCHITECTURE.md](ARCHITECTURE.md) and [OSS_RESEARCH.md](OSS_RESEARCH.md).

Steal from existing tools:

- Handy: hold / toggle, Silero VAD, paste at cursor, Windows + Mac
- VoiceInk: per-app modes, dictionary vs replacements, clipboard restore
- OpenWhispr: overlay + settings, rewrite transforms, local history
- local-flow research: AX then clipboard paste on Mac; 2 s rewrite ceiling; keep the model warm

Mochi's differences: TinyASR packs (~30–38 MiB, ~120 MiB RAM), Blood as one language for UI and engine, Metal on Apple Silicon from `tinyasr.blood`, and a measured Windows path.

## 11. Runtime summary

See [RUNTIME.md](RUNTIME.md) and [TINYASR_BLOOD.md](TINYASR_BLOOD.md).

| Platform | v1 speech path | Later |
| --- | --- | --- |
| Apple Silicon | Keep Metal encoder/decoder from `tinyasr.blood` | Language index, app shell |
| Windows | Link a stub, run CPU encoder, WASAPI mic, TinyASR Rust SIMD as speed baseline | AVX-aware CPU kernels, then Iris Xe / discrete GPU |
| This laptop threads | Prefer 2 performance cores for TinyASR; measure 2 vs 4 | Record in the ledger |

`tinyasr.blood` currently cannot link on Windows (`tb_*` undefined) and always uses language 0.

## 12. Success metrics

Track in [METRICS.md](METRICS.md).

- Correctness: Blood transcript matches TinyASR Rust on the same WAV
- Speed: release-to-paste; Apple Silicon vs published tinyasr.blood; Windows vs TinyASR Rust SIMD
- Memory: idle tray RAM and peak dictation RAM
- Product: list fixture, Backtrack fixture, language-setup fixture for at least `en`, `hi`, and one script variant
- Privacy: airplane-mode dictation succeeds after models are local

## 13. Risks

| Risk | Mitigation |
| --- | --- |
| Blood is pre-alpha; Windows support is experimental | Pin 0.0.28; keep TinyASR Rust oracle |
| Blood CPU encoder is the slow path, and the only one on Windows | Use it for correctness; SIMD, tiled matmuls, int8 weights in memory (L100–L113) and x86 integer kernels (L131–L135) so far; GPU next; compare to TinyASR Rust |
| Language 0 hardcoding | Block multilingual claims until fixed |
| Rewrite quality vs Flow's cloud LLM | Rules first, optional local model, undo rewrite |
| Paste fails in some apps | Clipboard fallback, restore clipboard, detect secure fields |
| Hybrid CPU: E-cores can slow TinyASR | Default threads = P-core count; measure |
| 16 GB laptop | One pack resident; unload unused packs |

## 14. Milestones

| Milestone | Done when |
| --- | --- |
| M0 Docs | This PRD, ledger, avatar, handoff exist (this document set) |
| M1 Windows engine link | `tinyasr.blood` builds on Windows and `transcribe --cpu` runs |
| M2 Language index | Selected code changes `lang_embed` and joiner rows; `en` and `hi` both work |
| M3 Dictation shell | Hotkey, mic, overlay avatar, paste on Windows and Mac |
| M4 Rewrite P0 | Fillers, lists, dictionary, literal mode, undo |
| M5 Speed | Ledger shows Windows and Mac numbers vs TinyASR Rust and vs previous Mochi build |

## 15. Open decisions

- Sign-in instead of a pasted key: ChatGPT sign-in is not open to other apps; OpenRouter's OAuth (PKCE) sign-in is the candidate
- GPU API on Windows: DirectCompute/HLSL vs Vulkan compute
- App license (engine pieces are Apache-2.0; confirm before first public release)

These do not block M1.
