# Test dictations spoken by Windows' built-in voice, offline, as 16 kHz mono 16-bit WAV in
# fixtures/_tts (ignored by git): structured speech for the rewrite rules, and a long clip for the
# streaming benchmark. A synthetic voice is cleaner than a person, so use these for checking
# behavior and relative timings, not accuracy.
# usage: powershell -File tools/tts_clips.ps1 [-out DIR]
param([string]$out = (Join-Path $PSScriptRoot "..\fixtures\_tts"))
Add-Type -AssemblyName System.Speech
$plan = "Now for the plan for next week. The design review moves to Wednesday afternoon, and the pricing page has to be ready before then. Legal still needs to read the new terms, so please send them the draft today. Support asked for a short note about the Monday delay, with the new date and what changed. After that, we will test the release on three laptops and one desktop, write down how long each step takes, and compare it with last month. If anything looks slower, open an issue with the numbers and the machine it ran on. Finally, the office is closed on Friday, so plan to finish the checklist by Thursday evening."
$clips = [ordered]@{
  "list-ordinal"    = "There are three things I need from you this week. First, finish the pricing page. Second, get legal to sign off. Third, tell support about the Monday slip."
  "list-cardinal"   = "Here is my grocery list. One, eggs. Two, milk. Three, bread."
  "not-a-list"      = "I have one cat and two dogs, and the first time I met them, my second thought was that we need a bigger place."
  "lines"           = "Hi Sam, new line, thanks for the notes. New paragraph. See you on Monday."
  "correction-time" = "Let's do coffee at 2, actually 3."
  "correction-day"  = "Let's move the review to Tuesday, no, Wednesday."
  # runs of cue words, in each order: the rules take a run as one cue
  "correction-actually-no" = "Let's meet Thursday, actually no, Friday."
  "correction-no-wait"     = "Book 2, no wait, actually 3 seats."
  "correction-sorry-no"    = "Call me at 2, sorry, no, 3."
  "correction-wait-no"     = "Move the launch to Monday, wait, no, Tuesday."
  # the same words up to "Friday": only the first is a correction
  "correction-no-friday"   = "Book Thursday, actually no, Friday."
  "not-a-correction-no"    = "Book Thursday, actually no Friday slots are left."
  "long"            = (Get-Content (Join-Path $PSScriptRoot "..\fixtures\para_long.txt") -Raw).Trim() + " " + $plan
}
New-Item -ItemType Directory -Force $out | Out-Null
$fmt = New-Object System.Speech.AudioFormat.SpeechAudioFormatInfo(16000, [System.Speech.AudioFormat.AudioBitsPerSample]::Sixteen, [System.Speech.AudioFormat.AudioChannel]::Mono)
$tts = New-Object System.Speech.Synthesis.SpeechSynthesizer
try {
  foreach ($name in $clips.Keys) {
    $wav = Join-Path $out "$name.wav"
    $tts.SetOutputToWaveFile($wav, $fmt)
    $tts.Speak($clips[$name])
    $tts.SetOutputToNull()
    Set-Content -Path (Join-Path $out "$name.txt") -Value $clips[$name] -Encoding utf8
    "{0,-16} {1,6:N1} s" -f $name, (((Get-Item $wav).Length - 44) / 32000)
  }
} finally { $tts.Dispose() }
# long-cut: the long clip cut near 60 s, in the middle of a word, so its last stretch of speech is
# still open at the end, as when the key comes up mid-sentence.
$b = [IO.File]::ReadAllBytes((Join-Path $out "long.wav"))
$d = 12
while ([Text.Encoding]::ASCII.GetString($b, $d, 4) -ne "data") { $d += 8 + [BitConverter]::ToInt32($b, $d + 4) }
$n = 2 * 964480
$ms = New-Object IO.MemoryStream
$w = New-Object IO.BinaryWriter($ms)
$w.Write([Text.Encoding]::ASCII.GetBytes("RIFF")); $w.Write([int](36 + $n)); $w.Write([Text.Encoding]::ASCII.GetBytes("WAVEfmt "))
$w.Write([int]16); $w.Write([int16]1); $w.Write([int16]1); $w.Write([int]16000); $w.Write([int]32000); $w.Write([int16]2); $w.Write([int16]16)
$w.Write([Text.Encoding]::ASCII.GetBytes("data")); $w.Write([int]$n); $w.Write($b, $d + 8, $n); $w.Flush()
[IO.File]::WriteAllBytes((Join-Path $out "long-cut.wav"), $ms.ToArray())
"{0,-16} {1,6:N1} s" -f "long-cut", ($n / 32000)
