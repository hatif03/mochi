# Apple Silicon

This tree already contains the Mac engine path, mic, hotkey, paste, overlay, and hub. GitHub CI builds `mochi-macos-arm64.tar.gz` on Apple Silicon. A teammate can download that archive, or build once with `scripts/mac-build.sh`, then run and debug. Do not start from a blank Xcode project.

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

If you only downloaded a release tarball, skip the build and open `Start Mochi.command`. If Gatekeeper blocks an unsigned build, run `xattr -cr .` in that folder.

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

## Known Mac limits

- Event tap needs Accessibility
- Unsigned binaries need `xattr -c`
- First launch downloads helpers and a language pack into `models/`
- `en-ru-uk` uses the Metal encoder when it opens, and the CPU decoder because that pack has LSTM and `lang_dec`
