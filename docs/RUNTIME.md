# Runtime: Windows and Apple Silicon

Date: 2027-01-01.

The starting Blood port is optimized for Apple Silicon Metal. This development machine is Windows. Mochi has to run well on both. Shipping sources live in `engine/`.

## Current facts

### Apple Silicon (upstream)

- `tinyasr.blood` README: 10 minutes of speech in about 3 s on an M4 MacBook, model load included, silence cuts
- TinyASR Rust 4 threads: 3.9 s on the same clip
- GPU start about 0.2 s, so very short clips can be faster on TinyASR CPU
- Requires macOS 15+, Apple Silicon, Metal
- Mic: AVFoundation in `metal_bridge.m`
- Intel Macs unsupported by that project

### Windows (this laptop, measured)

- `engine/` `blood check` and `blood build --release` succeed on this laptop
- Windows FFI is `engine/win_bridge.c` (WASAPI mic) plus `app/win_input.c` (Ctrl+Win hook and paste); Metal stays Apple-only
- TinyASR Rust smoke works: English and Hindi packs load, tinylid loads
- CPU file transcribe matches TinyASR on the shared fixtures
- CPU: i5-1235U, AVX2 + AVX-VNNI, no AVX-512. TinyASR Rust can use AVX2 / AVX-VNNI on this chip
- GPU: Intel Iris Xe. Usable later; not required for v1 correctness
- Blood 0.0.28 Windows support is experimental and needs Clang, lld-link, MSVC, Windows SDK. Those are present here

### Engine limits that affect both platforms

- `--lang` selects the pack language row
- CPU encoder is the Windows path and the correctness reference (`--cpu`)
- The Blood engine keeps the encoder's matrices and the decoder embedding as int8 codes. On x86 with AVX2, the encoder's integer layers multiply as TinyASR's default x86 path does: activations rounded to int8, then AVX-VNNI or AVX2 (`engine/int8_x86.c`, L131–L135). Elsewhere, and with `MOCHI_INT8=0`, the arithmetic is f32, the values of TinyASR's exact f32 path
- Live on Windows uses the CPU encoder and decoder

## Optimal plan

### Apple Silicon

Keep the Metal path. Do not replace it with the CPU encoder. Packs that are not `gpu_ready` still use the Metal encoder when it opens, and the CPU decoder. After language-index work, re-run the 608 s style bench if a clip is available, and record it with the Mac spec. See [MAC.md](MAC.md).

Blood UI uses `ui` / `ui.app`. Mic stays AVFoundation. Paste uses Accessibility + clipboard fallback.

### Windows, in order

**W0 — link.** Add `windows: Link { c_sources: ["win_bridge.c"], ... }` to `package.blood`. First version can be a stub like `metal_stub.c` so the binary starts. Then implement WASAPI in that file (`tb_mic_*`) at 16 kHz mono float32. Done on this laptop: default input 48 kHz stereo, resampled to 16 kHz mono (METRICS L57).

**W1 — correctness.** Default `transcribe` to `--cpu` on Windows. Compare transcripts to TinyASR Rust on the same WAV. This is the gate for any speed work.

**W2 — usable speed.** TinyASR Rust on this CPU is the number to beat or match, because it already has AVX2 and AVX-VNNI INT4 kernels. Options, in order of honesty:

1. Keep Blood for app + pipeline, and measure whether Blood CPU is acceptable for dictation-length clips (a few seconds to a minute)
2. Add Blood SIMD / packed INT4 kernels if the language and `uint` package allow it
3. FFI a small C kernel for GEMM only if Blood cannot reach the TinyASR Rust baseline (done: `engine/int8_x86.c`, because Blood emits neither `vpdpbusd` nor `vpmaddubsw` on this CPU, L128–L135)

Do not ship a slow f32 Blood encoder as the Windows default without measuring it.

**W3 — threads.** i5-1235U has 2 P-cores and 8 E-cores. tinyasr skill: match threads to fast cores. Default 2 on this laptop. Measure 2 vs 4 vs 12. Record all three.

**W4 — GPU.** After CPU is correct and timed:

- Iris Xe: DirectCompute or DirectML, or Vulkan compute
- `abi` can emit HLSL headers from Blood structs
- `tinyasr.blood/kernels.metal` is the algorithm source; port kernels, then `check` against the CPU encoder
- Discrete NVIDIA/AMD later, same `Dev` interface as Metal

**W5 — app.** WASAPI capture, global hotkey, paste, overlay. Same Blood UI as Mac.

### What "optimal" means on this laptop

- Correct transcripts first
- 16 kHz mono, VAD cuts, beam 4 for quality; beam 1 as a fast option
- Threads pinned to P-cores
- One pack in RAM
- Overlay and tray stay cheap; speech work starts on hotkey, not at idle
- GPU only after `check` passes

## Device interface

Keep `GpuSys` / `tb_*` as the backend seam:

| Backend | Device | Mic |
| --- | --- | --- |
| macOS | Metal (`metal_bridge.m`) | AVFoundation |
| Linux today | stub + CPU emulator | stub |
| Windows v1 | stub or CPU, then real GPU | WASAPI |
| Tests | `Dev.open(emu: true)` CPU emulator of Metal kernels | file / stdin |

Live CLI already accepts a WAV or stdin, which is enough to test Windows before the mic exists.

## Measurement recipe

On every runtime change:

1. Same WAV, 16 kHz mono s16le
2. TinyASR Rust, threads 2 and 4
3. Blood `--cpu`
4. Blood GPU if the platform has one
5. Wall clock, peak working set, transcript diff
6. Append [METRICS.md](METRICS.md)

Until W1 exists, Windows speech numbers in this repo are TinyASR Rust smoke timings only.
