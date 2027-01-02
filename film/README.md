# Demo film

The 108-second film on the site and in the README, a 32-second cut of what changed since 0.3.0, and everything needed to make the Mac cut.

| Folder or file | What it is |
| --- | --- |
| [windows/](windows/) | The published cut: the real app on a Core i5 laptop with Windows 11, with captions, the maintainer's voice (the Arabic dictation is a FLEURS recording), Mochi's own start and stop sounds, and music. Its render is [site/img/demo.mp4](../site/img/demo.mp4). [SPEC.md](windows/SPEC.md) holds the story, look and every shot; [REVIEW.md](windows/REVIEW.md) the checks and the weakest shot; [STORYLINES.md](windows/STORYLINES.md) the three storylines it was picked from. |
| [whats-new/](whats-new/) | What changed since 0.3.0, in 32 seconds: one sentence through Mochi (a spoken correction, and a "no" kept as said), the clipboard, the engine on the same laptop against 0.3.0's, and the update check. The voice is text-to-speech, the one page is the app's own History, and the wait and the numbers are measured ([METRICS](../docs/METRICS.md) L137, L138). How its pieces were made: [The what's-new cut](#the-whats-new-cut). |
| [VOICEOVER.md](VOICEOVER.md) | The voice: each line and where it sits, how the recordings were cleaned, and how the dictation scenes' waits were measured. |
| [bed.py](bed.py) | Rebuilds the music bed from the catalog track ([Music](#music)). |
| [publish.py](publish.py) | Turns a render into the site's video and poster, and the README's poster. |

Each cut is a [HyperFrames](https://hyperframes.heygen.com) project: HTML scenes in `compositions/`, footage in `assets/`, rendered to MP4 in a browser. You need Node.js and FFmpeg (`npx --yes hyperframes@0.10.86 doctor` checks both), Python 3 with Pillow for `publish.py`, and the music bed, which is not in git ([Music](#music)). In a cut's folder:

```sh
npm run dev      # preview and edit in the browser (HyperFrames Studio)
npm run check    # lint, layout, motion and contrast; fix every error
npx --yes hyperframes@0.10.86 snapshot --at 2.7,6.9,27.5   # PNG frames to look at
npx --yes hyperframes@0.10.86 render -o renders/mochi-demo-1080p.mp4   # 1920 x 1080, 30 fps
```

The HyperFrames desktop app opens the same folder, if you'd rather edit there.

## Rules the film keeps

- Every frame of the product is the real app: a screen recording, or a page the app drew itself offscreen ([tools/ui_shots.py](../tools/ui_shots.py), no screen capture). Nothing is drawn to stand in for the UI.
- The wait between letting go and the text landing plays in real time, every time. Only page-to-page stretches of setup may be sped up (up to 3×), and the end card says so. A recording may be shortened before the key is let go, with both cuts in its silence and a dip on screen where it skips; never the wait after it.
- No claim the footage or [docs/METRICS.md](../docs/METRICS.md) can't back: no "faster than", no release-to-paste number, and no Mac speed until a row from a real Mac exists. See the list in [AGENTS.md](../AGENTS.md).
- Nothing personal on screen: no real names, home folders, files, notifications or other apps' windows. The Windows takes had Wispr Flow's floating bar, and it was removed before the edit.

## The Mac cut

The same film, recorded on an Apple Silicon Mac with real key presses. The voice, the sounds and the music carry over from the Windows cut.

### 1. Set up the Mac

- Make a new macOS user for the recording, for example "Demo", so no real name, files or notifications can show. Turn on Do Not Disturb, quit Wispr Flow and any other dictation or menu bar tools, use a plain wallpaper, and hide the Dock.
- Install Mochi from the latest DMG ([docs/INSTALL.md](../docs/INSTALL.md)). Start clean: with Mochi quit, delete `~/Library/Application Support/Mochi`, so setup runs from its first page.
- Leave the display at its default scaling. The takes are recorded at the Retina resolution, and the film scales them down.
- For the dictation take, open TextEdit in plain text (Format → Make Plain Text) at 20 pt, in a window about 870 × 620 points. Place it at the bottom centre of the screen: Mochi's bar appears at the bottom centre, 28 points above the Dock, and should sit over the window's lower edge.

### 2. Record

Use the screenshot toolbar (Shift-Command-5 → Record Selected Portion). Record two or three of each take and keep the cleanest. Move the pointer only to click, and hold still for 3 s at the end. Turn the microphone on in the toolbar's Options: the real voice is then in the master if you want it later.

| Take | Region | Do this |
| --- | --- | --- |
| `take1` setup, about 2 min | The Mochi window only | Welcome → **Get started** → pick English → **Continue**, and let the download finish → the microphone check: say a few words → the key check: hold **Control + Option** → Try: hold the key and say "Let's meet on Tuesday at three, period. Bring the draft, um, the second draft." → let go and wait for the result → **Continue** → You're set. Allow the macOS prompts for the microphone, Accessibility and Input Monitoring when they appear, and keep recording. |
| `take2` dictation, about 30 s | TextEdit plus the bar under it | Click into the empty window and wait 2 s. Hold **Control + Option** and say "Three things for Friday. One, the release notes. Two, the new icons. Three, the launch post." Let go, and keep recording until the list has landed and the bar is gone. |

If the wait after letting go still feels long, the honest fix is a shorter sentence, not a faster clip. It was 3.4 s on the Windows laptop, the film's weakest moment.

Convert each take to a 30 fps H.264 file without sound for the film; keep the `.mov` masters outside git:

```sh
ffmpeg -i take1.mov -an -r 30 -c:v libx264 -crf 16 -pix_fmt yuv420p take1.mp4
```

### 3. Make the cut

```sh
cp -R film/windows film/mac
```

Then, in `film/mac`:

1. Replace `assets/take1.mp4` and `assets/take2.mp4`. In `meta.json`, set `"id": "mochi-demo-mac"`.
2. Update the block marked "From the footage" at the top of the script in `talk.html` and `setup.html`. `TAKE` is the file's size (`ffprobe` prints it), the border to crop (0 if the region has none) and the scale. Pick the scale so the window comes out about 1140 px wide for take1 (`scale = 1140 / (w - 2 * crop)`) and about 1050 px for take2, and no taller than 780 px, because the captions start at y 880. The window box, the video inside it and the camera all follow from `TAKE`.
3. The points the camera frames are in the take's own pixels: `BAR` and `LIST` in take2; `COLUMN` and `RESULT` in take1. Pull a frame with `ffmpeg -ss 20 -i assets/take2.mp4 -frames:v 1 f.png` and read the coordinates in any image editor.
4. The AI, dictation and privacy scenes show the app's own pages in `assets/ui`, rendered offscreen with [tools/ui_shots.py](../tools/ui_shots.py) from a models folder that holds the three dictations. Run the three recordings through Mochi on the Mac as [VOICEOVER.md](VOICEOVER.md) describes ("What Mochi wrote"), render the pages there from a models folder with what it wrote, and set each dictation scene's `W` to the Mac's measured wait. Keep the saved key's last characters out of the Settings render (the Windows one ends above that line).
5. Retime the cuts. Each `<video>` in `talk.html` and `setup.html` names the moment it shows in a comment. Set its `data-media-start` (seconds into the take), `data-duration` and `data-playback-rate` to the same moments in the new takes. This lists every time the picture changes, such as a new page, the bar appearing or the text landing:

   ```sh
   ffmpeg -i assets/take1.mp4 -vf "select='gt(scene,0.01)',showinfo" -f null - 2>&1 | grep -o "pts_time:[0-9.]*"
   ```

   The camera moves in each scene's `chain(...)` follow those cuts: move them with the moment they follow. A caption's entrance and exit follow its own `data-start` and `data-duration`, so dragging it in Studio is enough.
6. If a scene gets longer or shorter, change its host's `data-start` and `data-duration` in `index.html`, move every later scene by the same amount, with every later `<audio>` (the voice and the cues, all timed in `index.html`) and the music's points in its `data-automation`, and set the root's `data-duration` and the music's `data-duration` to the new total. The cues sit where a key goes down and where it is let go.
7. Copy that differs on a Mac lives on the hosts in `index.html`: set `talk-key` to `Control + Option`, and `end-note` to how it was really recorded, for example "Recorded on a MacBook Air (M2). Real keys, setup sped up."
8. `npm run check`, then snapshot the QA times in [SPEC.md](windows/SPEC.md) (moved to the new timing) and look at every frame, then render as above.

### 4. Publish

From the repository root:

```sh
python film/publish.py film/mac/renders/mochi-demo-1080p.mp4 .
```

This writes `site/img/demo.mp4`, `site/img/demo-poster.webp` and `docs/media/demo-poster.png`. Then update the line under the video in `README.md` and `site/index.html`, which says how the Windows cut was made.

## Music

The bed under the Windows cut is a four-bar phrase of a track from HeyGen's music catalog (free with a HyperFrames sign-in), looped to the film's length. Neither the track nor the bed is in git; the render carries the music. To rebuild `windows/assets/bgm/bed.flac`, in `film/windows`:

```sh
npx --yes hyperframes@0.10.86 auth login
npx --yes hyperframes@0.10.86 media-use resolve --type bgm --project . \
  --intent "gentle lo-fi instrumental, soft electric piano, light steady beat, warm and friendly, no vocals"
python ../bed.py .media/audio/bgm/bgm_001.wav assets/bgm/bed.flac   # the path resolve printed
```

Check that `.media/manifest.jsonl` records `track_id` `edd2667d8d94438ca93dd4ee75f9589a`: the search can rank another track first. If it does, `--candidates` lists more, or pick another instrumental and set `START` and `PHRASE` in `bed.py` to whole bars of it. The level, the ducking under each voice and the fades are on the `a-music` element in `windows/index.html`.

## The what's-new cut

[whats-new/](whats-new/) follows the same rules. Its pieces come from the commands below, run in Git Bash on Windows from the repository root, with everything that is not in git under `film/record/whats-new/` (ignored). [SPEC.md](whats-new/SPEC.md) holds every shot and number, [REVIEW.md](whats-new/REVIEW.md) the checks, [STORYLINES.md](whats-new/STORYLINES.md) the two films not made.

1. **The app and the engine,** built as in [CONTRIBUTING.md](../CONTRIBUTING.md): `blood build --release -o mochi-engine` in `engine/`, `blood build --release -o mochi` in `app/`. `app/mochi.exe` finds the engine in `engine/`.
2. **A models folder** with `en-ru-uk.tzf`, `silero_vad.onnx`, `tinypar.tpar` and `tinylid.bin` copied in from `models/`, at `film/record/whats-new/models`. Its path shows on some pages, so keep it out of your user folder.
3. **What Mochi writes.** The two clips are text-to-speech from [tools/tts_clips.ps1](../tools/tts_clips.ps1) (`fixtures/_tts/`, not in git). Run each through the app: `MOCHI_MODELS=film/record/whats-new/models app/mochi.exe try fixtures/_tts/correction-no-friday.wav > film/record/whats-new/try-1.txt`, and the same with `not-a-correction-no.wav` into `try-2.txt`. `try` prints what was heard and what Mochi wrote; it touches neither the clipboard nor the History.
4. **The History page.** `python -I film/whats-new/make_models.py models film/record/whats-new/models film/record/whats-new/try-1.txt 3695 film/record/whats-new/try-2.txt 4225` writes a History with the two results (their per-dictation timings empty: no live dictation), then `python tools/ui_shots.py app/mochi.exe film/record/whats-new/models film/record/whats-new/ui history` draws it offscreen, and `ffmpeg -i film/record/whats-new/ui/history.png -vf crop=2000:1360:0:0 film/whats-new/assets/ui/history.png` keeps the window's height. The Settings page stays out of the film: with no live dictations it shows "Median release to paste (last 20): 0 ms", and About shows the build's version next to Check for updates, a button 0.3.0 did not have.
5. **The wait.** `engine/mochi-engine.exe stream models/en-ru-uk.tzf fixtures/_tts/correction-no-friday.wav --vad models/silero_vad.onnx --lang en --chunk 500`, three times: the median of the "streamed" times goes in `W` in `compositions/say.html` and in the status line's `data-duration` (L138).
6. **The voice,** at −19 LUFS and −2 dBTP like the Windows cut's: `ffmpeg -i fixtures/_tts/correction-no-friday.wav -af "aresample=48000:resampler=soxr,volume=2.5dB,alimiter=limit=0.794:attack=0.5:release=5:level=false:latency=1,afade=t=in:d=0.03,afade=t=out:st=3.615:d=0.08" -ac 1 -ar 48000 -sample_fmt s16 film/whats-new/assets/voice/say.flac`. The words appear at Parakeet's word starts: in `film/whats-new`, `npx --yes hyperframes@0.10.87 transcribe assets/voice/say.flac --engine parakeet -d ../record/whats-new/words`, into the `data-t` of each word in `say.html`.
7. **The engine's numbers.** `python scripts/bench.py --engine E --models models --out DIR`, alternating 0.3.0's engine (built from 13f78da) and today's, three runs each, minutes apart (L137). The medians for the English clip and the `en-ru-uk` peak go in `TIME` and `MEM` in `compositions/engine.html` and in the values beside the bars.
8. **The music:** copy `windows/assets/bgm/bed.flac` into `whats-new/assets/bgm/` ([Music](#music)).

Then, in `film/whats-new`, `npm run check` and `npx --yes hyperframes@0.10.87 render -o renders/mochi-whats-new-1080p.mp4`, as for the Windows cut.

## What the Windows takes contain

For comparison when you retime. Seconds into each take:

| Take | Moment | Time |
| --- | --- | --- |
| take2 | key down, the bar opens | 6.5 |
| take2 | let go | 17.13 |
| take2 | the list lands, "Pasted" | 20.50, 20.6 |
| take2 | the bar is gone | 21.9 |
| take1 | Languages, Download, Microphone, Talk key, Try pages appear | 8.20, 25.40, 31.60, 61.17, 87.47 |
| take1 | the talk key held | 72.80 to 73.83 |
| take1 | Try: key down, let go, result, bar gone | 92.43, 100.13, 102.13, 103.40 |
