# Mochi engine

Local speech engine for Mochi. Blood Zipformer2 / Zapformer transducer over TinyASR `.tzf` packs.

Starting Blood port referenced from [tinyasr.blood](https://github.com/mahimairaja/tinyasr.blood) by Mahimai Raja. Models and the original engine are [TinyASR](https://github.com/dkaraush/tinyasr). See the repository `NOTICE`.

## Build

Blood 0.0.28 and Clang 16+.

```
cd engine
blood build --release -o mochi-engine
```

Windows uses the CPU encoder and CPU decoder. Apple Silicon opens Metal when it can. Packs with LSTM, `lang_dec`, decoder conv2, or TDT duration keep the CPU decoder. Zapformer stays on the CPU encoder. Build on a Mac with `../scripts/mac-build.sh`.

## Commands

```
mochi-engine transcribe MODEL.tzf FILE.wav --lang en [--vad silero_vad.onnx] [--cpu] [--time]
mochi-engine live MODEL.tzf --vad silero_vad.onnx --lang en [--mic | FILE.wav]
mochi-engine lid TINYLID FILE.wav --vad silero_vad.onnx [--allow en,hi]
mochi-engine para TINYPAR FILE.txt --lang en [--probs]
```

`--lang` is one TinyASR code from the pack. `--cpu` forces the CPU encoder. On Windows the CPU path is the default.

Audio is 16 kHz mono 16-bit WAV, or live 16 kHz mono float32.
