# Storylines

What the film is for: what got better in Mochi since 0.3.0, for the README, the site and posts. Every claim comes
from docs/METRICS.md, README.md or docs/INSTALL.md; every frame of the product is the real app, drawn by the app
itself offscreen (tools/ui_shots.py). About 30 s (it came out at 32), 1920 x 1080, 30 fps, music and sound, no voiceover.

## 1. One sentence, start to finish (built)

Device: one object across the film, a real dictation that every improvement happens to. Form: an object-to-object
chain; each shot ends on the thing that opens the next.

The viewer hears "Book Thursday, actually no, Friday." and watches Mochi keep only the last word, land it in its
History, paste it without losing what was on the clipboard, and then sees the engine that did it shrink: the same
laptop, a third of the time, two fifths of the memory. It feels like the app you already have got smarter and lighter.

- First two seconds: the anko ground; Mochi's own start sound; a small "You say" and "Book Thursday," arriving word
  by word, huge, as the voice says it.
- Beats: hook (the sentence heard) → tension ("actually no") → reveal (struck through, "Book Friday." stays) →
  proof (the real History page: the card, and the twin sentence "… no Friday slots are left." kept as said) → proof
  (pasted; what you had copied comes back) → payoff (same laptop: the time and the memory fall) → claim (updates
  from inside the app, checked) → end card.
- Look: anko #7A1F2B ground, rice #FBF7F0 type in Inter, as the Windows cut; the app's own pages on their white;
  blush #C9475A only for the strike and the one number that lands.
- Sound: the text-to-speech clip itself (the real input Mochi transcribed), Mochi's start and stop cues where the
  key would go down and up, the Windows cut's music bed ducked under the voice.

Why first: a stranger follows one sentence they could say themselves, and each improvement is something that visibly
happens to it, not a list.

## 2. Same laptop, one clip

Device: a number lands. Form: one frame that rebuilds.

Two panes of the engine's own `--time` output, 0.3.0 on the left, today on the right, the same 5.4 s clip. Both
start together; the right one finishes first, and its numbers become the frame: the time, then the memory, then the
end card. It feels exact and a little smug. Bold because there is no UI at all, only real output.

- First two seconds: two empty terminal panes on ink; `mochi-engine transcribe en.wav --time` typed into both.
- Beats: hook (two runs start) → tension (the left still working) → reveal (the right done) → proof (the line of
  timings, enlarged) → payoff (memory, 292 to 115 MB) → claim → end card.
- Look: ink #1C1417 panes on rice, a mono face for the output, Inter for the one line of copy.
- Sound: soft key ticks while typing, a pop as each number lands, the bed from the right pane's finish.

## 3. Before and after, one row at a time

Device: life before and after. Form: split screen to one.

The frame splits into 0.3.0 and today. The same sentence goes into both: on the left the "actually no" stays in the
text, the copied screenshot is gone after the paste, and updating means a browser download; on the right each one is
answered. The split collapses into the right side, then the end card.

- First two seconds: a split frame, both halves showing "Book Thursday, actually no, Friday." as it is heard.
- Beats: hook (both hear it) → tension (the left gets it wrong) → reveal (the right gets it right) → proof (the
  clipboard, then the update, row by row) → payoff (the split collapses) → claim → end card.
- Look: the left in anko-deep #5C1520 and dimmed, the right on rice; Inter throughout.
- Sound: the left side near silence, the bed opens with the right side.

Not built: it needs 0.3.0's real output for each row, and it spends half of every frame on the old version.
