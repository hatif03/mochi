# Voiceover

What the Windows cut's voice says, where each line sits, how the recordings were cleaned, and how the waits in the dictation scenes were measured. The narration and the English and Hindi dictations are the maintainer's own recordings. The Arabic dictation is a volunteer's recording from Google's [FLEURS](https://huggingface.co/datasets/google/fleurs) dataset (CC BY 4.0), credited on screen.

The site plays the film muted, and GitHub can't autoplay it at all, so the captions carry the story either way. The voice can say more or less than the caption under it, but never contradicts it. Keep out of the voice what the film can't show: speed ("instant", "faster than"), a release-to-paste time, and Mac speed until [docs/METRICS.md](../docs/METRICS.md) has a row from a real Mac.

## The lines

Each file is its own `<audio>` in [windows/index.html](windows/index.html), starting at the time given (seconds into the film). No two overlap. Mochi's own start and stop sounds and a music bed play around them ([Around the voice](#around-the-voice)).

| File | Starts | Length | Over | Said |
| --- | --- | --- | --- | --- |
| vo-01 | 0.55 | 2.26 | the first hold | "Hold the key and just talk." |
| vo-02 | 3.5 | 2.66 | the list landing | "Let go, and Mochi types it for you." |
| vo-03 | 10.5 | 5.20 | setup | "Setup is quick. Pick your languages, download them once, and Mochi works offline." |
| vo-04 | 27.75 | 9.50 | the AI settings | "Want your thoughts structured? Bring your own AI: OpenAI, Anthropic, Gemini, OpenRouter, a local model through Ollama, or any compatible server." |
| vo-05a | 38.3 | 1.80 | before the English dictation | "Say it however it comes out." |
| dict-en | 40.3 | 13.85 | the English dictation | "Okay, so for the launch, we still need to finish the landing page, uh, record the demo video, and, oh, email the beta users. Uh, let's do it on Thursday. Actually, no, Friday." |
| vo-05b | 58.2 | 3.14 | the English list | "Mochi writes the list, and keeps the change to Friday." |
| vo-06 | 62.3 | 1.47 | before the Hindi dictation | "Do the same in Hindi." |
| dict-hi | 64.0 | 14.03 (8.5 heard) | the Hindi dictation | "तो लॉन्च के लिए हमें अभी भी लैंडिंग पेज पूरा करना है, डेमो वीडियो रिकॉर्ड करना है, और बीटा यूज़र्स को ईमेल भेजना है। चलो गुरुवार को करते हैं, नहीं, शुक्रवार को।" (So for the launch we still need to finish the landing page, record the demo video, and email the beta users. Let's do it on Thursday, no, on Friday.) |
| vo-07 | 83.2 | 1.36 | before the Arabic dictation | "Or in Arabic." |
| dict-ar | 84.7 | 5.38 | the Arabic dictation (FLEURS) | "بإمكانك أن ترى الأهرام في الظلام وفي صمت قبل أن يبدأ العرض." (You can see the pyramids in the dark and in silence before the show begins.) |
| vo-08 | 95.2 | 6.04 | privacy | "Your voice never leaves your computer. With AI formatting on, only the text goes to the model you picked." |
| vo-09 | 102.25 | 4.00 | the end card | "Mochi is free and open source, for Windows, Mac and Linux." |

The "You say" words appear when each is heard: Parakeet's word starts (`hyperframes transcribe`) for English, and for Hindi and Arabic the first half-second (quarter-second) slice of the clip in which Mochi's own engine hears the word. Fillers are shown dimmer, and the day taken back is struck through as the voice takes it back.

The Hindi dictation is shortened in the film, not in Mochi. Its sound plays 0 to 4.05 s of the recording, then a 0.1 s dip (the screen darkens for 3 frames, as in the first scene), then the recording from 9.68 s to its end: 8.5 s heard of 14.03. Both cuts sit in the phone's digital silence between phrases. The words said in the part skipped, "डेमो वीडियो रिकॉर्ड करना है, और बीटा यूज़र्स को ईमेल भेजना है।" (record the demo video, and email the beta users), are on screen when the dip ends. Mochi got the whole recording, so the text it wrote and the wait after the key is let go are the measured ones below.

## What Mochi wrote, and the waits

The film can't show a live dictation on the recording laptop (no screen capture, no scripted key presses there), so each recording was run through Mochi the way the app runs a held key, and the dictation scenes show exactly what came out, after exactly the measured wait, in real time:

- The wait's first part is the engine. `mochi-engine stream PACK CLIP --chunk 500` feeds the clip at real-time pace in 500 ms chunks, as the app streams the microphone while the key is held, and prints how long after the clip's end the text was ready. Median of 3 runs.
- The second part is the AI call. `mochi try CLIP` runs the clip through the engine, the rewrite and AI formatting (IFM, `Jais-3-MoVA-36B-A4B`, over the network), and prints the AI call's time. The film uses the run with the median AI time of 7, and that run's text. The rewrite and the paste are not timed on their own and not added.
- Laptop: HP Laptop 14s, Core i5-1235U, 16 GB, Windows 11, CPU only. The History entries the film shows come from these runs; their app and per-dictation timings are left empty, because no live dictation was measured.

| Dictation | Engine after the clip ends (3 runs) | AI call (7 runs) | Wait shown | Text Mochi wrote |
| --- | --- | --- | --- | --- |
| English, 13.85 s | 2182, 2231, 2696 ms | 1062 to 2927 ms, median 1373 | 3.604 s | For the launch, we still need to: / - finish the landing page / - record the demo video / - email the beta users / Let's do it on Friday. |
| Hindi, 14.03 s | 2857, 3023, 3073 ms | 3106 to 6165 ms, median 4049 | 7.072 s | तो लॉन्च के लिए हमें अभी भी: / - लैंडिंग पेज पूरा करना / - डेमो वीडियो रिकॉर्ड करना / - बीटा यूज़र्स को ईमेल भेजना / चलो शुक्रवार को करते हैं। |
| Arabic, 5.38 s | 968, 1047, 1061 ms | 950 to 1326 ms, median 1058 | 2.105 s | بإمكانك أن ترى الأهرام في الظلام وفي صمت قبل أن يبدأ العرض. |

The English runs all wrote the same list (two capitalised the items). The Hindi runs wrote five different texts, all ending on शुक्रवार; the film shows the median run's. The Arabic runs all wrote the same sentence. In every streamed run the engine reported 0 of 1 pieces decoded before the clip ended: each clip was one piece, decoded after the key was let go. These are simulations of a live dictation, not live measurements; [docs/METRICS.md](../docs/METRICS.md) lists them as such.

## Cleaning

The originals are phone recordings (AAC, 192 kbps, 48 kHz), one take per file, with digital silence in the pauses from the phone's own noise gate. None clipped. Next to two reference voices they were boomy at 100 to 160 Hz and thin at 0.8 to 2 kHz. A first chain, with a fast compressor and a presence boost, lifted 2 to 5 kHz by 4.5 dB against the body of the voice, which is what made it sound rough; it was replaced by this one, in FFmpeg:

1. Trim to the speech (20 ms energy frames), with 0.12 s before and 0.30 s after a narration line, 0.25 s and 0.40 s around a dictation. `vo-06 and 7` held two lines and was split at its widest gap; vo-05 was split at its pause (1.80 s) into vo-05a and vo-05b so the English dictation can play between them, and each half was levelled on its own.
2. 90 Hz high-pass; −4 dB at 125 Hz (the boom); +2.5 dB, wide (Q 0.7), at 1.3 kHz (clarity); −1.5 dB at 3.8 kHz.
3. FFT denoise only where the noise under speech was above −50 dB: that was dict-hi alone (−47 dB). On quieter files it softened plosives, such as the P of "Pick".
4. 2:1 compression from −24 dB, with a 25 ms attack (slow enough not to push consonants forward) and a 250 ms release.
5. 30 ms fade in, 80 ms fade out.
6. Gain to −19 LUFS integrated (EBU R128), through a fast limiter at −2 dBFS where a peak needed it (3.0 dB on dict-en at most, 0 on most files), then measured again and corrected. No automatic gain riding. The files are mono, and the film's stereo mix plays a mono file on both channels, +3 LU: each voice lands at −16 LUFS in the film.

The FLEURS Arabic voice got the same dynamics and gain but no EQ: it is another voice, and already clean. Against the first chain, measured relative to 250 Hz to 2 kHz: the boom is about 5 dB lower, 3 to 5 kHz 3 to 4 dB lower, sibilance 3 dB lower, and 0.8 to 1.6 kHz 1 to 1.6 dB higher. Mochi's engine writes the same text from the new files as from the old.

| File | LUFS | True peak (dBTP) | Denoised |
| --- | --- | --- | --- |
| dict-en | −19.1 | −2.0 | no |
| dict-hi | −19.0 | −2.8 | yes |
| dict-ar | −19.1 | −1.9 | no |
| vo-02, vo-03, vo-04 | −19.0 | −2.0 | no |
| vo-01, vo-07, vo-08, vo-09 | −19.0 | −2.3 to −2.9 | no |
| vo-05a, vo-05b, vo-06 | −19.0 | −3.4 to −4.5 | no |

The film's copies are 48 kHz, 16-bit mono FLAC in [windows/assets/voice/](windows/assets/voice/). The originals and the 24-bit masters stay outside git.

## Around the voice

- **Mochi's cues.** When the key goes down and when it is let go, the film plays the two short tones the app itself plays ([app/win_input.c](../app/win_input.c), `tb_make_cue`: 70 ms, rising 660 to 990 Hz, then falling back). [windows/assets/sfx/](windows/assets/sfx/) holds them, made the same way at 48 kHz.
- **Music.** A four-bar phrase of a HeyGen catalog track, looped to the film's length ([README.md](README.md#music) says how to fetch and rebuild it; it is not in git). It sits at 0.45 in the gaps and during the waits, and ducks to 0.135 under every voice: 0.25 s down before a line, 0.6 s back up after it.

## Replacing a line

Record it in a quiet room, at the same spot and distance as before, and run it through the chain above (or match it to −19 LUFS mono with its peaks under −1.5 dBTP). Replace its FLAC, then set its `data-start` and `data-duration` in `windows/index.html`, and move the music's dip for it (the `data-automation` points on `a-music`). A caption that should follow the voice is in that scene's file in `windows/compositions/`, with its own `data-start`. A new dictation also needs its engine and AI runs, its text in the History renders, and its measured wait in the scene's `R` and `W`.
