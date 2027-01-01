# Install Mochi

You do not need to clone the repo or install a compiler. Every file is on [GitHub Releases](https://github.com/hatif03/mochi/releases/latest), next to `SHA256SUMS.txt`.

## Windows 10 and 11

Needs a 64-bit Intel or AMD processor with AVX2 (most PCs from 2015 on).

1. Download **Mochi-Setup-x64.exe**.
2. Optional: check it. In PowerShell, `Get-FileHash .\Mochi-Setup-x64.exe` should match its line in `SHA256SUMS.txt`. With the [GitHub CLI](https://cli.github.com), `gh attestation verify .\Mochi-Setup-x64.exe --repo hatif03/mochi` also proves that this repository's release workflow built the file.
3. Run it. It is not code-signed yet, so SmartScreen may say "Windows protected your PC": choose **More info**, then **Run anyway**. It installs for your user only, into `%LOCALAPPDATA%\Programs\Mochi`, with no admin prompt.
4. Mochi opens on its setup: pick languages, let them download (about 40 MB for the first one), check the microphone, try the key, dictate a sentence.
5. Hold **Caps Lock** in any app, talk, let go. **Esc** cancels. These are Wispr Flow's keys; Settings offers Ctrl + Win and Right Ctrl instead.

Closing the window keeps Mochi running in the tray, so the key keeps working; quit from the tray icon's menu or from Settings. To remove it: Settings → Apps → Installed apps → Mochi → Uninstall. That also deletes its models, history, dictionary and the sign-in entry.

**Portable instead:** download `mochi-windows-x64.zip`, unzip it anywhere you can write to, and run `Mochi.exe`. Models and history go into a `models` folder beside it; delete the folder to remove everything.

## Mac (Apple Silicon)

Needs an M1 or newer Mac with macOS 15 or later. Intel Macs are not supported.

1. Download **Mochi-macos-arm64.dmg**, open it, and drag **Mochi** to **Applications**. Optional: `shasum -a 256 Mochi-macos-arm64.dmg` should match `SHA256SUMS.txt`, and `gh attestation verify Mochi-macos-arm64.dmg --repo hatif03/mochi` should pass.
2. Open Mochi. It is not notarized yet, so macOS stops the first launch: open **System Settings → Privacy & Security**, scroll to the message about Mochi, choose **Open Anyway**, and confirm. (Or, in Terminal: `xattr -dr com.apple.quarantine /Applications/Mochi.app`.)
3. Allow the **Microphone** when asked. Allow **Accessibility** (and **Input Monitoring** if macOS asks) in Privacy & Security, so Mochi can see the talk key and paste.
4. Follow the setup, then hold **fn** in any app, talk, let go. So that fn does not also open the emoji picker, set **System Settings → Keyboard → "Press 🌐 key to"** to **Do Nothing**. Settings offers Control + Option and Right Command instead.

Models, history and settings live in `~/Library/Application Support/Mochi/models`. To remove Mochi, quit it from its menu bar icon, delete `/Applications/Mochi.app` and that folder, and remove `~/Library/LaunchAgents/dev.mochi.app.plist` if you turned on "Start Mochi when I sign in".

The Mac build is built and smoke-tested on GitHub's Mac runners; it has not been run on a physical Mac by the maintainers yet. Reports are welcome in [issues](https://github.com/hatif03/mochi/issues).

## After install

- **Languages:** add packs from the Languages page; one language is the default at a time.
- **Dictionary:** words to keep spelled your way, and "when I say this, write that" replacements.
- **Settings:** talk key preset, "paste exactly what I said" (skips the cleanup), how long to keep history (off, 1, 7 or 30 days, forever), the Mochi bar, the start and stop tone, start at sign-in.

Audio stays on the computer. The only downloads are the packs you pick, from Hugging Face `TelegramMessenger/TinyASR`.
