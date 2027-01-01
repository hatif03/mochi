# Install Mochi

You do not need to clone the repo or install a compiler.

## Windows

1. Download `mochi-windows-x64.zip` from [GitHub Releases](https://github.com/hatif03/mochi/releases).
2. Check the SHA-256 against `SHA256SUMS.txt` on that same release.
3. Unzip the folder.
4. Double-click `Start Mochi.bat` or `mochi.exe`. To add languages later, click **Languages** in the home window, or run `Start Setup.bat`.
5. On first launch, download helpers and add a language. English is in the `en-ru-uk` pack.
6. Hold **Ctrl+Win**, speak, release. Esc cancels.

Windows may warn that the app is unsigned. Only run a zip that came from the official Releases page.

## Mac (Apple Silicon)

1. Download `mochi-macos-arm64.tar.gz` from [GitHub Releases](https://github.com/hatif03/mochi/releases).
2. Check the SHA-256 against `SHA256SUMS.txt`.
3. Unpack, then open `Start Mochi.command`.
4. If macOS blocks the app, run `xattr -cr` in the unpacked folder. These builds are not notarized yet.
5. Allow Microphone and Accessibility.
6. Hold **Control+Option**, speak, release.

Intel Macs are not supported.

## After install

- Languages: add more TinyASR codes from the setup window
- Dictionary: keep a spelling, or replace a spoken word
- Literal: paste the raw transcript
- Undo rewrite: restore the raw transcript to the clipboard

Audio stays on the machine. Models download from Hugging Face `TelegramMessenger/TinyASR` when you add a language.
