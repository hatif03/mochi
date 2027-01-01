# Spec

GOAL:    the viewer knows you hold a key, talk, and clean text lands in any app; you set it up once; your own AI
         model can structure it, in English, Hindi or Arabic; and your audio stays on your computer.
OUTPUT:  HyperFrames, 1920 x 1080, 30 fps.
TIME:    107.9 s x 30 = 3237 frames. Sound: the voice, Mochi's own start and stop cues, a music bed (see AUDIO).
         The site starts it muted; the captions carry the story without the sound.
LOOK:    ground anko #7A1F2B, flat, no texture; end card on rice #FBF7F0 with ink #1C1417; type rice on anko;
         accents rice-soft #ECCDD1 (the talk key words, fillers, labels, status lines) and blush #C9475A (the
         underlines and the strike-through). Captions: Inter 900, 64 px, tracking -0.02em, one line, no trailing
         period, in the 200 px band under the stage (top 886). Status lines Inter 800 48 px rice-soft; the credit
         Inter 700 34 px. End card wordmark Inter 900 150 px; lines Inter 700 44 / 36 px; disclosure Inter 400 28 px
         (the type floor).
         What was said: "You say" Inter 700 30 px caps, tracking 0.08em; English Inter 800 56 / 76 px; Hindi Noto
         Sans Devanagari 700 52 / 90 px; Arabic Noto Sans Arabic 700 60 / 104 px, right to left; balanced lines in
         a 1536 px column; fillers at 60%; the taken-back day struck through in blush, 6 px.
         Medium: the product's real window, either recorded (take1 1504 x 998 at 0.76, take2 1302 x 938 at 0.81,
         2 px of window border cropped) or drawn by the app itself with no screen capture (assets/ui, from
         tools/ui_shots.py: 2000 px = 1000 pt, shown at 0.57, so 1140 px wide). Radius 10 px, shadow 0 10 px 24 px
         rgba(28,20,23,.35). The stage is clip-path inset(0 0 200px 0): a punch-in never covers a caption.
OBJECTS: the real Mochi window (Settings, History, Home), the real floating bar, a plain notes window, the three
         spoken paragraphs, the mascot SVG from assets/avatar.
MOTION:  camera moves power2.inOut 0.7-0.9 s; drifts sine.inOut; arrivals expo.out; whips power3.in 0.3 s out to
         the left, expo.out 0.6 s in from the right; the dive power3.in 0.5 s.
         Captions, a different entrance per scene: talk per word blur 6 px -> 0 in 0.13 s, 0.067 s apart; setup per
         word 20% -> 100% opacity, 0.085 s apart; ai per word rising; the dictations whole line blur 8 px -> 0 in
         0.18 s, status lines rising 10 px; private per word brightening; exits 0.15 s blur out.
         Spoken words: each appears when it is heard (the word times of the clip), y 10 px, blur 5 px -> 0 in
         0.16 s. Mascot elastic.out(1, 0.6) 0.8 s, opacity never bounces; wordmark wipe 0.45 s power3.out.
SHOTS:   talk 0-10: bar close (scale 2.5 -> 2.1) as the key goes down (take2 6.4 s); dip cut (3 frames at 40% ink)
         to the end of the hold (take2 16.9 s); release at 3.43; pull back 4.2-5.1; the list lands wide at 6.80,
         real time; push in on the list 7.2-7.9; whip out left 9.7-10.
         setup 10-27.5 (take1): whip in from the right; welcome 6.4-8.2 at 1x; languages 21.5-25.4 at 2x
         (the page settles from 104%); download 25.4-31.5 at 2.5x; talk key 72.3-74.9 at 1x; try hold 92.2-100.1
         at 3x; try result 100.1-106.2 at 1x (release 11.45, result 13.45 local); push in on the result 13.75-14.55.
         ai 27.5-38 (Settings, AI off, then on at 1.6): whip in; wide to 0.35, in to the provider row at 2x by
         1.15, drift to 2.06x; a blush underline steps to each name as the voice says it: OpenAI 3.37, Anthropic
         4.09, Gemini 4.73, OpenRouter 5.45, Ollama 7.29, Custom 8.01, the server address 9.05; whip out 10.2.
         english 38-62, hindi 62-82.9, arabic 82.9-94.9, one shape: "You say" at 0.05; the recording plays from
         CLIP.start and its words appear as heard; the key is let go when it ends (R); the words go in 0.2 s and
         the History window rises at R + 0.15, wide, drifting to 1.03x; the wait plays in real time, the measured
         engine time then the measured AI time (film/VOICEOVER.md), with a status line naming each; the new
         dictation lands at W; push in on its card W + 0.4 -> W + 1.2.
           english: CLIP 2.3 + 13.85, R 16.15, engine done 18.38, W 19.75; "Thursday." struck at 14.70; card
           (1211, 577) at 1.9x; whip out 23.7.
           hindi: CLIP 2.0 + 8.5: the sound skips the recording's 4.05-9.68 s (both cuts in silence) behind a dip
           at 6.05 (3 frames at 40% ink); the words said there are on screen when it ends, and Mochi got the
           whole recording. R 10.5, engine done 13.52, W 17.57; गुरुवार struck at 9.32; card at 1.9x; whip out 20.6.
           arabic: CLIP 1.8 + 5.38, R 7.18, W 9.29 (one status line, the wait is under 3 s); the FLEURS credit
           1.9-6.98, under the voice; card (1211, 484) at 1.5x W + 0.4 -> W + 1.2, held to W + 2.0; pull back to
           wide W + 2.0 -> W + 2.6, so the cut to Home matches.
         private 94.9-101.9: Home, wide, in to the Cost card at 1.9x 0.3-1.1; blush underline under "0 bytes" 1.45;
         cut at 2.3 to Settings' Privacy and data card at 1.9x; underline under "the text of each dictation, never
         the audio" 4.2; in to 2.6x 6.5-7.0 while the caption band opens and the page's white becomes the end card.
         end 101.9-107.9: white to rice 0.45 s; mascot 0.2; wordmark 0.5; lines 0.9, 1.1; disclosure 1.3, 1.45; hold.
AUDIO:   each sound its own `<audio>` in index.html.
         Voice: narration on lane 2 (vo-01 0.55, vo-02 3.5, vo-03 10.5, vo-04 27.75, vo-05a 38.3, vo-05b 58.2,
         vo-06 62.3, vo-07 83.2, vo-08 95.2, vo-09 102.25), the dictations on lane 3 (dict-en 40.3; dict-hi 64.0
         for 4.05 s, then the same file from 9.68 s at 68.15; dict-ar 84.7). No two voices overlap. Each file is
         mono at -19 LUFS, true peak -1.9 dBTP or lower (film/VOICEOVER.md); the render plays mono on both
         channels, so each lands at -16 LUFS.
         Cues on lane 4: Mochi's own start and stop sounds (app/win_input.c, tb_make_cue: 70 ms, 660 -> 990 Hz
         and back down; assets/sfx), where the key goes down and where it is let go: 0.1 / 3.43, 18.87 / 21.45,
         40.2 / 54.15, 63.9 / 72.5, 84.6 / 90.08.
         Music on lane 5: a 16-beat phrase of a HeyGen catalog track looped to 107.9 s (film/README.md), 0.45 in
         the gaps and the waits, 0.135 under every voice (0.25 s down, 0.6 s back up), fade in 0.6 s, out 2.4 s.
         Measured in the render: every voice section -16.0 LUFS +-0.3; see REVIEW.md for the whole film.
BANNED:  the defaults list; any drawn UI standing in for the product; a claim not in the footage or METRICS;
         a release-to-paste number as a claim (the footage shows the app's own note, that is all);
         speeding up or trimming any wait after letting go; text Mochi did not write shown as its output;
         Wispr Flow's bar, removed from every frame (it was on the recording machine); every caption entering the
         same way; music a voice has to compete with.
QA:      0.5 (bar readable), 3.15 (dip), 6.9 (list lands, window wide), 8.5 (list readable), 10.0 (whip),
         15.0 (progress readable), 16.9 (keycaps lit), 26.0 (result card readable), 27.5 (whip), 30.9 (OpenAI
         underlined), 36.6 (server address underlined), 38.1 (label in), 50.0 (fillers dimmer), 52.95 (Thursday
         struck), 54.1 (paragraph whole), 56.0 / 57.0 (status lines), 57.8 (list lands), 59.5 (list readable),
         67.9 / 68.1 / 68.3 (the dip), 71.6 (गुरुवार struck), 72.4 (paragraph whole), 76.0 (status line),
         79.7 (list lands), 81.5 (readable), 86.0 (credit readable), 89.9 (Arabic whole), 92.3 (lands),
         94.7 / 94.95 (cut to Home matches), 96.5 (0 bytes), 99.4 (privacy line underlined), 101.8 / 101.95
         (dive to white), 105.5 (end card complete).
