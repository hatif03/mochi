# Voiceover

A draft script timed to the 37-second cut. Every line is optional. The captions already carry the story, so say a line only where a voice helps, and leave the rest silent. The Mac cut will move some windows: time them against its render.

Read calmly, at about 2.5 words a second. Stay inside each window. The voice can say more or less than the caption under it, but must never contradict it.

| # | Window (s) | On screen | Caption | Line |
| --- | --- | --- | --- | --- |
| 1 | 0.5 to 3.0 | The bar opens over an empty notes window | Hold Ctrl + Win and talk | "Hold a key and just talk." |
| 2 | 3.6 to 6.5 | Let go; the list lands at 6.8 | Let go. Mochi types it | "Let go, and Mochi types it for you." |
| 3 | 7.2 to 9.6 | The list, close | Spoken lists come out as lists | "Say a list, get a list." |
| 4 | 10.5 to 13.5 | Setup: Welcome, then Languages | Set up once: pick your languages | "Setup takes a minute. Pick your languages," |
| 5 | 13.9 to 16.0 | The download | 40 MB once. Then it works offline | "download once, then it's offline." |
| 6 | 16.4 to 18.6 | The talk key check | Check your talk key | "check your talk key," |
| 7 | 19.0 to 21.3 | Try: holding the key | Try it before setup ends | "and try it before you're done." |
| – | 21.4 to 23.4 | The wait after letting go, in real time | none | Silence. Let the wait play. |
| 8 | 23.7 to 27.2 | The cleaned sentence, close | Say "period", get a period | "Say 'period', and you get one. Filler words drop out." |
| 9 | 28.1 to 31.0 | Home: "Audio sent to a server: 0 bytes" | Your audio stays on your computer | "And your audio never leaves your computer." |
| 10 | 32.0 to 36.5 | The end card | Mochi, private dictation for Windows and Mac | "Mochi. Free, open source, for Windows and Mac." |

Keep out of the voice what the film can't show: speed ("instant", "faster than"), a release-to-paste time, and Mac speed until [docs/METRICS.md](../docs/METRICS.md) has a row from a real Mac.

## Recording

- WAV, 48 kHz, 24-bit, mono, in a quiet room. Record each line two or three times.
- Edit the takes into one file that starts at 0 s and runs the full 37 s, with each line inside its window. For the web, aim for about −16 LUFS integrated, with peaks under −1 dBTP.
- Save it as `film/<cut>/assets/vo.wav`. In that cut's `index.html`, uncomment the `<audio id="vo">` line, run `npm run check`, then render.
- You can also place lines one by one instead of as one file. Give each its own element and start time, for example `<audio id="vo-3" src="assets/vo-3.wav" data-start="7.2" data-duration="2.4" data-track-index="2"></audio>`.

The site plays the film muted, and GitHub can't autoplay it at all. The voice is heard only by people who turn the sound on, or in a copy made for video sites, so keep the captions either way.
