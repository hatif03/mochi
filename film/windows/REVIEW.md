# Review

## Creative calls

- Storyline 1 of 3, "Real screen, one sentence at a time" ([STORYLINES.md](STORYLINES.md)), grown from the 37 s
  silent cut to 107.9 s with the maintainer's voice: a held key and the list landing; setup; your own AI model;
  a spoken list in English, Hindi and Arabic, each run through Mochi, with what Mochi wrote landing after the
  measured wait; privacy; the end card. Not built: typing against talking, and the Try step alone.
- Every frame of the product is the real app: the two screen takes (a demo build whose microphone was a
  text-to-speech WAV and whose key was pressed by a script), or pages the app drew itself offscreen
  (`assets/ui`, tools/ui_shots.py). Wispr Flow's bar, on the recording machine's screen, was removed from both
  takes. The Settings render with AI on was cut above the line that shows the saved key's last characters.
- Every wait after letting go plays in real time: talk 3.43 -> 6.80, setup's Try 11.45 -> 13.45, and each
  dictation's measured engine and AI time (English 3.60 s, Hindi 7.07 s, Arabic 2.11 s; docs/METRICS.md
  L105-L107, a simulation from files). Only page-to-page stretches of setup are sped up; the end card says so.
- Hindi and Arabic ran long. The Hindi recording's sound skips 4.05-9.68 s behind a 3-frame dip, both cuts in
  the phone's silence, and the words said there are on screen when the dip ends; Mochi got the whole
  recording, so its text and the wait are unchanged. The Arabic credit moved under the voice, and its pull back
  starts 1.2 s sooner. Against the first voiced cut: Hindi 26.4 -> 20.9 s, Arabic 13.6 -> 12 s, the film
  115 -> 107.9 s.
- The silences between lines are filled with the app's own start and stop tones, where a key goes down and is
  let go, and a music bed (a looped four-bar phrase of a HeyGen catalog track) that ducks under every voice.
- The voice was cleaned a second time, warmer: less boom, 3-4 dB less at 3-5 kHz, slower compression
  (film/VOICEOVER.md, Cleaning).
- Transitions, each with a cause: dip cuts (time skipped, in talk and in Hindi), whips (to another page or
  app), page cuts that settle from 104%, the match cut from History to Home, and the dive into the privacy
  page's white that becomes the end card.
- The end card's first disclosure said "text-to-speech voice", which now reads as if it meant the narrator; it
  says "dictated by text-to-speech, keys by script".

## Measured and inspected

- `check`: 0 errors, 0 warnings. Kept 7 info notes: six scene files with 4-6 timed elements each, and one
  element far outside its parent (the window inside the camera layer, on purpose).
- Looked at the 16 beat frames, the 7 seam strips and the phone sheet (`snapshot --review`), and the QA frames
  in SPEC.md, among them the Hindi dip (67.9 / 68.1 / 68.3), the strike, the list landing (79.7), the Arabic
  credit under the voice (86.0), the match cut (94.7 / 94.95), the dive to white (101.95) and the end card
  (105.5, also pulled from the delivered file).
- Audio, measured on the delivered file and not heard: -16.9 LUFS integrated, true peak -1.8 dBTP, loudness
  range 7.2 LU, no clipping. Every voice section -15.9 to -16.2 LUFS; the music alone, between lines and
  during the waits, -20.8 to -22.3 LUFS. `hyperframes audio` finds 4 gaps of 0.2-0.5 s under its silence
  threshold, all inside or at the end of a line with the music ducked, and the last frames of the fade out.
- On the way: the first voiced render was 3 dB hot (-13.1 LUFS) because the mix plays a mono file on both
  channels, so the voice is mastered at -19 LUFS mono. The next had the music 8-9 LU under the voice, with
  holes between lines; it is now about 5 LU under.
- Delivered file: 1920 x 1080, 30 fps, 3237 frames, 107.9 s, H.264 yuv420p with AAC 48 kHz stereo, 24.7 MB,
  moov first.

## Weakest shot

The Hindi wait: 7.07 s between letting go and the list, 4.05 s of it the AI call over the network (median of
7 runs, 3.1 to 6.2 s). It plays in real time on purpose, with a status line naming each part. With more time:
a shorter Hindi sentence, or a faster provider, would shorten it honestly.

## Notes

- t=98.4 · privacy card · names the demo's data folder, "D:\mochi\film\record\models": the app's real text,
  not personal · kept.
- t=82.7 · Hindi card · "14.0 s audio" under the dictation while 8.5 s of it is heard: Mochi got the whole
  recording, and the dip marks the skip · kept.
- t=38.0, 62.0, 82.9 · each dictation opens on the plain ground with only "You say" for 0.3 s before its
  caption · kept: the last scene's whip lands there.
- The music is not in git: HeyGen catalog track edd2667d8d94438ca93dd4ee75f9589a, rebuilt with film/bed.py
  (film/README.md, Music).
