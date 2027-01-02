# Metrics ledger

Every performance, size, accuracy, or memory claim about Mochi must land here first. Label the source. Do not mix published upstream numbers with measurements from this laptop.

**Rule:** every benchmark or memory row must name the machine. Include host, OS and version, CPU or chip, RAM, GPU if the run used one, Blood version, and Clang version. Point at the machine table in this file or write the spec in the row. If a number is a target, say `target`. If it was not measured, say `unmeasured`. When the measurement is local, attach a screenshot of the machine spec and of RAM use under `docs/media/` and link it from the row.

How to add a row: date, machine, command, metric, value, source.

## This machine

| Field | Value |
| --- | --- |
| Date | 2027-01-01 |
| Host | HP Laptop 14s-dy5xxx |
| OS | Windows 10.0.26300 |
| CPU | 12th Gen Intel Core i5-1235U, 10 cores, 12 threads, 2P+8E |
| SIMD | AVX, AVX2, AVX-VNNI, FMA, SSE4.2. No AVX-512 |
| GPU | Intel Iris Xe Graphics, driver 32.0.101.5542 |
| RAM | 16,835,264,512 bytes (~15.7 GiB usable / 16 GB class) |
| Blood | 0.0.28 (#905363dd) |
| Clang | 23.1.7, x86_64-pc-windows-msvc |

## Local measurements (this laptop)

| ID | Metric | Value | How |
| --- | --- | --- | --- |
| L1 | `tinyasr.blood` `blood check` | ok | `blood check` in `tinyasr.blood/` |
| L2 | `tinyasr.blood` Windows link | fail | `blood build --release`; undefined `tb_device_open`, `tb_mic_start`, and other `tb_*` symbols |
| L3 | Smoke langs, English pack | `en, ru, uk` | `tinyasr-smoke models` |
| L4 | Smoke langs, Hindi pack | `hi, hi-Deva, mr, mr-Deva, ur` | same |
| L5 | Silence transcript, `en` and `hi` | empty string | 1 s of zeros at 16 kHz |
| L6 | Smoke wall clock, warm | 757.4 ms, 768.7 ms | two packs loaded, two silence passes, tinylid |
| L7 | Smoke wall clock, first run after cargo | 1300.1 ms | same process |
| L8 | Smoke peak working set | 154.7 MiB (162,226,176 bytes) | sampled every 5 ms; both packs live in one process |
| L9 | `en-ru-uk.tzf` on disk | 38,257,705 bytes | local file |
| L10 | `hi-mr-ur.tzf` on disk | 42,916,681 bytes | local file |
| L11 | `silero_vad.onnx` | 2,204,103 bytes | local file |
| L12 | `tinylid.bin` | 4,443,098 bytes | local file |
| L13 | `tinypar.tpar` | 809,036 bytes | local file |
| L14 | Avatar strict validation | pass, clearance 17.1 | `validate.mjs --strict assets/avatar/mochi.json` |
| L15 | `engine/` Windows `blood check` | ok | `blood check` in `engine/` |
| L16 | `mochi-engine` Windows release build | ok | `blood build --release -o mochi-engine` |
| L17 | Blood CPU beam-4 vs TinyASR oracle, `en` | match | `transcribe en-ru-uk.tzf fixtures/en.wav --lang en --cpu --beam 4` |
| L18 | Blood CPU beam-4 vs TinyASR oracle, `ru` | match | same pack, `--lang ru` |
| L19 | Blood CPU beam-4 vs TinyASR oracle, `hi` | match | `hi-mr-ur.tzf`, `--lang hi` |
| L20 | Blood CPU beam-4 vs TinyASR oracle, `hi-Deva` | match | `--lang hi-Deva` |
| L21 | Blood CPU beam-4 vs TinyASR oracle, `ur` | match | `--lang ur` |
| L22 | Blood CPU beam-4 vs TinyASR oracle, `zh-Hans` | match | `zh.tzf`, `--lang zh-Hans` |
| L23 | Blood CPU wall, `en` 5.352 s audio | 5.332 s total; load 0.641 s; encoder 3.121 s; decoder 1.565 s | `--cpu --beam 4 --time`; first process after build |
| L24 | Blood CPU wall, `ru` 5.568 s audio | 7.573 s total; load 0.766 s; encoder 4.220 s; decoder 2.583 s | same |
| L25 | Blood CPU wall, `hi` 6.984 s audio | 5.709 s total; load 0.627 s; encoder 3.093 s; decoder 1.983 s | same |
| L26 | Blood CPU wall, `hi-Deva` 6.984 s audio | 6.837 s total; load 0.561 s; encoder 3.493 s; decoder 2.780 s | same |
| L27 | Blood CPU wall, `ur` 4.128 s audio | 5.045 s total; load 0.590 s; encoder 2.433 s; decoder 2.019 s | same |
| L28 | Blood CPU wall, `zh-Hans` 4.368 s audio | 5.814 s total; load 0.763 s; encoder 2.722 s; decoder 2.325 s | same |
| L29 | `zh.tzf` on disk | 49,852,403 bytes | local file |
| L30 | Blood CPU beam-4 vs TinyASR oracle, `ja` | match | `transcribe ja.tzf fixtures/ja.wav --lang ja --cpu --beam 4` |
| L31 | Blood CPU beam-4 vs TinyASR oracle, `ja-Hira` | match | same pack, `--lang ja-Hira` |
| L32 | Blood CPU beam-4 vs TinyASR oracle, `ja-Kana` | match | same pack, `--lang ja-Kana` |
| L33 | Blood CPU wall, `ja` 5.592 s audio | 8.794 s total; load 1.165 s; encoder 5.649 s; decoder 1.973 s | `--cpu --beam 4 --time`; first process after Zapformer build |
| L34 | Blood CPU wall, `ja-Hira` 5.592 s audio | 9.462 s total; load 1.804 s; encoder 6.182 s; decoder 1.470 s | same command, later process |
| L35 | Blood CPU wall, `ja-Kana` 5.592 s audio | 5.548 s total; load 0.487 s; encoder 3.593 s; decoder 1.465 s | same command, later process |
| L36 | `ja.tzf` on disk | 43,302,166 bytes | local file |
| L37 | `ja.wav` fixture | 179,022 bytes; 5.592 s | edge-tts `ja-JP-NanamiNeural`, 16 kHz mono s16 |
| L38 | Blood tinylid vs TinyASR, `en.wav` | top-1 `en`; Blood 0.912065; TinyASR 0.9122694 | `mochi-engine lid tinylid.bin fixtures/en.wav --vad silero_vad.onnx` vs `tinyasr-smoke lid` |
| L39 | Blood tinylid vs TinyASR, `hi.wav` | top-1 `hi`; Blood 0.83916354; TinyASR 0.8365917 | same, Hindi fixture |
| L40 | Blood tinylid vs TinyASR, `ja.wav` | top-1 `ja`; Blood 0.9723856; TinyASR 0.97248995 | same, Japanese fixture |
| L41 | Blood tinylid vs TinyASR, `ru.wav` | top-1 `ru`; Blood 0.52091384; TinyASR 0.52104044 | same, Russian fixture |
| L42 | Blood tinylid vs TinyASR, `zh-Hans.wav` | top-1 `zh`; Blood 0.9751898; TinyASR 0.9752567 | same, Chinese fixture |
| L43 | Blood tinylid restrict, `hi.wav` allow `en,ru,uk` | top-1 `en`; Blood 0.0022306247; TinyASR 0.0021819135 | `--allow en,ru,uk` |
| L44 | Blood tinylid wall, `en.wav` with VAD | 2.820 s | first timed process after lid build; includes load |
| L45 | TinyASR tinylid wall, `en.wav` with VAD | 0.450 s | same clip; `tinyasr-smoke lid`; includes load |
| L46 | Blood tinypar vs TinyASR, first `para_en.txt` sentence | Blood 0.03343068 / 0.84173363 / 0.12483564; TinyASR 0.03343074 / 0.84173214 / 0.12483714 | `para tinypar.tpar fixtures/para_en.txt --lang en --probs` |
| L47 | Blood tinypar format vs TinyASR, `para_long.txt` | match; one paragraph break after the sixth sentence | `para tinypar.tpar fixtures/para_long.txt --lang en` |
| L48 | Blood tinypar wall, `para_long.txt` | 0.172 s | includes load |
| L49 | TinyASR tinypar wall, `para_long.txt` | 0.070 s | `tinyasr-smoke para`; includes load |
| L50 | Setup catalog rows | 38 packs | `app/mochi.exe catalog` |
| L51 | HTTPS download + gunzip, `vi.tzf` | 41,179,177 bytes in 4.924 s engine / 5.892 s wall | `app/mochi.exe fetch vi`; Hugging Face; header TZF7 `vi` zapformer |
| L52 | Skip fetch when pack already present, `en-ru-uk` | 30 ms; wrote 0 bytes | `app/mochi.exe fetch en-ru-uk` |
| L53 | Skip helpers when already present | 5 ms; wrote 0 bytes | `app/mochi.exe helpers` |
| L54 | `app/` Windows `blood check` + tests | ok; 9 tests passed | `blood check`, `blood test` in `app/` |
| L55 | `mochi` Windows release build | ok | `blood build --release -o mochi` in `app/` |
| L56 | Setup window lists installed vs missing packs | 14 installed codes; search `hira` shows `ja-Hira`; Use sets default; Auto toggles | `app/mochi.exe` setup window on this laptop |
| L57 | WASAPI micprobe, default input | 48 kHz, 2 channels; 32,320 samples in ~2 s; peak 9.76e-5 | `engine/mochi-engine.exe micprobe` |
| L58 | App mic record, 2 s | 32,480 samples; WAV 65,004 bytes | `app/mochi.exe record 2 models/micprobe.wav` |
| L59 | `dictate-file fixtures/en.wav` vs oracle | match; clipboard held the transcript; 7.086 s engine / 7.224 s wall | `app/mochi.exe dictate-file fixtures/en.wav` with `--vad` |
| L60 | Dictation overlay window | opened; showed Mochi, `en`, hold Ctrl+Win | `app/mochi.exe dictate` |
| L61 | `app/` rewrite tests | 15 passed | `blood test` in `app/` on this laptop |
| L62 | `dictate-file fixtures/en.wav` after rewrite P0 | rewritten text matches the English oracle as one line; raw kept the two engine lines; clipboard 14.071 s; wall 14.856 s | `app/mochi.exe dictate-file fixtures/en.wav`; machine table above; [system-ram.png](media/system-ram.png) |
| L63 | Peak RAM during L62 | `mochi.exe` 58,773,504 bytes; `mochi-engine.exe` 301,162,496 bytes | sampled every 50 ms |
| L64 | Idle hub working set | 130,744,320 bytes | `app/mochi.exe` home window, no pack loaded in-process; [task-manager.png](media/task-manager.png) |
| L65 | Idle overlay working set | 126,480,384 bytes | `app/mochi.exe dictate` |
| L66 | `mochi.exe` release size | 5,379,072 bytes | `blood build --release -o mochi` in `app/` |
| L67 | `mochi-engine.exe` release size | 1,363,456 bytes | `blood build --release -o mochi-engine` in `engine/` |
| L68 | Hub / setup / overlay UI | opened; maroon on off-white; literal toggle changed the chip | [hub.png](media/hub.png), [setup.png](media/setup.png), [overlay.png](media/overlay.png) |

Machine for L61–L68: HP Laptop 14s-dy5xxx, Windows 11 Home 10.0.26300, Intel Core i5-1235U, 16,835,264,512 bytes RAM, Intel Iris Xe, Blood 0.0.28, Clang 23.1.7. Screenshots: [media/system-ram.png](media/system-ram.png), [media/task-manager.png](media/task-manager.png).

### Resident engine, packaged app, downloads (2027-01-01, flow-ui)

Machine for L69–L91: the machine table above (HP Laptop 14s-dy5xxx, Windows 11 Home 10.0.26300, i5-1235U 10 cores / 12 threads, 16,835,264,512 bytes RAM, Iris Xe unused, Blood 0.0.28 #905363dd, Clang 23.1.7), on mains power, other apps open. Card: [media/bench-2027-01-01-i5-1235u.png](media/bench-2027-01-01-i5-1235u.png). Raw: [bench/results/](../bench/results/).

| ID | Metric | Value | How |
| --- | --- | --- | --- |
| L69 | Serve mode, scalar dot vs SIMD `dot8` (f32x8 FMA), warm clip | en 3717 → 1597 ms; ru 3414 → 1755; hi 10265 → 2765; hi-Deva 5675 → 2833; ur 3847 → 1848; zh-Hans 4320 → 2694; ja 4972 → 2901; ja-Hira 5156 → 2682; ja-Kana 5576 → 2738. All 9 match the oracle both ways | one `serve` per case, clip sent twice, second timed; scalar build vs SIMD build of `engine/` |
| L70 | `BLOOD_THREADS` sweep, `en` warm | 2: 2112 ms; 4: 2758; 6: 2128; 8: 1654; 12: 1678. Default (unset) kept | same harness |
| L71 | `scripts/bench.py`, 9 cases, 3 warm runs, median, run 1 (02:22Z) | warm 976 (en) to 1912 ms (ja-Kana); RTF 0.18–0.35; load 260–642 ms; 9/9 match | `python scripts/bench.py` |
| L72 | Same, run 2 (02:24Z), two minutes later | warm 1079 (ru) to 3283 ms (ja-Hira); RTF 0.19–0.59; 9/9 match. ja-Hira jumped 1.8 s → 3.3 s between runs: laptop noise, quote ranges | [bench/results/2027-01-01-…-i5-1235u.md](../bench/results/2027-01-01-hp-laptop-14s-dy5xxx-12th-gen-intel-r-core-tm-i5-1235u.md) |
| L73 | Engine peak working set with one pack loaded | en-ru-uk 292 MB; hi-mr-ur 319 MB; ja 302 MB; zh 359 MB | `PeakWorkingSet64` after the runs, same bench |
| L74 | App path, `mochi try fixtures/en.wav` (5.352 s audio) | cold wall 1461 ms (load 287); warm wall 1068 ms vs engine 1066 ms: about 2 ms for the pipe round trip | `app/mochi.exe try` through `engine_client` |
| L75 | Same from the packaged GUI exe, other working folder | cold 1419 ms; warm 1027 ms; cleaned text matches the oracle as one line | `dist/Mochi/Mochi.exe try` |
| L76 | Onboarding download, helpers + `en-ru-uk` (39,930,618 gz bytes) | 5.5–5.6 MB/s from Hugging Face; progress per 4 MiB range; done in about 8 s | packaged `Mochi.exe` onboarding; [onboarding-download.png](media/onboarding-download.png) |
| L77 | Helpers download from the packaged GUI exe | 3 files, 6,529,683 gz bytes, 3 s wall, progress lines on the pipe | `Mochi.exe helpers --progress --models DIR` |
| L78 | UI process working set, onboarding, engine in its own process | ~175 MB `mochi.exe`; engine child ~266 MB | Task Manager / `Get-Process` |
| L79 | `app/mochi.exe` release | 5,217,280 bytes | `blood build --release -o mochi` |
| L80 | `engine/mochi-engine.exe` release | 1,394,688 bytes | `blood build --release -o mochi-engine` |
| L81 | Packaged `Mochi.exe` (GUI subsystem + icon) | 5,243,904 bytes | `scripts/package-windows.ps1` |
| L82 | Portable zip | 3,319,048 bytes (no models) | same |
| L83 | Packaged app quits on the installer's request | app and engine gone within 1.5 s of `models/mochi-quit` | `Set-Content models/mochi-quit` |
| L84 | Disk for one language | en-ru-uk 36.5 MiB + helpers 7.1 MiB + binaries 6.3 MiB | local files |
| L85 | Idle CPU of the packaged app, 20 ms tick | 7.8% of one core with the window open, 8.9% hidden; engine 0.00% | `TotalProcessorTime` over 10 s, onboarded, engine loaded |
| L86 | Same after the adaptive tick (50 ms idle, 20 ms active) | 3.3% of one core open, 4.1% hidden | same method; see `tick_ms` in `app/app.blood` |
| L87 | Working sets at idle | app 151 MB; engine 254 MB (en-ru-uk) | `Get-Process` |
| L88 | Clip length vs time, `fixtures/en.wav` repeated with 0.15 s gaps | 5.4 s: 1259 ms (encoder 883, decoder 334); 10.9 s: 2796 (1902, 808); 21.9 s: 7024 (4885, 1937). RTF 0.24 → 0.26 → 0.32: both halves grow faster than the audio | `mochi try CLIP`, warm |
| L89 | One sentence, two Windows text-to-speech voices (`System.Speech`, 16 kHz) | Zira, 7.1 s: encoder 4007–4389 ms over 5 runs; David, 7.4 s: encoder 1659–1762 ms over 3 runs. ±1 LSB dither leaves Zira at 4007 ms, so the input has no denormals. Cause not found yet | `mochi try CLIP`, warm |
| L90 | Release to text in the app, scripted: Try page, David clip (7.7 s) | 1987 ms; engine 1979 (VAD 31, encoder 1364, decoder 523) | demo build (below), the app's own `e2e_ms` |
| L91 | Release to paste in another app, scripted: 10.6 s numbered-list clip into a RichEdit notes window | 3471 and 3475 ms; engine 3336 and 3314 ms, so the paste adds about 150 ms | same |

L90 and L91 come from a throwaway build that was never committed: the hook also accepts Ctrl+Win events tagged by a script, and the microphone poll returns a text-to-speech WAV in real time. Everything after release is the shipping code. These are not a person pressing keys and talking into a microphone, so they are not the live release-to-paste number; that still needs 10 human dictations.

### Streaming and structure (2027-01-01)

Machine for L92–L97: the machine table above (HP Laptop 14s-dy5xxx, Windows 11 Home 10.0.26300, i5-1235U 10 cores / 12 threads, 16,835,264,512 bytes RAM, Iris Xe unused: every run here is on the CPU, Blood 0.0.28 #905363dd, Clang 23.1.7), on mains power, other apps open. Card: [media/bench-2027-01-01-i5-1235u.png](media/bench-2027-01-01-i5-1235u.png). Pack `en-ru-uk`, `--lang en` unless noted. Clips: `fixtures/en.wav`, and Windows text-to-speech clips made offline by `tools/tts_clips.ps1` into `fixtures/_tts/` (not committed).

| ID | Metric | Value | How |
| --- | --- | --- | --- |
| L92 | Streamed text vs one file pass | identical in 46 of 46 runs: 15 clips × 100, 500 and 2000 ms chunks, plus `ru.wav` with `--lang ru` at 500 ms. The 15: `fixtures/en.wav`, the 7 clips from `tools/tts_clips.ps1`, and 7 copies of the fixture clips in other languages run with `--lang en`, so those 7 test equality only, not accuracy | `mochi-engine stream PACK CLIP --vad VAD --lang en --chunk N --fast` |
| L93 | Text ready after the end of the audio, fed from a file at real-time pace in 500 ms chunks: a simulation, not a live dictation | two runs each, one file pass → streamed. 87.6 s ending in silence: 29,128–30,397 → 28–36 ms (15 of 15 pieces done while the audio played, 20,165–28,471 ms of work during it). 60.3 s cut mid-word: 16,604–20,883 → 383–625 ms (11 of 12 pieces early). 13.0 s list: 2,825–4,689 → 19–30 ms (4 of 4). `fixtures/en.wav`, 5.4 s: 1,662–1,922 → 766–1,018 ms (1 of 2). 7.2 s single sentence with no pause: 1,666–2,458 → 1,324–2,077 ms (0 of 1: nothing in it ends before the audio does). Same text in every run | `mochi-engine stream PACK CLIP --vad VAD --lang en --chunk 500` |
| L94 | The serve protocol as the app drives it: `A` every 500 ms (back to back, not paced), then `F`, then `T` on the same clip | `F` equal to `T` in `text` and `para` on 4 of 4 clips. After the end: `en.wav` 1,107 vs 1,716 ms; list clip (13.0 s) 10 vs 4,330 ms; 60.3 s cut mid-word 865 vs 21,848 ms; line-command clip (7.6 s) 9 vs 2,563 ms. Out-of-step offset refused, `C` then `F` is a file pass, missing file refused | `python tools/serve_stream.py ENGINE MODELS SCRATCH CLIPS` |
| L95 | Release binaries after streaming and the rule rewrite | `engine/mochi-engine.exe` 1,425,408 bytes (L80: 1,394,688); `app/mochi.exe` 5,326,848 bytes | `blood build --release` |
| L96 | Structure rules on TinyASR's own output for the 6 structure clips | 6 of 6 as intended: two lists (ordinal, and digits with short items), line and paragraph commands, a time and a day correction, and the counting-words prose clip unchanged | `mochi try fixtures/_tts/CLIP.wav` |
| L97 | Rule properties under coverage-guided fuzzing | no invented words: 2,981 cases; no stray spaces or blank-line runs: 2,844 cases; no failures | `blood test -k "the rules" --fuzz 60s` in `app/` |

What the app itself records per dictation (`models/mochi-history.json`, `models/mochi-stats.json`): words, audio ms, engine ms split into VAD, encoder and decoder, release-to-paste ms, device. Time saved = words × 60 / 52 WPM (average typing speed, Dhakal et al., CHI 2018) − speaking time − waiting time, floored at 0. Home shows words, time saved, speaking WPM, and the median release-to-paste of the last 20 dictations.

CI runs `scripts/bench.py` on GitHub's `windows-latest` and `macos-latest` (Apple Silicon, Metal and `--cpu`) runners and writes the table to the job summary. Those are shared VMs: label them as such and never mix them into the laptop rows.

### AI formatting, a network call (2027-01-01)

Machine for L98–L99: the machine table above (HP Laptop 14s-dy5xxx, Windows 11 Home 10.0.26300, i5-1235U 10 cores / 12 threads, 16,835,264,512 bytes RAM, Blood 0.0.28 #905363dd, Clang 23.1.7), over this laptop's internet connection. L98 is mostly the provider's model and the network, not this computer: never compare it with the local rows or call it local speed.

| ID | Metric | Value | How |
| --- | --- | --- | --- |
| L98 | `mochi polish` to IFM, `IFM/Jais-3-MoVA-36B-A4B`, through the system curl: a spoken three-item list (Settings' test sentence, and the same list in Hindi and in Arabic), 5 runs each | en median 1,151 ms (826–1,525); hi 1,628 (1,019–2,628); ar 1,045 (849–2,477). 15 of 15 came back as the numbered list with the speaker's words. Earlier, through `mochi try` on three structure clips: 982, 819 and 3,622 ms, the last one (prose that is not a list) returned unchanged | `python tools/polish_bench.py app/mochi.exe MODELS 5` |
| L99 | App binary with AI formatting | `app/mochi.exe` 5,458,944 bytes (L95: 5,326,848) | `blood build --release` |

### Faster engine, same output (2027-01-01, decoder-speed)

Machine for L100–L104: the machine table above (HP Laptop 14s-dy5xxx, Windows 11 Home 10.0.26300, i5-1235U 10 cores / 12 threads, 16,835,264,512 bytes RAM, Iris Xe unused: every run is on the CPU, Blood 0.0.28 #905363dd, Clang 23.1.7), on mains power, other apps open. Old engine: `main` at 13f78da (v0.3.0). New engine: branch `decoder-speed`. Command: `mochi-engine transcribe PACK CLIP --lang L --time` (20 s pieces, beam 4, no VAD). Clips: `fixtures/`, `fixtures/_tts/` (made by `tools/tts_clips.ps1`), and `fixtures/en.wav` repeated 4 times with 0.15 s gaps (22.0 s).

| ID | Metric | Value | How |
| --- | --- | --- | --- |
| L100 | Output, old vs new engine | byte-identical in 60 of 60: 30 cases, each as `--tokens` and through the `--vad` path (text with paragraphs). The cases: 8 English clips from 5.4 s to 87.6 s, `ru`, `hi`, `hi-Deva`, `ur`, `zh-Hans`, `ja`, `ja-Hira`, `ja-Kana`, and 14 FLEURS `ar_eg` dev clips with the Arabic pack | both engines on every case, outputs compared byte for byte |
| L101 | Encoder, decoder and total, old → new: median of 5 rounds, the two engines' order swapped every round | `en`, 5.4 s: encoder 1446 → 802 ms, decoder 535 → 248, total 2552 → 1770 (−31%). `en`, 22.0 s: 6023 → 3382, 2189 → 984, 8525 → 4978 (−42%). `en`, 60.3 s: 15084 → 8936, 6358 → 2816, 22323 → 12861 (−42%). `hi-Deva`, 7.0 s: 1605 → 897, 1025 → 638, 3197 → 2087 (−35%). `ja`, 5.6 s: 2016 → 1075, 597 → 544, 3237 → 2171 (−33%). Totals include loading the pack (about 0.5 s). Same text in every run. An earlier run, before the change in L104, gave totals of −37%, −41%, −54%, −36% and −13%: on this laptop the same comparison moves by up to 12 points from run to run | `python dec_time2.py OLD NEW 5` |
| L102 | Engine peak working set, old → new | 22.0 s: 327.3 → 328.4 MB; 60.3 s: 338.4 → 342.4 MB; `ja`, 5.6 s: 302.2 → 302.2 MB | `PeakWorkingSet64`, sampled every 50 ms |
| L103 | Release engine binary | 1,436,672 bytes (L95: 1,425,408) | `blood build --release` |
| L104 | The Zapformer's three front-end convolutions moved onto the SIMD `conv3`: the branch's previous commit → its last, median of 11 rounds | `ja`, 5.6 s: encoder 1440 → 1086 ms (−25%), total 2647 → 2203 (−17%). `en`, 5.4 s, whose code did not change: encoder 799 → 790 (−1%) | `python dec_time2.py OLD NEW 11 0,4` |

What changed (see W5 and W6 for the profile behind it): the CPU encoder's serial loops (attention weighted sums, the conv module, activations, the front end's ConvNeXt and output linear, and the Zapformer's attention) now run in row blocks on all cores, and the front-end convolutions of both encoders (three in the Zipformer, three in the Zapformer) compute 8 output channels per SIMD register. The TDT beam search runs each prediction-network step once per token history instead of once per hypothesis. Every value is computed with the same operations in the same order as before, which is why L100 is byte-identical. Encoder plus decoder time over audio length is now 0.18 to 0.20 for English on this laptop, depending on the run, and no longer grows with length (L88, warm through `mochi try`: 0.24–0.32, growing).

### The demo film's dictations, a simulation (2027-01-02)

Machine for L105–L107: the machine table above (HP Laptop 14s-dy5xxx, Windows 11 Home 10.0.26300, i5-1235U 10 cores / 12 threads, 16,835,264,512 bytes RAM), CPU only, with the packs `en-ru-uk`, `hi-mr-ur` and `ar`. The clips are the film's three dictation recordings (the maintainer's English and Hindi, and a FLEURS Arabic recording), fed from files: no microphone, no key press and no paste, so these simulate a live dictation and are not one. Label every use of these rows as a simulation. They are the waits the film plays ([film/VOICEOVER.md](../film/VOICEOVER.md)); they were run on the first-pass cleaned clips, and the second pass, which the film plays, has the same lengths and gives the same text.

| ID | Metric | Value | How |
| --- | --- | --- | --- |
| L105 | Text ready after the clip ends, fed at real-time pace in 500 ms chunks as the app streams a held key, 3 runs each | English 13.85 s: 2,182, 2,231, 2,696 ms. Hindi 14.03 s: 2,857, 3,023, 3,073 ms. Arabic 5.38 s: 968, 1,047, 1,061 ms. In every run the clip was one piece, decoded after it ended (0 of 1 early); the streamed text equalled the file pass's | `mochi-engine stream PACK CLIP --chunk 500` |
| L106 | The AI formatting call inside `mochi try CLIP` (engine, rewrite, then IFM `IFM/Jais-3-MoVA-36B-A4B` over the network), 7 runs each | English 1,062–2,927 ms, median 1,373. Hindi 3,106–6,165, median 4,049. Arabic 950–1,326, median 1,058. The network and the provider, not this laptop (as L98) | `mochi try CLIP` |
| L107 | The wait the film shows after letting go: L105's median plus L106's median run. The rewrite and the paste are not timed and not added, so this is not a release-to-paste time | English 3.604 s; Hindi 7.072 s; Arabic 2.105 s | sum of the two |

### Int8 weights in memory, tiled matmuls, a parallel joiner (2027-01-02, engine-memory-speed)

Machine for L108–L113: the machine table above (HP Laptop 14s-dy5xxx, Windows 11 Home 10.0.26300, i5-1235U 10 cores / 12 threads, 16,835,264,512 bytes RAM, Iris Xe unused: every run is on the CPU, Blood 0.0.28 #905363dd, Clang 23.1.7), on mains power (Balanced plan), other apps open. Old engine: `main` at 0f8d3bb. New engine: branch `engine-memory-speed`. Clips as in L100–L104.

| ID | Metric | Value | How |
| --- | --- | --- | --- |
| L108 | Output, old vs new engine | byte-identical in 56 of 56: 28 cases, each as `--tokens` and through the `--vad` path (text with paragraphs). 18 on the L100 packs: 10 English clips from 5.4 s to 87.6 s (`fixtures/en.wav`, `en.wav` 4 times at 22.0 s, and the 8 clips of `tools/tts_clips.ps1`), `ru`, `hi`, `hi-Deva`, `ur`, `zh-Hans`, `ja`, `ja-Hira`, `ja-Kana`. 10 on five more packs: `ar` on three Arabic recordings (kept out of the repo), `en-es-it-pt` with `en` and `es`, `en-km` with `en` and `km`, `fr-de` with `fr` and `de`, `vi` with `vi`. Apart from `ar` and `en` these run English clips, so they test equality only; with `fr` both engines print nothing. Repeated on the branch's last commit (V13): 56 of 56 again | both engines on every case, outputs compared byte for byte |
| L109 | Streaming and the serve protocol, new engine | `stream --chunk 500 --fast`: streamed text equal to the file pass, and to the old engine's, on 5 of 5 clips (`long-cut`, `list-ordinal`, `ja`, `zh-Hans`, `hi`). `scripts/e2e.py`: `F` equal to `T` in `text` and `para`, the error paths answer, every screen drawn offscreen, the transcript matches TinyASR | `mochi-engine stream PACK CLIP --chunk 500 --fast`; `python scripts/e2e.py app/mochi.exe engine/mochi-engine.exe models OUT` |
| L110 | Engine memory through `serve` after one clip twice, old → new: peak, resident and private working set, and load time | en-ru-uk, `en.wav`: peak 306.3 → 122.6 MB, resident 275.2 → 115.5, private 285.4 → 125.7, load 394 → 162 ms. en-ru-uk, 87.6 s clip: 329.0 → 173.3, 286.8 → 131.1, 297.9 → 143.4. hi-mr-ur, `hi.wav`: 334.2 → 156.8, 294.4 → 125.4, 306.0 → 136.0. ja: 316.9 → 147.1, 285.5 → 120.8, 296.7 → 130.9. zh, `zh-Hans.wav`: 376.1 → 162.6, 326.9 → 145.5, 337.7 → 156.1, load 579 → 219 ms. Same text in every case | `PeakWorkingSet64`, `WorkingSet64`, `PrivateMemorySize64` of the engine process |
| L111 | Encoder, decoder and total, old → new: median of 7 rounds, the two engines' order swapped every round | `en`, 5.4 s: encoder 607 → 301 ms, decoder 188 → 109, total 1187 → 507 (−57%). `en`, 22.0 s: 2456 → 1901, 682 → 600, 3519 → 2673 (−24%). `en`, 60.3 s: 7077 → 5651, 2131 → 1757, 9575 → 7689 (−20%). `hi-Deva`, 7.0 s: 770 → 587, 517 → 311, 1727 → 1089 (−37%). `zh-Hans`, 4.4 s: 537 → 320, 565 → 215, 1595 → 750 (−53%). `ja`, 5.6 s: 781 → 675, 384 → 161, 1589 → 1029 (−35%). The fastest of the 7 rounds gives totals of −44%, −26%, −18%, −37%, −54% and −40%. Totals include loading the pack (L110). Same text in every run. Earlier runs during the work gave the encoder alone −28% for `en` and `ja` and −31% for `zh`: as L101 says, the same comparison moves by several points from run to run on this laptop. Measured one commit before the branch's last (V13), which made no measurable difference here: 7 rounds, medians within ±7% and minimums within ±6%, both ways | `mochi-engine transcribe PACK CLIP --lang L --time` |
| L112 | `scripts/bench.py` on both engines: old, new, old, new, then new once more with the Blood and Clang versions recorded (the raw file). Warm median of 3; ranges over the runs | en 665–961 → 378–771 ms; ru 892–941 → 427–794; hi 1303–1340 → 569–1041; hi-Deva 1345–1501 → 870–1165; ur 917–1022 → 535–689; zh-Hans 1321–1326 → 597–871; ja 1491–1610 → 886–1236; ja-Hira 1558–1623 → 899–2347 (one slow run); ja-Kana 1523–1699 → 940–1150. Decoder: zh-Hans 686–787 → 216–298 ms, ja 509–511 → 157–207. Engine peak: en-ru-uk 292, hi-mr-ur 319, zh 359, ja 302 MB (the L73 values again) → 117–129, 139–152, 156–157, 140–141 MB. Load 282–787 → 96–269 ms. Oracle: 9 of 9 in every run. The last run, made alone after the others, was the fastest (`en` 378 ms against 588 and 771): the same engine moves by up to 2× between runs minutes apart on this laptop, so the alternating rounds of L111 are the comparison to quote | `python scripts/bench.py --models models`; raw: [bench/results/](../bench/results/) |
| L113 | Release engine binary | 1,463,808 bytes (L103: 1,436,672) | `blood build --release` |

What changed: the encoder's layer matrices stay in memory as int8 codes with one f32 scale per 64 weights, a quarter of their f32 size, and so does the decoder's token embedding, with one scale per row. The pack reader leaves integer tensors as codes until the loader takes them, so a load never holds the file and the widened weights at once. A matmul runs in tiles of up to 64 rows by a share of the outputs, and each core takes the next tile when it is free (the downsampled stacks have few rows and wide weights, and the laptop mixes fast and slow cores); a tile turns its weight rows back into f32 once and computes two outputs per pass over its inputs (`dot8x2`, bit for bit two `dot8`s). The TDT joiner scores every kept hypothesis in one pass over its weights, with the vocabulary split over all cores. Every value is the same f32 computed in the same order, which is why L108 is byte-identical. The engine's own tests now run in CI.

### Spoken corrections: cue words in a row, and Hindi (2027-01-02, fix-correction-cues)

Machine for L114–L115: the machine table above (HP Laptop 14s-dy5xxx, Windows 11 Home 10.0.26300, i5-1235U 10 cores / 12 threads, 16,835,264,512 bytes RAM, CPU only), Blood 0.0.28 #905363dd, Clang 23.1.7. Old app: `app/mochi.exe` built from `main`, whose rules last changed in ef61ace. New app: branch `fix-correction-cues`. Both run the engine from `main` (4a0088c) on a models folder of their own (`MOCHI_MODELS`), with AI formatting off. Clips in `fixtures/_tts/` (not committed): the English ones from `tools/tts_clips.ps1` (Windows' offline voice), the Hindi ones from `python tools/make_fixtures.py --rules` (edge-tts, hi-IN-SwaraNeural). Synthetic voices, so these check behaviour, not accuracy.

| ID | Metric | Value | How |
| --- | --- | --- | --- |
| L114 | Spoken corrections on TinyASR's own output, old → new | as intended in 4 of 11 → 11 of 11. English, cue words in a row (TinyASR wrote "Thursday. Actually, no, Friday.", "two, no wait, actually three seats", "at 2, sorry, no, three", "Monday. Wait, no, Tuesday."): the old rules kept the first value in all 4, the new ones keep the second. Hindi with "नहीं" (a day with "को", a time with "बजे", and a correction before the verb, "गुरुवार को नहीं शुक्रवार को रखते हैं"): old 0 of 3, new 3 of 3. Both right on the other 4: the single-cue English clips of L96 ("at 2, actually 3", "Tuesday. No, Wednesday.") and two Hindi sentences where "नहीं" means "not" ("मंगलवार को नहीं आ सकता", "2 बजे नहीं आऊँगा, 3 बजे आऊँगा"), which stay as said | `mochi try fixtures/_tts/CLIP.wav` |
| L115 | Rule properties under coverage-guided fuzzing, with Hindi words, "sorry," and "one" added to the trigger words | no invented words: 1,915 cases; no stray spaces or blank-line runs: 2,822 cases; no failures. Also 3,000 seeded cases each, no failures | `blood test rewrite.blood -k "the rules" --fuzz 60s`, then `--seeds 3000`, in `app/` |

What changed: cue words in a row count as one cue, in any order ("actually no", "no wait, actually", "sorry, no, I mean"); before, only "no" followed by "wait", "sorry" or "actually" did. "no one" after a value stays ("I counted 2, no one else did"). In Hindi, "नहीं", "मतलब", "सॉरी" and "बल्कि" are cues, a day or time keeps the word that goes with it ("मंगलवार को", "3 बजे"), "X नहीं Y" is a correction wherever Y closes, and a correction after the verb replaces the last value of its kind in that sentence. "नहीं" before a verb or before "तो" is not followed by a value, so it stays.

### Pinned, checked downloads (2027-01-02, pin-model-downloads)

Machine for L116–L117: the machine table above (HP Laptop 14s-dy5xxx, Windows 11 Home 10.0.26300, i5-1235U 10 cores / 12 threads, 16,835,264,512 bytes RAM), Blood 0.0.28 #905363dd, Clang 23.1.7, over the laptop's own network connection. Downloads come from Hugging Face `TelegramMessenger/TinyASR` at cff162d1ec1a8cd3bd18ad1ac893c5718f9a4f98, whose packs and shared files are the ones last changed on 2026-12-17 (the tree API's `lastCommit`), the same bytes `resolve/main` served before.

| ID | Metric | Value | How |
| --- | --- | --- | --- |
| L116 | SHA-256 of a pack in memory, `std.crypto.sha256` (pure Blood) | `hi-mr-ur.tzf`, 42,916,681 bytes: 30 and 33 ms, the same digest as Python's `hashlib` (50 ms). A `.tzf.gz` is about 75% of that size | a Blood script, `blood run --release` |
| L117 | Downloads through the check, into an empty folder | helpers, 7,456,237 bytes unpacked: 2,011 and 2,019 ms. `en-ru-uk`, 38,257,705 bytes: 4,940 ms. `hi-mr-ur`, 42,916,681 bytes: 4,356 ms. All 5 files byte-identical to the copies `main` downloaded from `resolve/main`. With tinypar's expected hash changed in one digit: "tinypar.tpar.gz is not the file Mochi expects (its SHA-256 differs), so it was not saved", nothing written for it, exit 1 | `mochi helpers --models DIR`, `mochi fetch PACK --models DIR` |

### The whole clipboard around a paste (2027-01-02, keep-clipboard)

Machine for L118: the machine table above (HP Laptop 14s-dy5xxx, Windows 11 Home 10.0.26300, i5-1235U 10 cores / 12 threads, 16,835,264,512 bytes RAM), Clang 23.1.7 at `-O1`. The check runs on a window station of its own, which has its own clipboard: the user's clipboard sequence number was the same before and after every run, so it was neither read nor written.

| ID | Metric | Value | How |
| --- | --- | --- | --- |
| L118 | Clipboard save and restore around a paste, Windows | 22 of 22 checks in each of 4 runs: text, HTML, an app's own binary format, a DIB image, copied files (`CF_HDROP`) and an enhanced metafile come back byte for byte, Windows still offers the image as a bitmap, the restore stays out of clipboard history, "forget" leaves a newer copy alone, an empty clipboard comes back empty. A 3840×2160 screenshot (33,177,640 bytes, kept as 2 formats): save 47.4–50.8 ms, restore 18.3–22.0 ms | `scripts/clip_check_win.c` |

### Release to text, replayed through the app (2027-01-02, measure-release)

Machine for L119–L120: the machine table above (HP Laptop 14s-dy5xxx, Windows 11 Home 10.0.26300, i5-1235U 10 cores / 12 threads, 16,835,264,512 bytes RAM, Iris Xe unused: every run is on the CPU, Blood 0.0.28 #905363dd, Clang 23.1.7), on mains power (Balanced plan), other apps open, nothing else measured at the same time. App: branch `measure-release`; engine: `main` at 4a0088c. English clips on `en-ru-uk`, `hi.wav` on `hi-mr-ur`. `mochi replay CLIP` feeds a file through the app's own engine client at the pace it was spoken: the recording grows one 20 ms tick at a time, each new half second goes to the engine as it does while the key is held, and the clip's end stands for the release. No microphone, no key and no paste: these rows are a simulation, so label every use of them as one.

| ID | Metric | Value | How |
| --- | --- | --- | --- |
| L119 | Release to text ready, 3 rounds: each clip's length, the pieces the engine finished while the key was held, then the 3 times | `fixtures/en.wav`, 5.4 s, 2 pieces early: 42, 43, 126 ms. `correction-time`, 3.5 s, none early: 261, 268, 268. `lines`, 7.6 s, 2 early: 149, 166, 168. `list-ordinal`, 13.0 s, 4 early: 129, 150, 317. `long-cut`, 60.3 s, 11 early: 147, 170, 191. `hi.wav`, 7.0 s with no pause in it, none early: 565, 572, 607. Each clip gave the same text in every round | `mochi replay CLIP`; the clips of `tools/tts_clips.ps1` and `fixtures/` |
| L120 | Where L119's time goes | Writing the whole recording: 1.5–8.5 ms (the app's own count starts after it). The rules (lists, corrections, paragraphs): 0.08–0.30 ms. Waiting for the engine: the rest, 93.0–99.7% of each total. When the last piece was still open at the release, the engine's work on the release request was 138–586 ms, 61.5–73.6% of it in the encoder (`hi.wav`: encoder 386–403 ms, decoder 155–173), and the wait added 3–38 ms to that. When the last piece had closed during the hold (`en.wav`, `list-ordinal`), that request took 11–14 ms, and the wait, 40–308 ms, was mostly the last piece's decode, still running | same |

What the replay leaves out. It starts at the clip's end; the app notices a release at its next tick, up to 20 ms later, and stops the microphone before it writes the recording, which is not timed here. After the text is ready, the paste (`ms_paste` in `app/win_input.c` and `app/mac_input.m`) waits until no modifier key is held, then holds Ctrl+V (Shift+Insert in VS Code, Cursor and Windsurf) down for 50 ms and sleeps 50 ms after it: 100 ms of fixed waiting on Windows and macOS, 80 ms on Linux with uinput. The app's release-to-paste number includes that wait; L91's scripted paste added about 150 ms in all. How long the target app takes to paste is not timed: that needs real key presses.

What it says about a Windows GPU path. After a release, the model is nearly all of the wait on this laptop, and its length depends on how much speech is left in the last piece: tens of milliseconds when the speaker paused near the end, the whole utterance when they did not (`hi.wav` here; L105, on the engine before PR #19: 2.2–2.7 s for 13.85 s of unbroken English). A GPU encoder would shorten the encoder's share of that last piece, 61.5–73.6%, on PCs that have a usable GPU, with the decoder left on the CPU as on the Mac (V12). Closing long unbroken pieces while the key is still held (ROADMAP item 1) would shorten all of it, on every PC.

### TinyASR, a ternary copy of its pack, and Mochi on the same clips (2027-01-02, measure-release)

Machine for L121–L125: as L119, plus Rust 1.92.0 for the two Rust runs, with other apps open (they used 15–58% of the CPU just before L123 ran); compare engines within a row only. Pack: TinyASR's `en-es-it-pt` (int4 `.tzf`) and `en-es-it-pt-phoenix2-g128.pqta` from eightb/tinyasr-spqt-pq (Hugging Face commit 6624a20c; both files' SHA-256 checked), which turns TinyASR's weights into ternary codes. Both Rust runs use that repo's `tinyasr-pq-bench` on upstream TinyASR c2e03f2, built with `cargo build --release` (TinyASR picks AVX2 and AVX-VNNI at run time), beam 4: `transcribe` for the `.tzf`, `pqta-eval` for the `.pqta`. Mochi: `main`'s engine at 4a0088c on the same `.tzf`. Clips: `fixtures/en.wav` and the 12 English clips of `tools/tts_clips.ps1`, 213.8 s in all, 12 of them with a reference text (367 words; `long-cut` is cut mid-word). The word error rate counts number words and digits as the same ("two" = "2", "twenty-twenty-three" = "2023"), and "newline" as "new line".

| ID | Metric | Value | How |
| --- | --- | --- | --- |
| L121 | Word error rate, 12 clips | TinyASR 0.54% (2 of 367 words), Mochi 0.54% (2), the ternary pack 0.82% (3). Mochi and TinyASR give the same words on 13 of 13 clips, and the same text, punctuation and number style included, on 7 (Mochi wrote "twenty-twenty-three" for "2023" and "Newline" for "New Line", and left out two commas). Each engine gave the same text in all 3 rounds | as above |
| L122 | Decoding all 13 clips (VAD, encoder and decoder, not the load), 3 rounds, the order rotated each round | TinyASR, 4 threads: 4.58, 6.26, 6.70 s; 12 threads: 5.08, 6.23, 7.01. Ternary pack, 4 threads: 6.60, 9.25, 10.89; 12 threads: 8.57, 9.36, 9.66. Mochi, a process per clip: 21.55, 21.68, 24.46 | `tinyasr-pq-bench transcribe` and `pqta-eval`; `mochi-engine transcribe PACK CLIP --lang en --vad VAD --time`, total minus load |
| L123 | TinyASR (12 threads) against Mochi's engine as the app runs it (`serve`, loaded once, a `T` request per clip), 4 pairs, the first in each pair alternating, 15 s apart | TinyASR 10.42, 11.36, 11.80, 8.75 s; Mochi 25.63, 25.78, 26.88, 27.75: 2.3–3.2× TinyASR's time in each pair. Mochi's encoder was 77.0–77.8% of its time | both, one after the other |
| L124 | Load, memory and size | Start and load: TinyASR 208–333 ms; ternary pack 760–1,736 ms (86–116 ms to parse, 419–528 ms to turn the ternary codes into an f32 pack, then the load); Mochi 154–176 ms per process, 91 ms inside `serve`. Peak working set: TinyASR 96–115 MB; ternary pack 664–681 MB (the f32 pack it builds); Mochi 165 MB (on the 87.6 s clip). Download: ternary 33,266,573 bytes gzipped, TinyASR 32,201,841 (+3.3%); unpacked 35,084,664 against 36,923,569 (−5.0%). The harness also reads TinyASR's pack, for its header and token table | `PeakWorkingSetSize`; the files |
| L125 | Speech detection over one 689.9 s stream: the 13 clips with 34 s of quiet noise before each and after the last (69.0% silence), built as `tinyasr-pq-bench vad-compare` builds it, 3 rounds | Silero in Mochi's engine: 698–737 ms. Silero in TinyASR: 738–764 ms (2,441 in the first round). The ternary repo's integer pre-gate (PQ-VAD): 300–304 ms (527 in the first round). With that gate in front, decoding the stream took 1.08–1.20× less time, for the same 522 words | `vad-compare PACK VAD en 4 4 LIST 34`; `mochi-engine vadcheck VAD STREAM.wav REF` (the time of `Vad.probs`) |

What this means. The ternary pack is not smaller to download than TinyASR's int4 pack. On these clips it recognizes about as well: one more error in 367 words; its own card reports 6.83% against 5.27% for English, over 658 LibriSpeech clips. It decodes in about 1.5× TinyASR's time, because its runtime turns the codes back into f32 weights. Its integer gate is 2.4× faster than Silero, but Silero costs about 1 ms per second of audio here, and in Mochi it runs while the key is held, so it is not where the wait after a release goes (L120). The row that matters for Mochi is L123: TinyASR's engine decodes the same pack in 31–43% of Mochi's time. TinyASR multiplies int8 activations by int4 or int8 codes with AVX2 and AVX-VNNI; Mochi turns its int8 codes back into f32 and multiplies f32s (L108). Blood's `std.simd.u8x32.usdot` has the right shape, but it uses `vpdpbusd` only when AVX-512 VNNI is enabled, and Blood builds for x86-64-v3 by default, so a build that runs on any AVX2 PC cannot use this laptop's AVX-VNNI.

### A bare "no" before a noun (2027-01-02, fix-no-determiner)

Machine for L126: as L114. Old app: `main` at 44fa421 (PR #20 merged). New app: branch `fix-no-determiner`. Same engine, models folder and AI formatting off as L114.

| ID | Metric | Value | How |
| --- | --- | --- | --- |
| L126 | Jace's pair ("Book Thursday, actually no, Friday." and "Book Thursday, actually no Friday slots are left.") and the 11 clips of L114, on TinyASR's own output, old → new | as intended in 13 of 13 → 13 of 13. TinyASR wrote "Book Thursday: Actually No, Friday." (both: "Book Friday.") and "Book Thursday. Actually, no Friday slots are left." (both keep it, because TinyASR ended the sentence after "Thursday"). Written with the comma, as Jace wrote it, the old rules gave "Book Friday slots are left."; the new ones keep the sentence, and a test now says so. Rule properties: 3,000 seeded cases each, then 2,501 and 1,709 fuzzed cases, no failures | `mochi try fixtures/_tts/CLIP.wav`; `blood test rewrite.blood`, with `-k "the rules" --seeds 3000` and `--fuzz 60s` |

What changed: a "no" with no mark after it, right before the new value, reads as "no Friday slots" when the sentence goes on for two or more words past the value, so it is not a correction. One word more still corrects ("3, no 4 seats." gives "4 seats.").

### Updates from GitHub (2027-01-02, self-update)

Machine for L127: as L114 (HP Laptop 14s-dy5xxx, Windows 11 Home 10.0.26300, i5-1235U, 16 GB RAM), Blood 0.0.28 (#905363dd), Clang 23.1.7, over this laptop's home connection; network times depend on it. App: branch `self-update`, `mochi.exe` built with `blood build --release`, a scratch models folder.

| ID | Metric | Value | How |
| --- | --- | --- | --- |
| L127 | The update check and the checked download, against the live v0.3.0 release, 3 rounds | `mochi update --progress`: 586, 225 and 258 ms, answering `latest 0.3.0`. `mochi update get --progress`, which asks again and then downloads `Mochi-Setup-x64.exe` (4,674,138 bytes, two 4 MB ranges): 1,219, 990 and 961 ms, then `ready PATH`. The saved file's SHA-256 is `0ea40dc0…`, the digest GitHub lists for it. | Git Bash, each command timed with `date +%s%N` around it; the file deleted between rounds. The installer was not run: on this laptop it would install over the maintainer's own copy. The release workflow runs it on a Windows VM. |

### An integer matmul in plain Blood (2027-01-02, engine-int8-plan)

Machine for L128: as L114 (HP Laptop 14s-dy5xxx, Windows 11 Home 10.0.26300, i5-1235U, 16 GB RAM), Blood 0.0.28 (#905363dd), Clang 23.1.7, one thread that Windows placed on a performance or an efficiency core, with other apps open.

| ID | Metric | Value | How |
| --- | --- | --- | --- |
| L128 | 64 rows × 512 outputs × 512 inputs, best of 5 × 20 each, 5 runs | The engine's f32 form: 590, 613, 744, 821, 727 µs. TinyASR's x86 integer form written with today's `std.simd` (int8 codes widened to int16, `i16x16.madd`, 8 outputs across the lanes, a scale per 64 inputs): 554, 568, 597, 751, 772 µs, so 0.80–1.06× the f32 time. Largest difference between the two outputs: 9.5e-7 (values near 1.7). | `blood run --release tools/int8_probe.blood`. Emitted IR checked for `BLOOD_CPU=alderlake` (this laptop's AVX-VNNI) and `icelake-server` (AVX-512 VNNI): `std.simd.u8x32.usdot` becomes `vpdpbusd` only for the second; for the first, and for the default x86-64-v3, it widens to int16 and uses `vpmaddwd` with shuffles. |

What this means. Without `vpdpbusd`, an integer encoder in Blood would change Mochi's output (toward TinyASR's) for no reliable speed. TinyASR's 2.3–3.2× lead on this laptop (L123) comes from multiplying the int8 codes directly, with AVX2's `vpmaddubsw` or AVX-VNNI's `vpdpbusd` (corrected by L129: AVX-VNNI alone is worth 10–27% of TinyASR's decode). Blood needs two things for Mochi to use it: `usdot` lowered to the VEX `vpdpbusd` when the CPU has AVX-VNNI, and per-function target features with a run-time CPU check, so the one x86-64-v3 download can pick the fast kernel where it exists.

### What AVX-VNNI is worth, and where Blood stands (2027-01-02, vnni-analysis)

Machine for L129–L130: as L114 (HP Laptop 14s-dy5xxx, Windows 11 Home 10.0.26300, i5-1235U with AVX2 and AVX-VNNI but no AVX-512, 16 GB RAM, CPU only), Blood 0.0.28 (#905363dd), Clang 23.1.7, Rust 1.92.0 for TinyASR, with other apps open (they used 36% of the CPU just after L129's 4-thread rounds). In L130, CPU 2 is one of the two performance cores and CPU 6 one of the eight efficiency cores: pinned there, each kernel ran 1.5–3.9× slower.

| ID | Metric | Value | How |
| --- | --- | --- | --- |
| L129 | TinyASR on L122's 13 clips, the same binary with its AVX-VNNI kernel and with its AVX2 kernel (`vpmaddubsw` and `vpmaddwd`), alternating, 4 rounds each, beam 4 | 4 threads: AVX-VNNI 4,994, 6,658, 8,881, 8,898 ms; AVX2 9,299, 9,840, 9,893, 12,743 ms; 1.27× in the medians, 1.11–1.86× within each pair. 1 thread: AVX-VNNI 8,702, 8,761, 10,274 and 29,139 (that run was disturbed); AVX2 9,685, 10,233, 10,632, 11,204; 1.10× in the medians, 0.94–1.21× within the three other pairs. The same text in all 16 runs | `tinyasr-pq-bench transcribe PACK VAD en 4 THREADS CLIP...`, the second kernel with `TINYASR_INT_X86=avx2`; decode time summed over the clips |
| L130 | One product the size of L128's, 64 rows × 512 outputs × 512 inputs, one thread pinned to a CPU, 3 rounds alternating C and Blood | CPU 2: Blood f32 566, 579, 713 µs; Blood int16 (`i16x16.madd`) 547, 556, 562; C with AVX-VNNI (`vpdpbusd`) 101–111; C with AVX2 (`vpmaddubsw`) 193–213; C f32 FMA 474–523. CPU 6: Blood f32 1,075–1,079; Blood int16 1,239–1,259; C AVX-VNNI 394–395 (one run 485); C AVX2 698–716 (one 893); C f32 977–982 (one 1,895). Both C integer kernels give the same bits as a scalar version of their arithmetic; against the product of the f32 activations, the largest difference is 0.223 | `clang -O2 -mavx2 -mfma -ffp-contract=off tools/vnni_probe.c`, then `vnni_probe 3 CPU` (best of 5 × 20 calls, 3 runs); `tools/int8_probe.blood` built with `blood build --release` as a package of its own, its process pinned to the same CPU |

What this means. With a byte multiply, the encoder's product takes a fifth to a seventh of the engine's f32 time on a performance core (AVX-VNNI) or about a third (AVX2), and 0.37 or 0.65 of it on an efficiency core. Blood's f32 code is close to C's (566–713 against 474–523 µs), so the gap is the instructions Blood cannot emit on this CPU, not its code generation: `u8x32.usdot` uses `vpdpbusd` only with AVX-512 VNNI, still in Blood 0.0.30 and on `dev` at d44b882 (2027-01-02, `emit_lane_usdot` in `compiler/llvm/simd/lane_ops.blood`), and no `std.simd` operation becomes `vpmaddubsw`. TinyASR, which has both, spends 10–27% less time decoding with AVX-VNNI than with AVX2 (L129). Other projects report the same gap in Blood's issue tracker: anomalyco/blood#3819 asks for the AVX-VNNI form (a chess engine on the same i5-1235U model: 27% of its whole run), #3545 for `vpmaddubsw`, #270 and #8395 for per-function target features and run-time CPU checks. Blood's CONTRIBUTING.md takes no outside pull requests and ignores pasted patches, so these are for its maintainers to build.

### The x86 integer kernels in the engine (2027-01-02, engine-int8-x86)

Machine for L131–L137: as L129 (HP Laptop 14s-dy5xxx, Windows 11 Home 10.0.26300, i5-1235U with AVX2 and AVX-VNNI but no AVX-512, 16 GB RAM, CPU only), Blood 0.0.28 (#905363dd), Clang 23.1.7, Rust 1.92.0 for TinyASR, with other apps open (6–27% of the CPU in the samples taken between runs); compare within a row only. The engine is this branch's: the encoder's layers kept as integers (Zipformer2 and Zapformer) multiply on `engine/int8_x86.c`, with AVX-VNNI on this CPU, AVX2 with `MOCHI_INT8=avx2`, and the f32 products as before with `MOCHI_INT8=0`. The layers whose weights become f32 at load (the convolutional front end, the stack projections) and the decoder keep the f32 products. Packs: `en-es-it-pt` for L133 and L135 as in L121, and CI's packs for L132 and L134.

| ID | Metric | Value | How |
| --- | --- | --- | --- |
| L131 | The kernel alone, on L130's product (64 rows × 512 outputs × 512 inputs), best of 5 × 20, one thread pinned to a CPU | CPU 2: AVX-VNNI 113–116 µs with int4 codes and 112–134 with int8; AVX2 148–174 and 213–215; quantizing the 64 rows 7.5–9.3 µs (3 runs). CPU 6: AVX-VNNI 415 and 413, AVX2 472 and 720, quantizing 17.4–17.6 (1 run). L130's Blood f32 form on the same cores: 566–713 and 1,075–1,079. Every level gave level 0's bits on 7 shapes (1 × 64 × 8 to 250 × 1536 × 384, cut into tiles as the engine cuts them); groups with a NaN or an infinity quantize the same at every level; sizes that do not fit are refused. Largest difference from the product computed in double: 0.0361 of 10 (int4), 1.16 of 163 (int8) | `clang -O2 tools/int8_check.c engine/int8_x86.c -o int8_check`, then `int8_check 2` and `int8_check 6` |
| L132 | Transcripts with each product (f32, AVX2, AVX-VNNI) | CI's nine oracle cases (en and ru on `en-ru-uk`; hi, hi-Deva and ur on `hi-mr-ur`; zh-Hans on `zh`; ja, ja-Hira and ja-Kana on `ja`, a Zapformer pack): TinyASR's text on 9 of 9 with each. `fixtures/en.wav` through `transcribe --vad`: the oracle's words with each. The engine's new test passes: the panel layout holds the same rows, the scalar kernel is within 0.6% of the f32 product's peak, and every level this CPU has gives the scalar kernel's bits in the engine's parallel tiles | `mochi-engine serve PACK --vad VAD --lang CODE`, the second of two `T` requests against `fixtures/oracle`, with `MOCHI_INT8=0`, `avx2` and unset; `blood test` in `engine/` |
| L133 | L121's 13 clips (213.8 s) through `serve` as the app runs it (loaded once, a warm-up clip, then a request per clip), 4 rounds rotating f32, AVX2, AVX-VNNI and TinyASR (12 threads), 10 s apart | Word errors, counted as in L121: AVX2 and AVX-VNNI 1 of 367 (0.27%); f32 2 (0.54%) and TinyASR 2 (0.54%), as in L121. Same words as TinyASR on 12 of 13 clips with the integer products (in `list-ordinal` they keep "Third", which TinyASR and the f32 products leave out) and on 13 of 13 with f32; the same text, punctuation included, on 6 and on 7. Each gave the same text in all 4 rounds. Time summed over the clips, per round: f32 15,320, 22,574, 24,284, 24,347 ms; AVX2 13,161, 13,756, 16,118, 16,775; AVX-VNNI 13,235, 14,684, 19,544, 16,598; TinyASR 6,398, 6,652, 5,986, 6,435. The encoder alone: f32 12,512–20,024 ms, AVX2 10,083–12,772, AVX-VNNI 10,105–15,097. Within each round, f32 took 1.16–1.54× the AVX-VNNI time (the encoder 1.24–1.67×); AVX2 and AVX-VNNI were within the noise of each other (0.95× in the medians); Mochi took 2.1–3.3× TinyASR's time with AVX-VNNI and 2.4–4.1× with f32 | `enc_ms` and `total_ms` of each reply; `tinyasr-pq-bench transcribe PACK VAD en 4 12 CLIP...` as in L122 |
| L134 | One clip, warm: 1 + 5 requests per session, the first dropped, 3 sessions per product, rotating | `fixtures/en.wav` (5.4 s) on `en-ru-uk`: encoder median f32 460 ms (384–587), AVX2 373 (291–425), AVX-VNNI 368 (304–419); request 818, 684 and 695 ms. `fixtures/ja.wav` (5.6 s) on `ja`, a Zapformer pack: encoder median 1,204 ms (673–1,423), 711 (638–811) and 777 (679–977); request 1,567, 1,043 and 1,130 ms. A first `ja` series was disturbed (f32 reached 4,474 ms); its medians were 1,644, 945 and 990 ms | `serve`, `enc_ms` and `total_ms` of each reply |
| L135 | Memory and load, `transcribe` on the 87.6 s clip, 2 runs of each, alternating | Peak working set: f32 165.8–166.8 MB, AVX-VNNI 164.3–165.3 MB (the kept codes are rearranged into the kernels' layout in place of the old one, not added to it). Load: 163–170 ms with f32, 209–235 ms with the rearranging | `PeakWorkingSetSize`; the load time `--time` prints |
| L136 | `scripts/bench.py` on this branch's engine, f32 (`MOCHI_INT8=0`) and the integer products (AVX-VNNI) alternating, 3 runs each, 90 s apart. Warm median of 3 per run; ranges over the runs | Warm, f32 → integer: en 709–886 → 654–777 ms; ru 710–781 → 737–754; hi 1001–1188 → 964–1055; hi-Deva 1049–1152 → 1089–1177; ur 720–906 → 691–747; zh-Hans 761–869 → 716–785; ja 884–987 → 795–869; ja-Hira 886–980 → 683–835; ja-Kana 932–973 → 750–801. The encoder alone is lower with the integer products in every case: en 435–560 → 340–425; ru 341–429 → 298–311; hi 524–553 → 436–474; hi-Deva 511–535 → 446–464; ur 354–487 → 267–300; zh-Hans 365–413 → 282–321; ja 655–748 → 514–553; ja-Hira 647–730 → 470–554; ja-Kana 674–744 → 513–552. The decoder, f32 in both, moved more from run to run than between them (en 199–248 and 239–283 ms here; in 5 more alternating `transcribe` rounds en 218–248 and 183–254, hi-Deva 468–613 and 437–634), which is why `ru` and `hi-Deva` gain nothing in total. Engine peak 116–157 → 115–154 MB. Load 161–267 → 208–348 ms (the rearranging, L135). Oracle: 9 of 9 in every run. These f32 runs were slower than L112's with the same arithmetic (en 709–886 against 378–771): the laptop in a slower hour, so compare within this row | `MOCHI_INT8=0 python scripts/bench.py --engine E --models models --out DIR`, then the same without `MOCHI_INT8`; `mochi-engine transcribe PACK CLIP --lang L --time` |
| L137 | `scripts/bench.py` on v0.3.0's engine (13f78da, built with the same Blood and Clang) and this branch's, alternating, 3 runs each, 60 s apart. Warm median of 3 per run; ranges over the runs | Warm, 0.3.0 → this branch: en 1826–1931 → 581–678 ms; ru 1852–1982 → 649–692; hi 2636–2950 → 902–1026; hi-Deva 2890–3089 → 920–1658; ur 1919–1999 → 702–1221; zh-Hans 2425–2503 → 760–879; ja 2652–3152 → 792–974; ja-Hira 2628–2943 → 746–1037; ja-Kana 2766–3301 → 744–1085. Medians over the three runs: en 1887 → 627 ms, a third; hi 2886 → 932; zh-Hans 2444 → 798; ja 2655 → 871. The encoder: en 1286–1365 → 295–336, ja 1994–2292 → 567–661. Engine peak: en-ru-uk 292 → 114–116 MB, hi-mr-ur 319 → 151–152, zh 359 → 152–154, ja 302 → 141–142. Load 486–693 → 193–559 ms. Oracle: 9 of 9 in every run. The first run of this branch's engine was disturbed (hi-Deva 1658 and ur 1221 ms, loads up to 559); the other two gave 920 and 1191, 702 and 774. Both engines were slower than in L112 in this hour (0.3.0's en 665–961 there), so compare within this row; a build of the same 0.3.0 code from 2027-01-01 gave the same times (`transcribe`, en encoder 1340–1495 ms against 1344–1411). `film/whats-new` shows the en medians and the en-ru-uk peaks | `python scripts/bench.py --engine E --models models --out DIR`, E the two engines in turn |

What this means. The encoder's integer layers now multiply with TinyASR's arithmetic, AVX-VNNI or AVX2 chosen at run time, and the engine gives TinyASR's text on every oracle case. On this laptop that takes the encoder to 0.60–0.81× of its f32 time within each round, with one word error fewer on the 13 clips and the same peak memory. AVX-VNNI is 1.3–1.9× faster than AVX2 in the kernel alone (L131) but not in the engine (L133), which suggests the products are no longer most of the encoder's time: the next step is to measure where the rest goes (attention, the convolution modules, the f32 front end), then the decoder. TinyASR still decodes the 13 clips in 31–48% of Mochi's time (L133). On `scripts/bench.py` the integer products lower the encoder in every case, while the decoder's spread from run to run hides part of that in the totals (L136). Against 0.3.0's engine in the same hour, this one takes a third of the time on the English clip and two fifths of the memory (L137).

### The wait in the what's-new film (2027-01-02, film-whats-new)

Machine for L138: as L131 (HP Laptop 14s-dy5xxx, Windows 11 Home 10.0.26300, i5-1235U, 16 GB RAM, CPU only), Blood 0.0.28 (#905363dd), Clang 23.1.7; the engine and the app built from the code of `main` at fcd3e9c, with `en-ru-uk`.

| ID | Metric | Value | How |
| --- | --- | --- | --- |
| L138 | The film's sentence (`fixtures/_tts/correction-no-friday.wav`, 3.695 s, text-to-speech) fed at real-time pace in 500 ms chunks as the app streams a held key, 3 runs: a simulation, not a live dictation | Text ready 755, 793 and 694 ms after the clip ended (the file pass: 872, 969 and 869 ms); 0 of 1 pieces decoded before the end; the streamed text equal to the file pass's. `mochi try` on the same clip wrote "Book Friday." (heard: "Book Thursday: Actually No, Friday."), and on `not-a-correction-no.wav` (4.225 s) "Book Thursday. Actually, no Friday slots are left.", as heard. `film/whats-new` holds its status line for the median, 755 ms | `mochi-engine stream PACK CLIP --vad VAD --lang en --chunk 500`; `mochi try CLIP` |

### GitHub Actions runners, the int8 engine (2027-01-02, PR #19)

Not real machines: label every use of these rows as a GitHub runner VM. `python scripts/bench.py --models models` in the bench workflow, 3 warm clips per case, median, on the images of V1–V8 (win25-vs2026 20261213.340.1; macos26 20261215.0569.1). Old engine: the workflow's run on `main` at 85b9687 (run 53184624843; its engine code is that of 0f8d3bb). New engine: PR #19 at 6ca2822 (run 53238395692). The Windows runner's host CPU changes from run to run (V8), so Windows times are compared only on the same host, an AMD EPYC 9V45. Raw, new engine: [bench/results/ci/](../bench/results/ci/) (the 2027-01-02 files).

| ID | Metric | Value |
| --- | --- | --- |
| V9 | Windows VM (EPYC 9V45, 2 cores / 4 threads), warm, CPU, old → new | en 450 → 414 ms (encoder 386 → 354, decoder 47 → 42); ru 436 → 420; hi 686 → 657; hi-Deva 735 → 695; ur 442 → 441; zh-Hans 542 → 490 (decoder 202 → 127); ja 808 → 808 (decoder 128 → 83); ja-Hira 812 → 803; ja-Kana 817 → 806. 9/9 match. A run by hand on the branch one commit earlier, also on an EPYC 9V45 (run 53237640667): en 367, ru 374, hi 591, zh-Hans 460, ja 712 |
| V10 | Windows VM, engine peak working set, old → new | 292–358 → 114–146 MB; load 208–275 → 86–250 ms |
| V11 | Windows VM on an AMD EPYC 9V74 (2 cores / 4 threads), new engine one commit earlier (run 53235613959) | warm en 542 ms; ru 550; hi 848; hi-Deva 895; ur 561; zh-Hans 634; ja 1045; ja-Hira 1036; ja-Kana 1046. 9/9 match. No old-engine run on this host |
| V12 | macOS VM, warm, Metal encoder + CPU decoder (default), old → new | en 204 → 202 ms (decoder 114 → 115); ru 252 → 200 (177 → 122); hi 383 → 290 (319 → 221); hi-Deva 452 → 266 (390 → 206); ur 332 → 218 (262 → 169); zh-Hans 424 → 273 (375 → 227). All match |
| V13 | macOS VM, warm, `--cpu`, old → new | en 1031 → 639 ms (encoder 876 → 526); ru 829 → 852 (639 → 666); hi 1591 → 1321 (1340 → 1064); hi-Deva 1862 → 1360 (1425 → 1049); ur 1002 → 971 (769 → 763); zh-Hans 1055 → 918 (677 → 681). Japanese, on the CPU in both runs (no Metal path): ja 1911 / 1726 → 1450 / 1445; ja-Hira 1589 / 1653 → 1261 / 1598; ja-Kana 1634 / 1450 → 1471 / 1397. All match. One commit earlier, before the int8 rows were widened a group at a time (a scale per weight needs a gather to vectorize, and NEON has none), two runs gave the zh-Hans encoder 848 and 849 ms, the one case slower than the old engine |
| V14 | macOS VM, engine resident memory (RSS) and load, old → new | Metal 541–608 → 399–417 MB; `--cpu` 324–396 → 161–205 MB. Load with `--cpu` 252–452 → 93–172 ms |

### GitHub Actions runners, the integer kernels (2027-01-02, PR #28)

Not real machines: label every use of these rows as a GitHub runner VM. `python scripts/bench.py --models models` in the bench workflow on PR #28 (run 53322660364), 3 warm clips per case, median; main's run of the same day (53307862546) for the Mac. Compare a VM only with a VM of the same CPU model, and even then as indicative: another instance, another day.

| ID | Metric | Value |
| --- | --- | --- |
| V15 | Windows VM on an AMD EPYC 9V74 (2 cores / 4 threads), warm, CPU, the integer kernels, against V11 (the int8 engine before them, on another 9V74 VM) | en 542 → 359 ms (encoder 264, decoder 63); ru 550 → 378; hi 848 → 571; hi-Deva 895 → 635; ur 561 → 385; zh-Hans 634 → 469; ja 1045 → 611; ja-Hira 1036 → 621; ja-Kana 1046 → 609. 9/9 match. Engine memory 114–146 MB |
| V16 | macOS VM (Apple M1, virtual, 3 cores), warm, main → PR #28: no integer kernel on Arm, the same products | Metal encoder + CPU decoder: en 191 → 195 ms, ru 230 → 208, hi 355 → 274, zh-Hans 301 → 180; `--cpu`: en 875 → 830, ru 910 → 870, hi 1458 → 1120, zh-Hans 1071 → 629; Japanese (CPU) ja 1957 → 1281. All match; the differences are the VM's |

Reading: the memory drop holds on both VMs (Windows peak −53% to −61%, Mac RSS −26% to −50%). On the Mac the Metal totals fall 21–41% except English, all from the decoder, and Metal's encoder is now 11–27× faster than the same VM's CPU encoder (it was 23–47× in V3–V4, against a slower CPU encoder). On the 2-core Windows VM the encoder barely moves; the gain there is the decoder's. The laptop's larger gains (L111) come with 12 threads on mixed fast and slow cores, where tiles with work stealing matter most.

### Linux build in WSL2 (a VM on this laptop, 2027-01-01)

Machine for W1–W4: Ubuntu 24.04 in WSL2 (kernel-level VM, not a Linux install) on the laptop in the machine table (HP Laptop 14s-dy5xxx, Windows 11 Home 10.0.26300, i5-1235U 10 cores / 12 threads, 16,835,264,512 bytes RAM), Blood 0.0.28 (#de7e0ab5), Ubuntu Clang 20.1.8, wgpu-native v29.0.1.1, Mesa lavapipe for rendering (software Vulkan, no GPU). Label every use of these rows as WSL2.

| ID | Metric | Value | How |
| --- | --- | --- | --- |
| W1 | `mochi try fixtures/en.wav` (5.35 s clip), CPU | warm engine 2,237 ms (VAD 22, encoder 1,635, decoder 529), load 882 ms; transcript equal to TinyASR's oracle | `mochi try fixtures/en.wav` |
| W2 | Streamed vs one pass, serve protocol | `F` 1,185 ms after the end vs `T` 1,850 ms; same text and paragraphs; error paths answer | `python3 scripts/e2e.py app/mochi engine/mochi-engine MODELS OUT` |
| W3 | Release binaries and download | `app/mochi` 6,455,800 bytes, `engine/mochi-engine` 1,334,752 bytes, `dist/mochi-linux-x64.tar.gz` 6,816,452 bytes (with `libwgpu_native.so`) | `sh scripts/linux-build.sh`, `sh scripts/package-linux.sh` |
| W4 | Oldest glibc the binaries load on | app 2.38, engine 2.34, `libwgpu_native.so` 2.28 | `objdump -T FILE` |
| W5 | Where the engine's CPU time went before L101 (22.0 s clip, all threads; shares, not times) | `dot8` 42.5% (every matmul), `conv3` 15.4%, scalar `ln` and `exp` 10.4%, attention scores 5.6%, attention weighted sums 4.5%, front-end ConvNeXt and output linear 7.4%, conv module 2.8%. Inside the TDT search, `Decoding.feed` was about three quarters of the time | `perf record` (perf 6.8.12) on a `--symbols` release build in WSL2 |
| W6 | Prediction-network steps in the TDT search, `fixtures/en.wav` | 330 feeds for 100 distinct token histories: 70% repeated a step already done, because a token emitted with several durations reaches several later frames with the same history | counters in a debug build in WSL2; the counts do not depend on the machine |

### GitHub Actions runners (shared VMs, 2027-01-01)

Not real machines: label every use of these rows as a GitHub runner VM. Raw: [bench/results/ci/](../bench/results/ci/). Both from `python scripts/bench.py --models models`, 3 warm clips per case, median, in the bench workflow on PR #5.

Windows VM: Microsoft Corporation Virtual Machine, AMD EPYC 9V45 (2 cores / 4 threads), 16 GB, Windows Server 2025 Datacenter 10.0.26100, image win25-vs2026 20261213.340.1, Blood 0.0.28 (#905363dd), Clang 20.1.8. macOS VM: VirtualMac2,1, Apple M1 (Virtual), 3 cores, 7 GB, macOS 26.7.3, image macos26 20261215.0569.1, Blood 0.0.28 (#43475fb3), Apple clang 21.0.0. The macOS VM's GPU is Apple's paravirtual Metal device.

| ID | Metric | Value |
| --- | --- | --- |
| V1 | Windows VM, warm, CPU | en 651 ms; ru 712; hi 1141; hi-Deva 1183; ur 725; zh-Hans 868; ja 1277; ja-Hira 1282; ja-Kana 1277. RTF 0.12–0.23. 9/9 match |
| V2 | Windows VM, engine peak working set | 292–358 MB |
| V3 | macOS VM, warm, Metal encoder + CPU decoder (default) | en 318 ms (encoder 43, decoder 238); ru 479; hi 518; hi-Deva 846; ur 413; zh-Hans 536. RTF 0.06–0.12. All match |
| V4 | macOS VM, warm, `--cpu` | en 1253 ms (encoder 989); ru 1926; hi 2782; hi-Deva 2707; ur 1202; zh-Hans 1706. RTF 0.23–0.40. All match |
| V5 | macOS VM, Japanese pack | CPU in both runs: this pack has no Metal path yet. ja 2201 / 2607 ms; ja-Hira 3179 / 2652; ja-Kana 1924 / 1884. All match |
| V6 | macOS VM, engine resident memory (RSS) | Metal 541–608 MB; `--cpu` 324–395 MB |
| V7 | macOS VM, load | Metal 358–864 ms; `--cpu` 254–549 ms |
| V8 | Windows VM on another host CPU: AMD EPYC 7763 (2 cores / 4 threads), same image, same engine code, bench run on commit 3b66677 | warm en 1344 ms; ru 1344; hi 2247; hi-Deva 2678; ur 1688; zh-Hans 1968; ja 3005; ja-Hira 2374; ja-Kana 2422. RTF 0.24–0.54, about twice V1. 9/9 match. Engine peak 292–358 MB. The macOS VM in the same run repeated V3–V7 (en 327 ms Metal, 1102 ms `--cpu`) |

GitHub puts Windows runners on different host CPUs (EPYC 9V45 in V1, EPYC 7763 in V8), so Windows VM times vary about 2× from run to run: quote the CPU with any VM number.

Reading: on Apple Silicon the Metal encoder is 23–47× faster than the CPU encoder on the same VM, so the CPU decoder becomes the bottleneck (238–763 ms). On Windows the CPU encoder is still 49–88% of each clip. Real Macs and real Windows PCs with GPUs are unmeasured.

Unmeasured on this laptop: TinyASR Rust realtime factor on these WAVs, live mic latency, end-to-end paste latency after a spoken utterance, WER, Metal decoder on Apple Silicon.

## Published upstream: tinyasr.blood

Source: `tinyasr.blood/README.md`. Machine: M4 MacBook, 16 GB. Audio: 608 s English recording. Model load included.

| ID | Metric | Value |
| --- | --- | --- |
| B1 | 10 min speech, cut at silences, tinyasr.blood | about 3 s (demo 3.2 s) |
| B2 | Same clip, TinyASR Rust 4 threads | 3.9 s |
| B3 | Cut every 20 s, tinyasr.blood | about 1.5 s |
| B4 | Cut every 20 s, TinyASR Rust | 2.3 s |
| B5 | Word counts, silence cuts | 1,797 vs 1,797; 2 commas differ |
| B6 | Live word counts | 1,790 vs 1,790; 3 punctuation marks differ |
| B7 | 20 s cuts | 1,749 vs 1,749; 4 words differ |
| B8 | GPU start cost | about 0.2 s; short clips can be faster on TinyASR CPU |
| B9 | Supported OS in that README | Apple Silicon macOS 15+. Intel Mac, Linux, Windows unsupported |

Reference TinyASR commit used by the port: `c2e03f2` (`tinyasr.blood/reference/README.md`).

Python Transformers port in `tinyasr.blood/python/README.md`: 103/103 transcripts identical to Blood f32; WER/CER 10.03% / 5.13% on that 103-clip set; encoder max diff 3e-6 on a 60 s clip.

## Published upstream: TinyASR

Source: https://github.com/dkaraush/tinyasr README and https://dkaraush.github.io/tinyasr/benchmark.html

| ID | Metric | Value |
| --- | --- | --- |
| T1 | Languages | 75 languages and script variants |
| T2 | Pack download | ~30–38 MiB gzipped; local uncompressed English pack 38.3 MB, Hindi pack 42.9 MB |
| T3 | RAM | around 120 MiB |
| T4 | File-pass audio RAM | ~2–3 MiB even for long files |
| T5 | Speed, Fold7 | ~48× realtime (README); benchmark table also lists 38.7× |
| T6 | Speed, Apple Silicon | ~155× realtime on M5 Pro, 4 threads (README); benchmark macOS row 120× |
| T7 | Speed, WASM | ~65× single-thread M5 Pro; ~90×+ with 4 threads in Chrome |
| T8 | Benchmark average | 12.3 over 209 tests |
| T9 | English FLEURS WER | 7.77 |
| T10 | Hindi FLEURS WER | 10.37 |
| T11 | tinylid | 78 languages, ~4 MiB, 4-bit Whisper-tiny encoder |
| T12 | tinypar | ~700 KB; paragraph split for text longer than 300 chars |
| T13 | SIMD | ARM i8mm/dotprod/NEON; x86 AVX-512 VNNI, AVX-VNNI, AVX2, AVX; WASM SIMD128 |

When README and benchmark page disagree (Fold7 48× vs 38.7×, Mac 155× vs 120×), cite both and the chip.

## Published competitor context (directional)

These are not Mochi measurements.

| ID | Metric | Value | Source |
| --- | --- | --- | --- |
| C1 | Wispr Flow Windows dictation | 8 GB RAM recommended, ~200 MB free | Flow help center |
| C2 | Wispr Flow Mac | 8 GB RAM recommended, ~500 MB free | same |
| C3 | Flow idle RAM in rival Mac benches | ~837 MB to ~1.7 GB | teardown notes, rival-published |
| C4 | Flow languages | 100+ dictation languages; 23 auto-detected | Flow help center |
| C5 | Handy | MIT, local Whisper/Parakeet, Mac/Windows/Linux, no default rewrite | Handy README |
| C6 | VoiceInk | macOS, local STT + optional LLM enhance, GPL-3.0 | VoiceInk README |
| C7 | OpenWhispr | Electron, whisper.cpp / Parakeet, local or cloud, rewrite/transforms | OpenWhispr docs |
| C8 | Local clone latency budget | ~1–2 s release-to-text with local STT + small LLM | local-flow research, 2026-07-14 |

## Targets for Mochi (not yet measured)

| ID | Target | Why |
| --- | --- | --- |
| G1 | Windows Mochi engine binary links and runs `--cpu` | L16; L2 remains the historical upstream snapshot result |
| G2 | Blood CPU transcript matches TinyASR Rust on the same WAV | L17–L22 match on the six fixtures |
| G3 | Idle RAM of Mochi tray process under 200 MiB with one pack loaded | beat Flow's Electron footprint; TinyASR itself is ~120 MiB |
| G4 | Release-to-paste under 1.5 s for a 10 s utterance on this i5-1235U, rewrite rules only | local-clone budget |
| G5 | Apple Silicon keeps the Metal path and stays within 10% of published tinyasr.blood times on the same clip | do not regress the fast Mac path |
| G6 | Setup can install and select every pack in [LANGUAGES.md](LANGUAGES.md) | product requirement |
| G7 | Blood engine uses language index from the selected code | `--lang` selects the pack row; L17–L22 |

## Blood advantage: what can be claimed today

Claim only with a ledger ID.

- On Apple Silicon, published tinyasr.blood Metal is faster than TinyASR Rust 4-thread on the 608 s clip (B1 vs B2, B3 vs B4). That is an upstream Blood+Metal result, not a Windows result.
- TinyASR's small RAM and pack size (T2, T3, L8–L13) are the resource story versus Flow's hundreds of MB to >1 GB idle RAM (C3).
- Blood gives one language for UI and engine, native `ui` on Windows and macOS, and a CPU encoder that can be checked against Metal (`--cpu`, `check`).
- Effects make the offline promise a compile-time fact: `mochi.run_app` (window, talk key, microphone, paste) and the engine's `serve` have no network service in their `needs` rows, so a network call there does not build. `scripts/check-offline.sh` fails CI if the rows widen or native code names a network API.
- Linear types keep the engine process from leaking: every exit path must stop its handle. The compiler refused a CLI loop that could exit without doing so.
- Taped property tests (`(seed: u64, mut t: std.Tape)`) fuzz the rewrite rules with shrinking (L97).

Do not claim Blood is faster on this Windows laptop until G1 and a timed comparison exist.

## Changelog of this ledger

| Date | Change |
| --- | --- |
| 2027-01-01 | Ledger created. Local L1–L14 recorded. Upstream B/T/C copied with sources. Targets G1–G7 set. |
| 2027-01-01 | L15–L29: Windows engine build, six-fixture CPU transcript match, and first Blood CPU wall times. |
| 2027-01-01 | L30–L37: Japanese Zapformer CPU match and fixture size. |
| 2027-01-01 | L38–L45: Blood tinylid top-1 match on five fixtures, restrict-to-installed, and wall times. |
| 2027-01-01 | L46–L49: Blood tinypar probability and format match, plus wall times. |
| 2027-01-01 | Rule added: every benchmark row must name the machine spec. Local rows attach system and RAM screenshots when possible. |
| 2027-01-01 | L61–L68: rewrite P0 file pass, peak RAM, idle hub/overlay RAM, binary sizes, and UI screenshots. |
| 2027-01-01 | L88–L91: clip length scaling, a voice-dependent encoder cost, first scripted release-to-text and release-to-paste. |
| 2027-01-01 | V1–V7: first GitHub runner VM results, Windows (CPU) and macOS (Metal and `--cpu`). |
| 2027-01-01 | V8: the same Windows bench on an EPYC 7763 runner, about 2× slower than V1's EPYC 9V45. |
| 2027-01-01 | L92–L97: streaming parity and timing, the serve protocol, binary sizes, structure rules on real output, rule fuzzing. |
| 2027-01-01 | L98–L99: AI formatting round trip to IFM (the provider and the network, not local speed), app size. |
| 2027-01-01 | W1–W4: first Linux build, in WSL2 on this laptop: fixture transcript, streaming, sizes, glibc floor. |
| 2027-01-01 | L100–L104 and W5–W6: the engine's serial encoder loops on all cores, SIMD front-end convolutions in both encoders, one decoder step per token history. Byte-identical output on 60 cases, 31–42% less total time in the last run (L101), peak memory within 4 MB. |
| 2027-01-01 | L69–L84: SIMD A/B, thread sweep, `scripts/bench.py` runs with machine card, app-path timing, downloads, packaged-app sizes. G3 not met: the engine alone peaks at 292–359 MB. |
| 2027-01-02 | L105–L107: the demo film's three dictations run through the engine and AI formatting from files, a simulation of a live dictation. |
| 2027-01-02 | L108–L113 and V9–V14: int8 weights in memory, tiled matmuls and a parallel joiner. Byte-identical output on 56 cases across 9 packs; engine peak 292–359 → 117–157 MB. G3 still not met: the engine idles at 115–146 MB, and the app adds about 130–151 MB (L64, L87). |
| 2027-01-02 | L114–L115: spoken corrections with cue words in a row ("actually no") and in Hindi ("नहीं"), 4 of 11 → 11 of 11 clips as intended on TinyASR's output, and the rule fuzzing again. |
| 2027-01-02 | L116–L117: downloads pinned to one Hugging Face commit and checked against their SHA-256; the check costs about 30 ms a pack. |
| 2027-01-02 | L118: the whole clipboard is saved and put back around a paste on Windows; a 4K screenshot costs about 50 ms to save and 20 ms to restore. |
| 2027-01-02 | L119–L120: release to text replayed through the app's engine client (`mochi replay`), a simulation: after the release the model is 93.0–99.7% of the wait, and the paste adds 100 ms of fixed waiting on Windows and macOS. |
| 2027-01-02 | L121–L125: TinyASR's `en-es-it-pt`, eightb/tinyasr-spqt-pq's ternary copy of it, and Mochi on 13 English clips: same words as TinyASR from Mochi, one more error from the ternary pack, and TinyASR's engine in 31–43% of Mochi's time. |
| 2027-01-02 | L126: a bare "no" before a noun is not a correction ("Thursday, actually no Friday slots are left"), from Jace's review. |
| 2027-01-02 | L127: Check for updates in Settings → About, and on an installed Windows copy a one-click update whose installer must match the SHA-256 GitHub lists. The check takes 225–586 ms here; the checked 4.7 MB download, 961–1,219 ms. |
| 2027-01-02 | L129–L130: with a byte multiply, the encoder-sized product takes a fifth to a seventh of the engine's f32 time on a performance core (C with AVX-VNNI; about a third with AVX2); TinyASR decodes 10–27% faster with AVX-VNNI than with AVX2. Blood 0.0.30 and `dev` still emit neither instruction on this CPU (anomalyco/blood#3819, #3545). L128's "the lead comes from AVX-VNNI" corrected. |
| 2027-01-02 | L128: TinyASR's integer matmul written in plain Blood runs at 0.80–1.06× the engine's f32 time; Blood's `usdot` uses `vpdpbusd` only with AVX-512 VNNI, so the speed needs AVX-VNNI and run-time dispatch in Blood first. |
| 2027-01-02 | L131–L135: the encoder's integer layers multiply on x86 integer kernels (`engine/int8_x86.c`, AVX-VNNI or AVX2 by CPUID): TinyASR's text on 9 of 9 oracle cases, 1 word error instead of 2 on the 13 clips, the encoder 1.24–1.67× faster within each round on the laptop, the same peak memory. AVX2 and AVX-VNNI ran even in the engine. |
| 2027-01-02 | L136–L137: `scripts/bench.py` with f32 and the integer products alternating (the encoder lower in every case), and 0.3.0's engine against this branch's in the same hour: English 1,887 → 627 ms, 292 → 115 MB. |
| 2027-01-02 | V15–V16: PR #28's bench on GitHub runner VMs: a Windows EPYC 9V74 VM warm at 359–635 ms across the nine cases against V11's 542–1,046 on another 9V74; the Mac VM unchanged (no integer kernel on Arm). |
| 2027-01-02 | L138: the wait in the what's-new film, a simulation: the sentence's text ready 694–793 ms after it ends, fed at real-time pace. |
