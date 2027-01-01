"""python film/bed.py SOURCE.wav OUT.flac [SECONDS]

Builds the Windows cut's music bed: the 16-beat phrase of the HeyGen catalog track (film/README.md, Music)
that starts at 0.740 s, 16 x 0.7796 s long, looped to the film's length. At each seam the previous copy's
own continuation fades into the next copy's start over 12 ms (equal power), so the beat grid never drifts.
Needs FFmpeg. The fades at the film's start and end are on the <audio> element, not here.
"""
import array
import math
import subprocess
import sys

RATE, START, PHRASE, FADE = 44100, 0.740, 16 * 0.7796, 0.012

src, out = sys.argv[1], sys.argv[2]
total = float(sys.argv[3]) if len(sys.argv) > 3 else 107.9

pcm = subprocess.run(["ffmpeg", "-v", "error", "-i", src, "-ac", "2", "-ar", str(RATE), "-f", "f32le", "-"],
                     capture_output=True, check=True).stdout
a = array.array("f")
a.frombytes(pcm)

s0, n, f = round(START * RATE), round(PHRASE * RATE), round(FADE * RATE)
assert len(a) >= 2 * (s0 + n + f), "the source is shorter than the phrase"
phrase = a[2 * s0: 2 * (s0 + n)]
tail = a[2 * (s0 + n): 2 * (s0 + n + f)]  # what would have played after the phrase
head = array.array("f", phrase)  # every copy after the first: the tail fades out as the phrase fades in
for i in range(f):
    g_in, g_out = math.sin(0.5 * math.pi * i / f), math.cos(0.5 * math.pi * i / f)
    for c in (0, 1):
        head[2 * i + c] = phrase[2 * i + c] * g_in + tail[2 * i + c] * g_out

want = round(total * RATE) * 2
bed = array.array("f", phrase)
while len(bed) < want:
    bed.extend(head)
del bed[want:]

subprocess.run(["ffmpeg", "-v", "error", "-y", "-f", "f32le", "-ar", str(RATE), "-ac", "2", "-i", "-",
                "-sample_fmt", "s16", out], input=bed.tobytes(), check=True)
