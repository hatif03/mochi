# Apple Silicon

This tree already contains the Mac engine path, mic, hotkey, paste, overlay, and hub. GitHub CI builds `Mochi-macos-arm64.dmg` on Apple Silicon and every release attaches it. A teammate can install that disk image ([INSTALL.md](INSTALL.md)), or build once with `scripts/mac-build.sh`, then run and debug. Do not start from a blank Xcode project.

## What is already in the tree

- `engine/` builds `mochi-engine` with Metal when the GPU opens
- Zipformer2 packs try the Metal encoder
- Packs with LSTM, `lang_dec`, decoder conv2, or TDT duration decode on the CPU (`Rnnt.gpu_ready` is false)
- Zapformer (`arch=1`, Japanese) stays on the CPU encoder
- `app/mac_input.m`: Control+Option hold-to-talk, clipboard, Command+V, foreground app name
- `app/metal_bridge.m`: AVFoundation mic at 16 kHz mono float32
- Hub, setup, overlay, rewrite, dictionary

Metal decoder LSTM / `lang_dec` / TDT and Metal Zapformer are still open. CPU fallback is the correctness path until those ports land.

## One-time build

macOS 15+, Apple Silicon, Xcode command line tools, Blood 0.0.28.

```sh
# inspect, then install Blood if needed
curl -fsSL https://raw.githubusercontent.com/anomalyco/blood/HEAD/tools/install/install.sh
export PATH="$HOME/.blood/bin:$PATH"
blood --version

git clone https://github.com/hatif03/mochi.git
cd mochi
chmod +x scripts/mac-build.sh scripts/mac-debug.sh scripts/package-macos.sh
./scripts/mac-build.sh
```

If you only installed the disk image, skip the build. If Gatekeeper blocks a build you made, run `xattr -cr .` in that folder.

## Debug checklist

```sh
./scripts/mac-debug.sh
```

Then:

1. Allow Microphone for Terminal or Mochi
2. Allow Accessibility so paste can type Command+V
3. `cd app && ./mochi`
4. Hold Control+Option, speak, release
5. Confirm Esc cancels
6. Compare `en`, `ru`, `hi`, `zh-Hans`, `ja` fixtures to `fixtures/oracle/`
7. Run Metal vs `--cpu` on the same WAV and keep both transcripts
8. Record wall clock, peak RAM, machine model, chip, RAM size, macOS, Blood, and Clang in [METRICS.md](METRICS.md)

Do not claim a Mac speed win until those rows exist.

## Release check on a physical Mac

Nobody has run Mochi on a real Mac yet; GitHub's Mac runners are VMs. For each release, on the installed `Mochi.app` from the DMG:

1. First launch: **Open Anyway** works, onboarding appears, and the language download shows real progress.
2. Note which permission prompts appear, and when. Mochi asks for the Microphone itself. Accessibility and Input Monitoring come from macOS when the key tap starts, and onboarding has no page for them yet. Once they are allowed, everything below should work without a restart.
3. Hold **Control + Option**, talk, let go: the text lands in TextEdit, Notes, Safari, a terminal and a chat app. **Esc** cancels. The talk key plus **Space** is hands-free.
4. **Control + Command + V** pastes the last dictation again.
5. Quit and reopen: no second download, and history is kept. "Start Mochi when I log in" survives a restart.
6. Turn VoiceOver on, and note what its **Control + Option** modifier does to the talk key (see [ROADMAP.md](ROADMAP.md)).
7. From a source build, fetch the four benchmark packs and run the same bench as CI: `mkdir -p models && ./app/mochi helpers --models models && for p in en-ru-uk hi-mr-ur zh ja; do ./app/mochi fetch "$p" --models models; done && python3 scripts/bench.py --models models`. It runs every case on Metal, then with `--cpu`, and writes the machine record to `bench/results/`. Add the rows to [METRICS.md](METRICS.md).

Record the film's Mac footage on the same machine: [film/README.md](../film/README.md).

## Known Mac limits

- Event tap needs Accessibility
- Unsigned binaries need `xattr -c`
- First launch downloads helpers and a language pack into `models/`
- `en-ru-uk` uses the Metal encoder when it opens, and the CPU decoder because that pack has LSTM and `lang_dec`
