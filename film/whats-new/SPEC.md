# Spec

GOAL:    the viewer knows what got better in Mochi since 0.3.0 by watching one sentence go through it: it keeps the
         day you settled on and leaves a "no" that belongs to the next words, pastes without losing what you had
         copied, runs on an engine that takes a third of the time and two fifths of the memory on the same laptop,
         and checks for updates only when you ask.
OUTPUT:  HyperFrames, 1920 x 1080, 30 fps.
TIME:    32.0 s: say 0-6.6, history 6.6-12.2, paste 12.2-16.4, engine 16.4-22.4, update 22.4-26.8, end 26.8-32.0.
LOOK:    as the Windows cut (../windows/SPEC.md): ground anko #7A1F2B, flat, no texture; ink #1C1417; type rice
         #FBF7F0 on anko; rice-soft #ECCDD1 for labels and second lines; blush #C9475A only for the strike. Inter 900
         64 px titles, tracking -0.02em, in the 200 px band under the stage (top 886); labels Inter 700 30 px caps,
         tracking 0.08em; the sentence Inter 800 120 px on two lines; the paste and update lines Inter 900 92 px,
         then Inter 800 52 px; the engine head Inter 900 72 px, bars 52 px high with 8 px corners, each 0.3.0 bar
         1000 px at 30% rice, today's solid rice to the same scale, values Inter 800-900 44 px beside their bar; the
         end card as the Windows cut (wordmark 150 px, lines 44 and 36 px, disclosure 28 px, the type floor).
         Medium: Mochi's History page, drawn offscreen by the app (tools/ui_shots.py, 2000 px = 1000 pt), the top
         2000 x 1360 shown at 0.57 (1140 px wide), radius 10 px, shadow 0 10 px 24 px rgba(28,20,23,.35); the stage
         is clip-path inset(0 0 200px 0), so a push never covers a title.
OBJECTS: the spoken sentence; what Mochi wrote from it; Mochi's History page with the two cards; the clipboard line
         from the README; the engine's numbers as two pairs of bars; the update path and its two rules from
         docs/INSTALL.md; the mascot.
MOTION:  arrivals expo.out 0.6 s; camera pushes power2.inOut 0.65-0.7 s, at 2.8x, centred on (960, 440); holds drift
         2-3% with sine.inOut; whips power3.in 0.3 s out left; words as heard: y 10 px, blur 5 px -> 0 in 0.16 s; the
         strike scaleX 0 -> 1 in 0.25 s power2.out; bars scaleX 0 -> 1 in 0.9 s power3.out, today's 0.5 s after
         0.3.0's; values slide 12 px in as their bar lands; titles blur 8 px -> 0 in 0.18 s; the end card's rice
         rises over the frame in 0.45 s power3.inOut; mascot elastic.out(1, 0.6) 0.8 s, its opacity never bounces;
         wordmark wipe 0.45 s power3.out.
SHOTS:   1 say (0-6.6). Anko, "You say" from the first frame; Mochi's start cue at 0.1; the clip from 0.4 (3.695 s),
           each word appearing at its start in the clip (Parakeet, `hyperframes transcribe`: 0, 0.4, 1.2, 1.76,
           2.4); Thursday struck as "no" is heard. The key is let go as the clip ends (4.095): the stop cue, the
           dropped words step back to 32%, and "Transcribing on this computer" shows for exactly the measured wait,
           0.755 s (docs/METRICS.md L138). Then the sentence gives way to "Mochi writes / Book Friday." and "Change
           your mind mid-sentence".
         2 history (6.6-12.2). The History page rises from below; push to the "Book Friday." card (0.45-1.15), "It
           keeps the day you meant"; down to the card below, "Book Thursday. Actually, no Friday slots are left."
           (2.85-3.5), "“No Friday slots” is kept as said"; whip out left at 5.3.
         3 paste (12.2-16.4). In from the right: "Pasted where you’re typing." then, rice-soft, "Then what you had
           copied comes back:" and word by word "images, formatting and copied files too." (README, Privacy). The
           lines rise away at 3.95: a soft cut on the same ground.
         4 engine (16.4-22.4). "Same laptop, since 0.3.0"; the 5.4-second English clip, engine time, warm: 1.89 s
           against 0.63 s; engine memory with one pack loaded: 292 MB against 115 MB (the medians of
           docs/METRICS.md L137); under them the machine: HP Laptop 14s, Core i5-1235U, Windows 11, the same hour,
           alternating runs. Whip out left at 5.7.
         5 update (22.4-26.8). In from the right: "Settings → About", "Check for updates", then "Mochi asks GitHub
           only when you do." and "On Windows, one click, SHA-256 checked." (docs/INSTALL.md; METRICS L127). At 3.95
           the end card's rice rises over the frame.
         6 end (26.8-32.0). Rice; the mascot lands; Mochi; "Private dictation for Windows, Mac and Linux"; "Free and
           open source · github.com/hatif03/mochi"; two small lines on how it was made and where the numbers are.
AUDIO:   the clip (text-to-speech, the real input Mochi transcribed), 48 kHz mono at -19 LUFS (-16 LUFS in the stereo
         mix), limited at -2 dBTP, on lane 3; Mochi's start and stop cues (assets/sfx, app/win_input.c) on lane 4
         where the key goes down and is let go; the Windows cut's music bed on lane 5 at 0.75, 0.135 under the
         voice, fade in 0.6 s, out 2.0 s. The music alone carries 28 of the 32 s, so it sits about 0.5 LU under
         the voice, where the Windows cut's sits 5 LU under, and the file lands at -16 to -14 LUFS for social.
BANNED:  the defaults list (references/spec.md); any drawn UI standing in for the product; a claim that is not in
         docs/METRICS.md, README.md or docs/INSTALL.md; "faster than" anyone; a release-to-paste number; any Mac
         speed; a number without its machine on screen; a wait that is not the measured one; a page showing a user
         name, a home folder or a figure the film can't stand behind (Settings shows "Median release to paste: 0
         ms" for a History with no live dictations, and About shows this build's version, 0.3.0, next to a button
         0.3.0 never had); three cards in a row; every scene entering the same way.
QA:      check --json clean but for the status line held for the real wait; snapshot --review read beat by beat,
         seam by seam and at 360 px; the wait in shot 1 is L138's median; the engine values and the footer match
         L137; the History page is the app's own render from this build; the audio check passes on the render.
