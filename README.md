# Mochi

Local-first dictation. Hold a shortcut, speak, release, and cleaned text lands at the cursor. Audio stays on the machine.

Mochi is an open-source Wispr Flow alternative written in [Blood](https://blood-lang.org/). Speech uses [TinyASR](https://github.com/dkaraush/tinyasr) packs. Rewrite is local: fillers, spoken punctuation, Backtrack, lists, dictionary, and snippets.

![Mochi avatar](assets/avatar/mochi.svg)

## Download

You do not need to clone this repo or install a compiler.

| Platform | File | First launch |
| --- | --- | --- |
| Windows 10/11 x64 | [mochi-windows-x64.zip](https://github.com/hatif03/mochi/releases/latest/download/mochi-windows-x64.zip) | Unzip, run `Start Mochi.bat` |
| Apple Silicon macOS 15+ | [mochi-macos-arm64.tar.gz](https://github.com/hatif03/mochi/releases/latest/download/mochi-macos-arm64.tar.gz) | Unpack, run `Start Mochi.command` |

Check the archive against [`SHA256SUMS.txt`](https://github.com/hatif03/mochi/releases/latest/download/SHA256SUMS.txt) on the same release. Builds are unsigned today. Full steps: [docs/INSTALL.md](docs/INSTALL.md).

## Use

1. Allow the microphone. On a Mac, also allow Accessibility so paste can type.
2. Add a language. English lives in the `en-ru-uk` pack. Any TinyASR code can be added later.
3. Hold **Ctrl+Win** on Windows, or **Control+Option** on a Mac.
4. Speak, then release. Esc cancels.

The home window shows the last paste, the raw transcript, literal mode, and the dictionary. Literal mode pastes the recognizer output. Undo rewrite puts the raw transcript on the clipboard.

Audio is 16 kHz mono. One language code runs per session. Auto language uses tinylid over the packs you installed.

## Demo

The home window, overlay, and setup screens use maroon `#6B1D2A` on off-white `#F6F0E8`. Screenshots from the Windows laptop used for this tree:

- [Home window](docs/media/hub.png)
- [Dictation overlay](docs/media/overlay.png)
- [Language setup](docs/media/setup.png)
- [Machine and RAM](docs/media/system-ram.png)

A short UI walkthrough of the home window, setup, and overlay on that laptop: [docs/media/demo.mp4](docs/media/demo.mp4). Machine and RAM screenshots: [docs/media/system-ram.png](docs/media/system-ram.png), [docs/media/task-manager.png](docs/media/task-manager.png).

## Privacy

- No account
- No default telemetry
- Models download only when you add a language
- History and dictionary stay in the local `models/` folder

## Languages

Setup lists every TinyASR pack in [docs/LANGUAGES.md](docs/LANGUAGES.md). Script variants stay separate (`hi` / `hi-Deva`, `zh-Hans` / `zh-Hant`). Shared helpers are Silero VAD, tinylid, and tinypar.

## Benchmarks

Every number lives in [docs/METRICS.md](docs/METRICS.md). A row without the machine spec is incomplete.

Windows measurements in this repo were taken on:

| Field | Value |
| --- | --- |
| Host | HP Laptop 14s-dy5xxx |
| OS | Windows 11 Home, 10.0.26300 |
| CPU | Intel Core i5-1235U, 10 cores / 12 threads |
| GPU | Intel Iris Xe |
| RAM | 16 GB class, 16,835,264,512 bytes reported |
| Blood | 0.0.28 |
| Clang | 23.1.7 |

Do not treat those rows as Apple Silicon results. Mac numbers belong in the ledger only after they are measured on a Mac, with that Mac's chip, RAM, and OS.

## Build from source

Windows needs Blood 0.0.28, Clang 16+, MSVC, and the Windows SDK.

```powershell
$env:PATH = "$env:LOCALAPPDATA\Programs\Blood\bin;C:\Program Files\LLVM\bin;" + $env:PATH
cd engine
blood build --release -o mochi-engine
cd ..\app
blood build --release -o mochi
.\mochi.exe
```

Apple Silicon:

```sh
./scripts/mac-build.sh
./scripts/mac-debug.sh
```

The Mac teammate path is [docs/MAC.md](docs/MAC.md). After `mac-build.sh`, the remaining work is run, permissions, and debug.

Pack a download folder:

```powershell
.\scripts\package-windows.ps1
```

```sh
./scripts/package-macos.sh
```

## Architecture

Hold-to-talk → mic → VAD → optional tinylid → TinyASR pack → local rewrite → paste with clipboard restore.

Windows uses WASAPI and a Ctrl+Win hook. Apple Silicon keeps the Metal encoder when it opens. Packs with LSTM, `lang_dec`, decoder conv2, or TDT decode on the CPU until those Metal pieces land. Details: [docs/ARCHITECTURE.md](docs/ARCHITECTURE.md), [docs/RUNTIME.md](docs/RUNTIME.md).

## Contributing

See [CONTRIBUTING.md](CONTRIBUTING.md) and [CODE_OF_CONDUCT.md](CODE_OF_CONDUCT.md). Security reports: [SECURITY.md](SECURITY.md).

Do not send pull requests that add malware, unexpected network calls, or committed binaries.

## Credits

- Speech models and original engine: [TinyASR](https://github.com/dkaraush/tinyasr) by dkaraush, Apache-2.0
- Starting Blood speech port, referenced and adapted: [tinyasr.blood](https://github.com/mahimairaja/tinyasr.blood) by Mahimai Raja
- Silence detection: [Silero VAD](https://github.com/snakers4/silero-vad), MIT
- Avatar format: [Open Bot Avatar](https://github.com/DominikScholz/open-bot-avatar), MIT

Full notices: [NOTICE](NOTICE). License: [Apache-2.0](LICENSE).

This project is not affiliated with Wispr Flow.
