# Architecture review and plan

Date: 2027-01-01. Every number here has an ID in [METRICS.md](METRICS.md): `L` rows were measured on the HP laptop (i5-1235U), `V` rows on GitHub's runner VMs.

## How Mochi works now

```
Mochi app (Blood, ui)                                   mochi-engine serve (Blood)
  talk key hook (win_input.c / mac_input.m)
  mic: WASAPI / AVAudioEngine, polled every tick
  release -> 16 kHz WAV in models/ ----- "T clip.wav" --> VAD -> encoder -> decoder
                                   <---- JSON reply ----- (Metal encoder on Apple Silicon)
  rewrite (fillers, spoken punctuation, backtrack, lists, dictionary)
  paste, clipboard restored after a per-app delay
  history + stats JSON in models/
```

- One app process with two windows: the main window (onboarding, then the hub) and the floating bar.
- One resident engine child per language pack, started once and fed one line per clip. The pipe costs about 2 ms per clip (L74).
- Onboarding downloads run as a child, `Mochi fetch PACK --progress`, streaming `progress` lines (L76, L77).
- Packaging: a GUI-subsystem `Mochi.exe` with an icon, a per-user Inno Setup installer and a portable zip; `Mochi.app` in a DMG with an ad-hoc signature.

## Where the time goes

| Machine | Clip | Total | Encoder | Decoder | Source |
| --- | --- | ---: | ---: | ---: | --- |
| Laptop, CPU | en 5.4 s | 378–771 ms | 265–534 | 83–174 | L112 |
| Windows VM, CPU | en 5.4 s | 414 ms | 354 | 42 | V9 |
| Mac VM, Metal encoder | en 5.4 s | 202 ms | 48 | 115 | V12 |
| Mac VM, `--cpu` | en 5.4 s | 639 ms | 526 | 85 | V13 |
| Laptop, CPU | ja 5.6 s | 886–1236 ms | 714–1017 | 157–207 | L112 |

On Windows the CPU encoder is 58–86% of each clip (L112). On a Mac, Metal takes the encoder down 11–27× (V12, V13), and the CPU decoder becomes the bottleneck. Memory was the other cost: the engine peaked at 292–359 MB on Windows (L73) for packs that are 36–48 MB on disk, because INT4/INT8 weights were widened to f32 when a pack loaded. The big matrices now stay int8, and the peak is 117–157 MB (L112).

## The plan, in order

Each item says what to change, why (with evidence), and how we will know it worked. "Unmeasured" means the effect is an estimate until a ledger row says otherwise.

### P0: speed you can feel, memory, reliability

1. **Stream audio into the engine while the key is held.** Done: the app sends the held key's audio in 500 ms pieces (`A` in the serve protocol), the engine decodes each piece as soon as VAD closes it, and the text after release equals a file pass (L92, L94). On a 60.3 s clip cut mid-word, the text was ready 383–625 ms after the end instead of 16.6–20.9 s (L93, a simulation from a file). Still open: speech with no pause in it stays one piece and is decoded after release (L105: 0 of 1 pieces early; L119: 565–607 ms after 7.0 s of Hindi with no pause, against 42–317 ms for English clips that pause). After a release the model is 93.0–99.7% of the wait (L120, a simulation). Closing long pieces while the key is held helps less than it sounds: the encoder sees the whole piece at once, so a piece cut early is decoded again from the cut, with 1–4 s of left context. It shortens the wait only for pause-free speech longer than the cut plus that context, not for a typical 3–10 s dictation. For those, the wait falls only if the encoder gets faster (item 3). Measure: live release-to-paste (item 2).
2. **Measure release-to-paste with a human.** Scripted runs give 1987 ms for 7.7 s of speech and 3.5 s for 10.6 s (L90, L91), but the hook ignores injected keys in the shipping build, so the live number needs real presses: 10 dictations on the laptop, and on a real Mac when one is available. Record the Home median. Until then, do not claim a release-to-paste number (README rule). `mochi replay CLIP` times release to text through the app's own engine client from a file (L119, L120); the paste then adds 100 ms of fixed waiting on Windows and macOS (`ms_paste`), not yet checked against real apps.
3. **Keep weights quantized in memory.** Done for the encoder's matrices and the decoder's token embedding (L108–L113): they stay int8 codes, and each matmul tile turns its weight rows back into the exact f32 values once, so the output is byte-identical (L108). The engine's peak fell from 292–359 MB to 117–157 MB (L112), and the encoder got faster, not slower (L111). Left: the joiner's output matrix is still f32 (29 MB for `zh`). TinyASR's own engine decodes the same pack in 31–43% of Mochi's time on the laptop (L123), by multiplying int8 activations by the int codes with AVX2 and AVX-VNNI. Doing the same would change Mochi's numbers slightly, toward TinyASR's (same words on 13 of 13 clips today, same text on 7, L121). On this laptop Blood emits no byte multiply: `std.simd.u8x32.usdot` uses `vpdpbusd` only with AVX-512 VNNI (still so in 0.0.30 and on `dev`), nothing becomes AVX2's `vpmaddubsw`, builds target x86-64-v3, and application code has no run-time CPU check. So TinyASR's integer arithmetic in plain Blood runs at 0.80–1.06× the f32 time (L128), which is not worth changing Mochi's output for, while the same product in C takes a fifth to a seventh of it with AVX-VNNI and a third with AVX2 (L130). Blood takes no outside pull requests (its CONTRIBUTING.md); anomalyco/blood#3819 and #3545 track the two instructions, #270 and #8395 the run-time checks. Two ways to get the speed, the maintainer's choice: a C kernel in the engine (AVX-VNNI or AVX2, picked by CPUID, the Blood f32 path on other CPUs; the engine already builds C on every OS), replaced by `usdot` once Blood has it; or wait for #3819, then ship a second engine built for AVX-VNNI and let the app pick it. This is the next speed step, and it comes before item 1's early cuts. G3 counts the app too (about 130–151 MB on its own, L64, L87), so it is not met yet.
4. **Decoder speed (now the Mac bottleneck).** 115–227 ms on the Mac VM (V12; 238–763 ms in V3). Done so far: the joiner and prediction network use the SIMD `dot8` of L69, one prediction-network step per token history (L101), and a TDT joiner that scores every kept hypothesis at once with the vocabulary split over all cores (`zh` decoder 686–787 → 216–298 ms, `ja` 509–511 → 157–207 ms, L112). Next: measure greedy against beam-4 for accuracy; a Metal decoder (ARCHITECTURE lists the missing LSTM, `lang_dec` and TDT pieces).
5. **Find the voice-dependent encoder cost.** The same sentence takes 4.0 s in the encoder in one text-to-speech voice and 1.7 s in another, at about the same length, and dither doesn't change it (L89). Until that's understood, don't quote a per-second cost from one clip.
6. **Metal for Zapformer packs.** Japanese runs on the CPU even on a Mac (V13: 1.3–1.6 s against 0.2–0.3 s for Metal packs, V12). Port `zapformer.blood` to Metal kernels next to the Zipformer2 ones.
7. **Windows GPU.** Iris Xe and discrete GPUs sit idle. Port the Metal encoder kernels to D3D12 compute or Vulkan (`abi` can emit HLSL headers from Blood structs), with `--cpu` kept as the numeric check (max abs diff under 0.01). Measure on the laptop's Iris Xe and on one discrete GPU. Measured first (L120, a simulation): the model is nearly all of the wait after a release, but a GPU encoder shortens only the encoder's 61.5–73.6% of the last piece, while item 1's open part shortens all of it, on every PC.
8. **Idle CPU to near zero.** The adaptive tick took idle from 8.9% to 4.1% of one core (L85, L86). The remaining cost is polling: wake the ui loop from the hook thread (`Shell.fd` on a socket pair, or an event the Windows host can wait on) and drop the idle timer to about 1 s. Target: under 0.5%.
9. **Downloads that survive a dropped connection.** Chunks are 4 MiB ranges but are held in memory until the end. Write them to `NAME.part` and resume from the file size. The downloads already come from one fixed commit and are checked against their SHA-256 before they are unpacked.

### P1: the rest of the Flow loop

10. **Auto language.** The engine has tinylid restricted to installed packs (L38–L43), but the new app only uses the default language. Add "Auto" to Languages: run lid on the first second of speech and switch the resident pack when needed (in-pack switches are one `L` line; cross-pack switches need a reload: load is 0.26–0.64 s on the laptop, L71).
11. **Per-app style.** The paste path already knows the target app (it picks the clipboard-restore delay from it). Add styles: email gets full punctuation and capitals, chat stays casual, code editors and terminals get literal text.
12. **Refuse secure fields.** Do not listen or paste when focus is a password field: UI Automation `IsPassword` on Windows, `IsSecureEventInputEnabled()` on macOS. Show "Mochi doesn't type into password fields" in the bar.
13. **Full clipboard restore.** Done on Windows and macOS: before a paste Mochi saves every clipboard format that is a block of memory, and enhanced metafiles (Windows), or every pasteboard item with all its types (macOS), then puts them back, so images, formatting and copied files survive a dictation (L118; `scripts/clip_check_*` run in CI). A second dictation inside the restore window keeps the first one's save, and a clipboard Mochi could not read is left as the paste made it, never wiped. Left: Linux keeps one type (an image, else the text, else the first other type), because `wl-copy` and `xclip` serve one type each; keeping all of them needs Mochi to serve the selection itself.
14. **Learn from corrections.** Offer "Add to dictionary" on History items, so a misheard name is fixed once.
15. **Command mode** (select text, say "make this friendlier"). This needs a language model. Only consider it with a local model that runs in Blood, so no text leaves the computer.

### P2: distribution

16. **Code signing.** SmartScreen and Gatekeeper warnings are the biggest first-run friction. Windows: an OV certificate or Azure Trusted Signing. macOS: a Developer ID plus notarization. Both need an account and a budget: the maintainer's decision.
17. **Updates.** Done: Settings → About → "Check for updates" asks GitHub only when pressed (documented in Privacy). On an installed Windows copy, "Update to X" downloads the installer, checks its SHA-256 against the release, and runs it; elsewhere the button opens the release page (L127).
18. **Linux app.** The platform code is two small files per OS (`win_input.c` and `win_bridge.c`; `mac_input.m` and `metal_bridge.m`), so Linux needs two more: the hotkey (the XDG GlobalShortcuts portal on Wayland, evdev as a fallback), PipeWire capture, and paste through wl-clipboard plus uinput.
19. **In-app benchmark.** Settings → Performance → "Run a benchmark" on a bundled 5 s clip, with a button that copies the Markdown machine record. No network. This is how we get numbers from GPU PCs and real Macs without asking users to install Python.

## Keys per platform

| Action | Windows | Mac | Why |
| --- | --- | --- | --- |
| Hold to talk | `Ctrl`+`Win` (default), Right `Ctrl`, `Caps Lock` | `Control`+`Option` (default), `fn`, Right `Command` | Flow's defaults are `Ctrl`+`Win` and `fn`; single-key presets for one-handed use |
| Hands-free | talk key + `Space` | talk key + `Space` | same gesture on both |
| Cancel | `Esc` while listening | `Esc` | swallowed only while listening |
| Paste last | `Alt`+`Shift`+`Z` | `Control`+`Command`+`V` | Flow's bindings, so switching costs nothing |
| Copy last | `Alt`+`Shift`+`X` | `Control`+`Command`+`C` | same |

Conflict not handled yet: Wispr Flow also defaults to `Ctrl`+`Win` on Windows, so with both running one press starts both. Onboarding could look for a running Flow and suggest Right `Ctrl`.

Conflicts handled: on Windows, Start opening after a lone `Ctrl`+`Win` is masked with a neutral key (VK 0xE8). Any other key during the hold cancels quietly, so `Ctrl`+`Win`+`D` still works. `Caps Lock` is swallowed so it doesn't toggle. Decision open: `Control`+`Option` is VoiceOver's modifier on macOS, so VoiceOver users collide with the default. Flow defaults to `fn` (Globe), which needs Input Monitoring and the "Press Globe to: Do Nothing" setting. Switching the Mac default to `fn` is the maintainer's call.

## Metrics we keep

| What | Where | Who sees it |
| --- | --- | --- |
| Per dictation: words, audio, VAD / encoder / decoder ms, release-to-paste ms, device | `models/mochi-history.json` | the user (History), never sent anywhere |
| Totals: words, time saved (words × 60/52 − speaking − waiting), speaking WPM, median release-to-paste | `models/mochi-stats.json`, Home | the user |
| Engine speed and memory per language, with the machine record | `scripts/bench.py` → `bench/results/` | the repo |
| Windows VM, Mac VM (Metal and CPU) | bench workflow job summary → `bench/results/ci/` | the repo, labeled VM |
| Every claim | [METRICS.md](METRICS.md) with machine, command and raw numbers | the repo |

## Known issues

- The Windows hotkey has not been pressed by a human since the rewrite: the hook ignores injected input, so automated tests skip it.
- The Mac build is built and smoke-tested on CI only; permissions, the event tap and paste have not been tried on a physical Mac.
- The packaged Windows `Mochi.exe` is a GUI program, so its CLI prints only when output is piped or redirected (`Mochi.exe status | more`).
