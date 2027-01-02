# [![Mochi: talk, Mochi types](docs/media/banner.png)](https://mochi.devs.surf/)

<p align="center">
  <b>Hold a key, talk, let go. Clean text lands wherever you type.</b><br>
  Private dictation for Windows and Mac. Your speech becomes text on your own computer: no account, no cloud, no subscription. Written in <a href="https://blood-lang.org/">Blood</a>.
</p>

<p align="center">
  <a href="LICENSE"><img alt="Apache-2.0" src="https://img.shields.io/badge/license-Apache--2.0-7A1F2B"></a>
  <a href="#download"><img alt="Windows and macOS" src="https://img.shields.io/badge/platform-Windows_%26_macOS-7A1F2B"></a>
  <a href="https://blood-lang.org/"><img alt="Written in Blood" src="https://img.shields.io/badge/written_in-Blood-7A1F2B"></a>
  <a href="https://mochi.devs.surf"><img alt="devs.surf" src="https://devs.surf/badges/subdomain.svg"></a>
</p>

<p align="center">
  <a href="#download">Download</a> ·
  <a href="#what-its-for">What it's for</a> ·
  <a href="#benchmarks">Benchmarks</a> ·
  <a href="#the-keys">Keys</a> ·
  <a href="#privacy">Privacy</a> ·
  <a href="#build-from-source">Build</a> ·
  <a href="#docs">Docs</a> ·
  <a href="https://mochi.devs.surf/">Website</a>
</p>

<p align="center">
  <a href="site/img/demo.mp4"><img src="docs/media/demo-poster.png" width="820" alt="Play the 108-second demo: hold Ctrl + Win and talk, let go, and the words land in a notes window; then setup, your own AI model, and dictations in English, Hindi and Arabic"></a><br>
  <sub>The real app on a Core i5 laptop, 1 min 48 s, with sound. The first scenes were dictated by text-to-speech, with a script pressing the keys, and setup is sped up; the dictations are real recordings run through Mochi, and every wait after letting go plays as measured.</sub>
</p>

## Download

| Platform | Download | Needs |
| --- | --- | --- |
| Windows 10 / 11 | **[Mochi-Setup-x64.exe](https://github.com/hatif03/mochi/releases/latest/download/Mochi-Setup-x64.exe)** (installer) or [portable zip](https://github.com/hatif03/mochi/releases/latest/download/mochi-windows-x64.zip) | 64-bit Intel or AMD with AVX2 (most PCs from 2015 on) |
| Mac | **[Mochi-macos-arm64.dmg](https://github.com/hatif03/mochi/releases/latest/download/Mochi-macos-arm64.dmg)** | Apple Silicon, macOS 15 or later |
| Linux (preview) | **[mochi-linux-x64.tar.gz](https://github.com/hatif03/mochi/releases/latest/download/mochi-linux-x64.tar.gz)**, or [build it](#build-from-source) | x86-64 with AVX2, glibc 2.38 or later (Ubuntu 24.04, Debian 13, Fedora 39 on), PulseAudio or PipeWire |

The installer is per-user: no admin rights, a Start menu entry, and a clean uninstall from Settings → Apps. Nothing is code-signed yet, so Windows SmartScreen asks once (**More info → Run anyway**), and on a Mac you open it once, then choose **Open Anyway** in System Settings → Privacy & Security. Check files against [SHA256SUMS.txt](https://github.com/hatif03/mochi/releases/latest/download/SHA256SUMS.txt). To update, use **Settings → About → Check for updates**: on Windows it installs the new version over the old one, and elsewhere it opens the download. Your languages, history and settings stay. Coming from 0.3.0, which has no button, install the new version over the old one. More: [docs/INSTALL.md](docs/INSTALL.md#update).

The first run is the setup. Pick your languages (each shows its size), watch them download, check the microphone, learn the key, and dictate a sentence before you leave.

<p align="center"><img src="docs/media/onboarding-welcome.png" width="760" alt="Mochi's first-run setup: Talk. Mochi types."></p>

## What it's for

- **Writing without typing.** Email, chat, documents, code comments. Hold the key, say it, let go; Mochi pastes into the app you were in and puts your clipboard back.
- **Privacy.** Audio never leaves the computer. Unless you turn on AI formatting, the only network traffic is the one-time language download from Hugging Face, and an update check on GitHub when you ask for one.
- **Many languages.** 38 TinyASR packs covering more than 100 language and script codes. Download only the ones you speak.
- **Clean text.** Fillers go, spoken punctuation and "new line" work, "first … second …" becomes a numbered list, "at 2, actually 3" keeps the 3, and long dictations get paragraphs. Your dictionary and "say this, write that" replacements apply last. See [What you can say](#what-you-can-say).
- **Long dictations.** Mochi transcribes each sentence as you finish it, so when you let go only the last one is left to do.
- **Your own AI model, if you want one.** Turn on AI formatting and rambling thoughts come back as lists and paragraphs in the language you spoke, from OpenAI, Anthropic, Gemini, OpenRouter, Ollama on your own computer, or any OpenAI-compatible server, with your key. Off by default. See [Your own AI model](#your-own-ai-model).
- **Knowing what it saved you.** The home window counts words, time saved against typing, your speaking speed, and how long each dictation took from release to paste.

<p align="center">
  <img src="docs/media/onboarding-download.png" width="380" alt="Setup downloading 23 MB of 40 MB at 5.5 MB/s">
  <img src="docs/media/settings.png" width="380" alt="Settings: talk key presets, shortcuts, writing options">
</p>

## Benchmarks

Time to turn a clip into text with the engine already loaded (Mochi keeps it loaded between dictations). Windows runs on the CPU; the Mac uses Metal for the encoder. Every clip matched its reference transcript.

| Clip | HP Laptop 14s · Core i5-1235U · 16 GB · Windows 11 | GitHub VM · EPYC 9V74, 2 cores / 4 threads · Windows Server 2025 | GitHub VM · Apple M1 (virtual), 3 cores · macOS 26 · Metal |
| --- | ---: | ---: | ---: |
| English, 5.4 s | 0.58 – 0.68 s | 0.36 s | 0.20 s |
| Russian, 5.6 s | 0.65 – 0.69 s | 0.38 s | 0.20 s |
| Hindi, 7.0 s | 0.90 – 1.03 s | 0.57 s | 0.29 s |
| Urdu, 4.1 s | 0.70 – 1.22 s | 0.39 s | 0.22 s |
| Chinese (Simplified), 4.4 s | 0.76 – 0.88 s | 0.47 s | 0.27 s |
| Japanese, 5.6 s | 0.79 – 0.97 s | 0.61 s | 1.45 s (CPU: no Metal path for this pack yet) |
| Engine memory, one pack loaded | 114 – 154 MB | 114 – 146 MB | 399 – 417 MB (Metal); 161 – 205 MB (`--cpu`) |
| Oracle matches | 9 / 9 | 9 / 9 | 9 / 9 |

<sub>Laptop: three runs minutes apart, median of 3 warm clips each, alternating with 0.3.0's engine, which took 1.83 – 1.93 s for the English clip and 292 – 359 MB in the same runs; the spread is real laptop noise. The VMs are shared GitHub runners, so treat them as indicative, not as a real PC or Mac: the same Windows bench on an EPYC 7763 runner took about twice as long (V8 in the ledger). These are engine times, not yet the full release-to-paste time you feel. Windows GPUs are not used yet. On the Mac VM, Metal makes the encoder 11 to 27 times faster than the same VM's CPU, which leaves the CPU decoder as the next thing to speed up. Raw results: <a href="bench/results/">bench/results</a>. Every number, with the machine it came from: <a href="docs/METRICS.md">docs/METRICS.md</a>.</sub>

Measure your own machine (the record includes CPU, cores, RAM, GPU, OS, Blood and Clang versions, and leaves out your host and user name):

```sh
python scripts/bench.py            # writes bench/results/<date>-<machine>.md and .json
```

**Long dictations.** Mochi transcribes while you talk, so after you let go it only has the last sentence left. Fed from a file at real-time pace on the laptop above (a simulation, not a live dictation), an 87.6 s clip was ready 28–36 ms after its end instead of 29–30 s for one pass, and a 60 s clip cut mid-word in 0.4–0.6 s instead of 17–21 s. A single 7 s sentence with no pause still takes its own pass (1.3–2.1 s), because nothing in it ends before you stop talking. The text is the same either way (L92–L93 in the ledger).

On disk: the app and the engine take 6.6 MB, each language pack 36 to 48 MB, shared helpers 7 MB.

**Time and money.** Mochi computes time saved per dictation as words × 60 / 52 WPM (the average typing speed across 168,000 people, Dhakal et al., CHI 2018) minus the time you spent speaking and waiting. Mochi is free with no word limit; for comparison, Wispr Flow lists Pro at $12 a month billed yearly and a free plan of 2,000 words a week on Mac and Windows ([pricing](https://wisprflow.ai/pricing), [plans](https://docs.wisprflow.ai/articles/9559327591-flow-plans-and-what-s-included), checked January 2027).

## The keys

| Action | Windows | Mac |
| --- | --- | --- |
| Dictate (hold, let go to paste) | `Caps Lock` | `fn` |
| Hands-free (press again to stop) | `Ctrl` + `Win` + `Space` | `fn` + `Space` |
| Hands-free, another way | double-tap the talk key, or click the Mochi bar | the same |
| Cancel while listening | `Esc` | `Esc` |
| Paste the last dictation again | `Alt` + `Shift` + `Z` | `Control` + `Command` + `V` |
| Copy the last dictation | `Alt` + `Shift` + `X` | `Control` + `Command` + `C` |
| Other talk keys (Settings) | `Ctrl` + `Win`, Right `Ctrl` | `Control` + `Option`, Right `Command` |

These are Wispr Flow's defaults, so switching needs no relearning. Installs that finished setup on an older Mochi keep the key they had.

**Always on.** Like Wispr Flow, Mochi stays out of the way but never goes away. A small bar rests at the bottom of the screen: point at it to see the key, click it to dictate hands-free, right-click it for the menu. The tray icon (the menu bar on a Mac) opens Mochi, copies the last transcript, hides the bar for an hour or quits. Closing the window only hides it, and at sign-in Mochi starts with just the bar and the icon. A soft tone marks when listening starts and stops. The bar, the tone and starting at sign-in can each be turned off in Settings.

## What you can say

| Say | Mochi writes |
| --- | --- |
| "um", "uh", an aside like "you know," | nothing |
| "period", "comma", "question mark", "colon" | `.` `,` `?` `:` in place of the mark the model chose |
| "new line", "next line", "line break" | a line break |
| "new paragraph", "skip a line" | a blank line |
| "Here's my list. First, eggs. Second, milk." (or "one, two", or "1. 2.") | "Here's my list:" and one numbered line per item |
| "coffee at 2, actually 3" · "Thursday, actually no, Friday" · "मंगलवार को, नहीं, बुधवार को" | "coffee at 3" · "Friday" · "बुधवार को" |
| "Book Thursday, actually no, Friday." · "Book Thursday, actually no Friday slots are left." | "Book Friday." · the second as said: its "no" belongs to "Friday slots" |
| "… scratch that …" | drops the sentence before it |
| a long dictation | paragraph breaks where the topic turns ([tinypar](https://github.com/dkaraush/tinyasr)) |
| a short message in Slack, Teams, Discord, WhatsApp, Telegram or Signal | no full stop at the end |

Wispr Flow does this with a language model on its servers. Mochi uses local rules for the cases Flow's docs describe. Each rule has a guard, so words used as themselves stay: "a new line of credit", "a period of time", "this is actually good", "no Friday slots are left", "the first time we met". Settings → Paste exactly what I said turns all of it off.

## Your own AI model

The rules above cover the cases Flow documents. For thinking out loud, Settings → Writing → Format with my own AI model hands the finished text to a model you choose and pastes what comes back: lists, paragraphs and corrections, in the language you spoke, with your words kept.

<p align="center"><img src="docs/media/settings-ai.png" width="640" alt="Settings: Format with my own AI model, with provider buttons, Server, Model, Paste key and Test it"></p>

| Provider | Server | Model, unless you name another |
| --- | --- | --- |
| OpenAI | `api.openai.com` | `gpt-5.4-mini` |
| Anthropic | `api.anthropic.com` | `claude-haiku-5-5` |
| Gemini | `generativelanguage.googleapis.com` | `gemini-3.5-flash-lite` |
| OpenRouter | `openrouter.ai` | `openai/gpt-5.4-mini` |
| Ollama | `localhost:11434`, on your computer, no key | the one you pulled |
| Custom | any OpenAI-compatible `/chat/completions` server | the one it serves |

- **Your key.** Copy it, then press Paste key: it goes from the clipboard straight into Windows data protection (DPAPI) for your account, or the Keychain on a Mac, and Settings shows only its last four characters. `mochi ai-key` reads one from standard input.
- **What is sent.** The text of the dictation and your dictionary words, never audio, and only to the server you chose.
- **When it goes wrong.** If the model fails, takes longer than 15 s, or answers with something that is not your dictation, Mochi pastes its own version and says so. Esc cancels. Paste exactly what I said skips the model. History records which model formatted each dictation.

Our demos use a custom server, [IFM](https://docs.ifm.ai/): Server `https://api.ifm.ai/v1`, Model `IFM/Jais-3-MoVA-36B-A4B`, an Arabic and English model. From this laptop it turned a spoken three-item list into a numbered list in a median of 1.2 s in English, 1.6 s in Hindi and 1.0 s in Arabic (network round trip included, [METRICS](docs/METRICS.md) L98).

## Privacy

- **During setup:** the language packs you pick download from Hugging Face, from one fixed commit, and each must match its SHA-256 before Mochi unpacks it. Nothing is uploaded.
- **Checked when Mochi is built:** the code that runs the window, the talk key, the microphone, transcription and paste has no network access in its Blood effect rows, so a network call there does not compile. The engine has no dependencies and links no network library. [scripts/check-offline.sh](scripts/check-offline.sh) checks both on every change in CI. Only the download commands (`mochi fetch`, `mochi helpers`, and `mochi update` when you check for updates) can use the network, plus `mochi polish` when you turn on AI formatting.
- **AI formatting, if you turn it on:** `mochi polish` sends the text to your server through the system's `curl` (part of Windows 10 and later, and of macOS). The request, key included, reaches curl on its standard input, never its command line.
- **While you dictate:** the microphone is on only while Mochi is listening. While you talk, each new half second is written to Mochi's folder for the engine and deleted once it has read it; the whole clip goes the same way after you let go. A clip left behind by a crash is deleted at the next start.
- **Pasting:** the text Mochi puts on the clipboard to paste is marked so Windows clipboard history, cloud clipboard sync and Mac clipboard managers skip it, and your whole clipboard is put back afterwards: images, formatting and copied files too (on Linux one type comes back: an image, or the text).
- **The website, not the app,** counts visits with Vercel Web Analytics: no cookies, and it can't follow a visitor from one day or site to the next. It keeps totals only (pages, referring sites, countries and cities, browsers, devices).
- **Ever:** no account, no analytics, no telemetry. History, dictionary and settings are plain JSON files in Mochi's `models` folder (Settings → Privacy and data → Show in Explorer). Keep history off, for 1, 7 or 30 days, or forever; search it and delete single entries or all of it. If a file can't be read (say, after editing it by hand), Mochi keeps a copy named `*.unreadable` instead of overwriting it. Uninstalling removes the folder.

## Commands

`Mochi.exe` (or `mochi` on a Mac) is also a small CLI. The packaged Windows app is a GUI program, so run these from a source build when you want to see output in a terminal.

| Goal | Command |
| --- | --- |
| Open the app (setup on first run) | `mochi` |
| What is installed | `mochi status` |
| Every pack and language code | `mochi catalog` |
| Download a language | `mochi fetch en-ru-uk` (a pack or a code) |
| Is there a newer Mochi? | `mochi update` |
| Time a clip through the app's engine path | `mochi try fixtures/en.wav` |
| Record the microphone | `mochi record 5 clip.wav` |
| Save or remove the AI formatting key | `mochi ai-key < key.txt` · `mochi ai-key --remove` |

## Build from source

Windows: Blood 0.0.28, Clang 16 or newer, MSVC Build Tools and the Windows SDK.

```powershell
$env:PATH = "$env:LOCALAPPDATA\Programs\Blood\bin;C:\Program Files\LLVM\bin;" + $env:PATH
cd engine; blood build --release -o mochi-engine
cd ..\app; blood test; blood build --release -o mochi
.\mochi.exe
.\..\scripts\package-windows.ps1     # dist\Mochi, the portable zip, and the installer if Inno Setup is installed
```

Apple Silicon:

```sh
./scripts/mac-build.sh              # engine, app, tests
./scripts/package-macos.sh          # dist/Mochi.app and dist/Mochi-macos-arm64.dmg
```

Linux (Ubuntu 24.04):

```sh
sudo sh scripts/linux-deps.sh       # Clang 20, the ui libraries, wgpu-native v29, Blood 0.0.28
sh scripts/linux-build.sh           # engine, app, tests
sh scripts/package-linux.sh         # dist/mochi-linux-x64.tar.gz, with install.sh inside
```

Every change runs on Windows, a Mac and Linux in CI: the build and tests, the packaged download, and [scripts/e2e.py](scripts/e2e.py), which transcribes a fixture against TinyASR's own output, checks streaming, and renders every screen offscreen (the screenshots are the job's `screens-*` artifacts). No microphone, keys or display are involved, so it also runs on a desktop without touching it.

Tags `v*` build and publish every download ([release workflow](.github/workflows/release.yml)). The site in [site/](site/) deploys to GitHub Pages from `main`.

## How it works

Talk key → microphone (WASAPI on Windows, AVAudioEngine on a Mac) → 16 kHz audio → a resident `mochi-engine serve` process (Silero VAD, then the TinyASR encoder and decoder; Metal on Apple Silicon) → tinypar paragraphs → local rewrite → (only if you turned it on) your AI model, through a `mochi polish` child → paste → clipboard restored. The app and the engine are both Blood; the app keeps one engine alive and talks to it one line per request. While you talk it sends each new half second (`A OFFSET FILE.wav`), and the engine transcribes every stretch of speech that has ended at a pause. On release the whole clip follows (`F FILE.wav`): the engine checks that it starts with the audio it already has and transcribes only the rest, so the text is the same as one pass over the clip. Details: [docs/ARCHITECTURE.md](docs/ARCHITECTURE.md), [docs/RUNTIME.md](docs/RUNTIME.md).

## Docs

[Install](docs/INSTALL.md) · [Languages](docs/LANGUAGES.md) · [Metrics ledger](docs/METRICS.md) · [Architecture](docs/ARCHITECTURE.md) · [Runtime](docs/RUNTIME.md) · [Mac notes](docs/MAC.md) · [Mascot](docs/AVATAR.md) · [Demo film](film/README.md)

## Contributing

See [CONTRIBUTING.md](CONTRIBUTING.md) and [CODE_OF_CONDUCT.md](CODE_OF_CONDUCT.md). Security reports: [SECURITY.md](SECURITY.md). Every performance claim goes into [docs/METRICS.md](docs/METRICS.md) first, with the machine it was measured on.

Do not send pull requests that add malware, unexpected network calls, or committed binaries.

## Credits

- Speech models and original engine: [TinyASR](https://github.com/dkaraush/tinyasr) by dkaraush, Apache-2.0
- Starting Blood speech port, referenced and adapted: [tinyasr.blood](https://github.com/mahimairaja/tinyasr.blood) by Mahimai Raja
- Silence detection: [Silero VAD](https://github.com/snakers4/silero-vad), MIT
- Mascot format: [Open Bot Avatar](https://github.com/DominikScholz/open-bot-avatar), MIT

Full notices: [NOTICE](NOTICE). License: [Apache-2.0](LICENSE). Mochi is not affiliated with Wispr Flow.
