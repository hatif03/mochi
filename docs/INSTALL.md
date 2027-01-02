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

## Linux (x86-64)

Needs a 64-bit Intel or AMD processor with AVX2, glibc 2.38 or later (Ubuntu 24.04, Debian 13, Fedora 39 or newer), PulseAudio or PipeWire, and Vulkan (Mesa provides it).

1. Download **[mochi-linux-x64.tar.gz](https://github.com/hatif03/mochi/releases/latest/download/mochi-linux-x64.tar.gz)**, unpack it, and run `sh mochi-linux-x64/install.sh`. It installs for your user: the app in `~/.local/share/mochi`, the `mochi` command in `~/.local/bin`, and an app menu entry. No root.
2. Allow the talk key and paste, once, then log out and back in:

   ```sh
   sudo usermod -aG input "$USER"
   echo 'KERNEL=="uinput", GROUP="input", MODE="0660", OPTIONS+="static_node=uinput"' | sudo tee /etc/udev/rules.d/60-mochi-uinput.rules
   sudo udevadm control --reload-rules && sudo udevadm trigger
   ```

   Linux has no shared way for an app to see a held key under Wayland, so Mochi reads the keyboard devices in `/dev/input` (read-only) and pastes with a virtual keyboard through `/dev/uinput`. Both need the `input` group. **Being in that group lets any program you run read every key you press**, not just Mochi, so do this only on a computer where you trust what you run. Mochi acts on its talk key, Space, Esc, Z and X, and stores no keystrokes.
3. Install the clipboard tool for your session: `wl-clipboard` on Wayland, `xclip` on X11 (for example `sudo apt install wl-clipboard xclip`).
4. Open Mochi and follow the setup. Hold **Right Ctrl** in any app, talk, let go. Ctrl + Super and Caps Lock are in Settings; on GNOME, releasing Super can open Activities, and Caps Lock is switched back after each use.

Models, history and settings live in `~/.local/share/mochi/models`. There is no tray icon: right-click the bar to open the window; Settings has Quit. To remove Mochi, delete `~/.local/share/mochi`, `~/.local/bin/mochi`, `~/.local/share/applications/mochi.desktop` and, if you turned on start at login, `~/.config/autostart/mochi.desktop`.

Known gaps: terminals paste with Ctrl + Shift + V, so Mochi's Ctrl + V does not paste there; the paste key is sent by key position, so Dvorak and Colemak layouts get another letter; the AI key is kept in a file only your account can read (mode 0600), not a keyring; and on GNOME the desktop, not Mochi, places the bar. The Linux build is built and tested in CI and in WSL2 with fixtures; it has not been used on a physical Linux desktop by the maintainers yet. Reports are welcome in [issues](https://github.com/hatif03/mochi/issues).

## Update

**Settings → About → Check for updates** asks GitHub for the newest release. Mochi never checks on its own, and the request carries nothing about you or your computer. Languages, history, dictionary and settings stay through an update on every platform.

- **Windows, installed:** when a newer version is out, choose **Update to** it. Mochi downloads `Mochi-Setup-x64.exe`, keeps it only if its SHA-256 is the one GitHub lists for that file, runs it over this copy, and quits. The installer opens the new Mochi when it is done. Installing a downloaded `Mochi-Setup-x64.exe` yourself does the same: it closes a running Mochi first.
- **Windows, portable:** quit Mochi, then unzip the new `mochi-windows-x64.zip` over the old folder. Keep its `models` folder.
- **Mac:** quit Mochi from its menu bar icon, open the new dmg, drag **Mochi** to **Applications**, and choose **Replace**. It is not notarized, so choose **Open Anyway** again. Because it is not signed with a Developer ID either, macOS may take the new copy for a new app. If the talk key or paste stops working, remove Mochi from **Accessibility** and **Input Monitoring** with **−**, then add it back.
- **Linux:** quit Mochi (Settings → Quit Mochi), unpack the new `mochi-linux-x64.tar.gz` and run its `install.sh`. The `input` group and udev rule from step 2 stay.

Mochi 0.3.0 has no update button. To leave 0.3.0, install the newest version by hand, over the old one, as above. Later versions have the button.

## After install

- **Languages:** add packs from the Languages page; one language is the default at a time.
- **Dictionary:** words to keep spelled your way, and "when I say this, write that" replacements.
- **Settings:** talk key preset, "paste exactly what I said" (skips the cleanup), how long to keep history (off, 1, 7 or 30 days, forever), the Mochi bar, the start and stop tone, start at sign-in.

Audio stays on the computer. The only downloads are the packs you pick, from Hugging Face `TelegramMessenger/TinyASR`, and updates from GitHub when you ask for them. If you turn on AI formatting, the text of each dictation (never the audio) also goes to the model server you chose.
