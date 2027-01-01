# Review

## Creative calls

- Storyline 1 of 3, "Real screen, one sentence at a time": result first (a spoken list landing in a notes
  window), then the real first-run setup, then the same sentence in Home, where "Audio sent to a server:
  0 bytes" closes the argument. Not built: typing against talking (needs a typing take), and the Try step alone.
- Every pixel of product is a recording of the real app (a demo build whose microphone is a text-to-speech WAV
  and whose talk key is pressed by a script). Wispr Flow's floating bar, which sat on the recording machine's
  screen, was removed from both takes before staging.
- Release to paste plays in real time in both places it appears (talk 3.43 -> 6.80, setup 11.45 -> 13.45).
  Only page-to-page stretches of setup are sped up (2x, 2.5x, 3x). The end card says so.
- Silent on purpose: the site autoplays it muted and GitHub cannot autoplay it at all; no music is licensed.
- Transitions, each with a cause: dip cut (time skip inside the hold), whip (to another app), page cuts that
  settle from 104%, a match cut on the sentence, the dive into Home's empty page that becomes the end card.

## Measured and inspected

- `check`: 0 errors. Kept: `film_silent` (above). Fixed: nested media timing basis, the closing line's read
  time (shortened to 12 words, on screen 4.2 s), the disclosure's size (26 -> 28 px), a panel leaving the
  canvas on push-ins (marked as intended).
- Looked at 23 QA frames, the three seam strips, the phone sheet, two full-size push-ins, and 20 frames of
  the first render. The match cut holds the sentence at x 87-296 of 388 px on both sides of the cut.
- The first render showed the window shadow, scaled by the 2.1x close-up, stepping 114 -> 122 (red) where
  the caption band starts; the shadow is now 0 10 24 px and the step is at most 1 level at any framing.
- Audio: `hyperframes audio` on the render reports no audio stream, as intended. Measured, not heard.
- Delivered file: 1920 x 1080, 30 fps, 1110 frames, 37.0 s, H.264 yuv420p, about 4 MB, moov first.

## Weakest shot

The opening wait: 3.4 s of "..." between letting go and the list (the real time on this laptop). The pull back
fills the first second of it; with more time, a second take with a shorter clip would shorten the wait honestly.

## Notes

- t=26 · result card · the "Heard:" line is small grey text at 1.9x; the caption and the instruction line
  carry the "period" payoff · kept.
- t=10.0 · whip · one frame with neither window on screen, at the move's fastest point · kept.
- Moved from the ignored `demo/` folder into `film/windows` with one change of structure: each scene takes
  its footage numbers from one `TAKE` block, and its caption tweens from the captions' own `data-start` and
  `data-duration`. The key label and the disclosure are variables set on the hosts in `index.html`. A new
  render against the published one: talk, setup and end match within encoder noise (54 dB or better, most
  frames bit-identical); in private only the "0 bytes" underline differs, by under a pixel of the
  screenshot. The published file stays.
