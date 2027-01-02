# Review

## Creative calls

- Storyline 1 of 3, "One sentence, start to finish" ([STORYLINES.md](STORYLINES.md)), 32.0 s: a spoken
  sentence with a change of mind goes through Mochi; what it wrote, and the History page keeping the day meant
  next to a "no" kept as said; the paste that gives the clipboard back; the engine against 0.3.0's on the same
  laptop; the update check; the end card. Not built: "Same laptop, one clip" (the engine's output in two
  panes, no app) and "Before and after, one row at a time" (it needs 0.3.0's real output for each row, and
  spends half of every frame on the old version).
- The one page of the product is the app's own: History, drawn offscreen by the app built from `main` at
  fcd3e9c (tools/ui_shots.py), its two cards what `mochi try` wrote for the two clips. Settings stays out: it
  shows the models folder's path and "Median release to paste (last 20): 0 ms" for a History with no live
  dictations, and About puts this build's version, 0.3.0, right above Check for updates, a button 0.3.0 didn't
  have. So the paste and update beats are type only, quoting README.md (Privacy) and docs/INSTALL.md.
- The wait after letting go plays in real time: "Transcribing on this computer" holds 0.755 s, the median of
  three runs of the sentence fed at real-time pace (docs/METRICS.md L138, a simulation from the file).
- The engine's numbers are the medians of L137 (the 5.4-second English clip, warm; the `en-ru-uk` peak),
  with the machine and the method on screen. No "faster than" anyone, no release-to-paste number, no Mac number.
- The voice is text-to-speech (tools/tts_clips.ps1), the same file Mochi transcribed; the end card says so.
- Transitions, each with a cause: the spoken words blur into what Mochi wrote; the History page rises in;
  pushes into each card; whips between subjects; the paste lines rise away onto the engine's ground; the end
  card's rice rises over the update lines.
- Sound: Mochi's own start and stop tones where the key goes down and is let go, and the Windows cut's bed,
  ducked under the voice. The whips have no whoosh.

## Measured and inspected

- `check`: 0 errors. Kept 1 warning: the status line is on screen 0.755 s, too short to read, because that is
  the real wait. Kept 5 info notes at 26.667 s: the update lines and the frame covered by the end card's rice
  as it rises, on purpose.
- Looked at the beat frames, the seam strips and the phone sheet (`snapshot --review`), then 4.3, 5.3, 11.0,
  20.5, 25.6 and 30.5 s. Fixed on the way: 0.25 s of bare ground at the paste-to-engine seam (the engine's
  head now blurs in at 0.02 s), and the engine label, which read "5.4 S" in capitals ("5.4-second English
  clip"). Frames 0, 2.6, 4.5, 5.6, 8.0, 10.5, 13.8, 20.5, 24.8 and 30.5 s pulled from the delivered file too.
- Audio, measured on the delivered file and not heard: -16.7 LUFS integrated, short-term max -15.4 LUFS, true
  peak -1.1 dBTP, loudness range 3.3 LU, no clipping. The voice -16.1 LUFS, the music alone -16.6, the end
  card -16.1. `hyperframes audio` finds silence only in the last 0.34 s of the fade out.
- On the way: the first render measured -20.3 LUFS. The music, alone for 28 of the 32 s, sat 5 LU under the
  voice as in the Windows cut. The bed rose 4.4 dB (0.45 -> 0.75) and ducks deeper under the voice (0.3 ->
  0.18), so the music under the voice is unchanged.
- Delivered file: 1920 x 1080, 30 fps, 960 frames, 32.0 s, H.264 High yuv420p with AAC 48 kHz stereo, 3.8 MB,
  moov first.

## Weakest shot

The paste beat (12.2-16.4): it says the clipboard comes back instead of showing it. Showing it needs a real
paste into another app with an image on the clipboard, recorded on a machine set aside for it, not the
maintainer's. With more time: a take on the Windows VM, pasting into an editor with a copied screenshot, then
the screenshot pasted again.

## Notes

- t=0 · the first frame is "You say" alone on the ground; the sentence arrives with the voice from 0.4 s · kept,
  but pick a cover frame when posting: 5.6 s ("Book Friday.") or 20.5 s (the engine bars).
- t=4.1 · the status line is flagged as too short to read · kept: it is the measured wait.
- t=22.4 · the update beat is type only: About would show 0.3.0 over the new button · once a release with the
  button is tagged, its About page can replace the type.
- The music is not in git: the Windows cut's bed (film/README.md, Music).
