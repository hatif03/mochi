# Spec

GOAL:    the viewer knows you hold a key, talk, and clean text lands in any app, set up once, on their own computer.
OUTPUT:  HyperFrames, 1920 x 1080, 30 fps.
TIME:    37 s x 30 = 1110 frames. No music: it autoplays muted on the site; GitHub's README cannot autoplay at all.
LOOK:    ground anko #7A1F2B, flat, no texture; end card on rice #FBF7F0 with ink #1C1417; type rice on anko;
         one accent, rice-soft #ECCDD1, on the talk key words only. Captions: Inter 900, 64 px, tracking -0.02em,
         one line, no trailing period, centred at y 926 in the 200 px band under the stage. End card wordmark
         Inter 900 150 px; lines Inter 700 44 / 36 px; disclosure Inter 400 28 px (the type floor).
         Medium: the product's real window, recorded (take1 1504 x 998 at 0.76, take2 1302 x 938 at 0.81, 2 px of
         window border cropped), radius 10 px, shadow 0 10 px 24 px rgba(28,20,23,.35), small enough to fade above the band even in the 2.1x close-up.
         The stage is clip-path inset(0 0 200px 0): a punch-in never covers a caption.
OBJECTS: the real Mochi window, the real floating bar, a plain notes window, the mascot SVG from assets/avatar.
MOTION:  camera moves power2.inOut 0.7-0.9 s; arrivals expo.out; the dive power3.in 0.5 s.
         Captions: talk per word blur 6 px -> 0 in 0.13 s, 0.067 s apart; setup per word 20% -> 100% opacity,
         0.085 s apart; private whole line blur 8 px -> 0 in 0.18 s; exits 0.15 s blur out.
         Mascot elastic.out(1, 0.6) 0.8 s, opacity never bounces; wordmark wipe 0.45 s power3.out.
SHOTS:   talk 0-10: bar close (scale 2.5 -> 2.1) as the key goes down (take2 6.4 s); dip cut (3 frames at 40% ink)
         to the end of the hold (take2 16.9 s); release at 3.43; pull back 4.2-5.1; the list lands wide at 6.80,
         real time; push in on the list 7.2-7.9; whip out left 9.7-10.
         setup 10-27.5 (take1): whip in from the right; welcome 6.4-8.2 at 1x; languages 21.5-25.4 at 2x
         (the page settles from 104%); download 25.4-31.5 at 2.5x; talk key 72.3-74.9 at 1x; try hold 92.2-100.1
         at 3x; try result 100.1-106.2 at 1x (release 11.45, result 13.45 local); push in on the result 13.75-14.55.
         private 27.5-31.5: match cut on the sentence (Try card -> Home's Recent, same place and size); move to the
         Cost card 0.6-1.4; blush underline under "0 bytes" 1.6-1.95; dive into the empty page 3.5-4.0 while the
         caption band opens, so the page's white becomes the end card.
         end 31.5-37: white to rice 0.45 s; mascot 0.2; wordmark 0.5; lines 0.9, 1.1; disclosure 1.3; hold.
BANNED:  the defaults list; any drawn UI standing in for the product; a claim not in the footage or METRICS;
         a release-to-paste number as a claim (the footage shows the app's own note, that is all);
         speeding up any release-to-paste wait; Wispr Flow's bar, removed from every frame (it was on the
         recording machine); every caption entering the same way.
QA:      0.5 (bar readable), 3.15 (dip), 6.9 (list lands, window wide), 8.5 (list readable), 10.0 (whip),
         15.0 (progress readable), 16.9 (keycaps lit), 26.0 (result card readable), 27.4 / 27.5 (match cut:
         sentence in place), 29.5 (0 bytes readable), 31.4 / 31.5 (dive to white), 35.0 (end card complete).
