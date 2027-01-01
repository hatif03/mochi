# Contributing to Mochi

Thanks for helping. Mochi is local-first dictation in Blood. Read [docs/AGENT_HANDOFF.md](docs/AGENT_HANDOFF.md) and [docs/PRD.md](docs/PRD.md) before a large change.

## Ground rules

- Be respectful. See [CODE_OF_CONDUCT.md](CODE_OF_CONDUCT.md).
- Do not open pull requests that add malware, credential stealers, miners, unexpected network calls, or obfuscated binaries.
- Do not commit secrets, tokens, `.env` files, model weights, or personal recordings.
- Do not paste Wispr Flow private APIs, tokens, or reverse-engineered secrets.
- Keep the shipping app in Blood. Load `.agents/skills/blood/SKILL.md` before editing `.blood` files.
- Record every new speed, RAM, size, or accuracy number in [docs/METRICS.md](docs/METRICS.md) with the full machine spec.

## Setup for development

Windows: Blood 0.0.28, Clang 16+, MSVC, Windows SDK.

macOS: Apple Silicon, Blood 0.0.28, Xcode command line tools. See [docs/MAC.md](docs/MAC.md).

```powershell
$env:PATH = "$env:LOCALAPPDATA\Programs\Blood\bin;C:\Program Files\LLVM\bin;" + $env:PATH
cd engine
blood check
blood build --release -o mochi-engine
cd ..\app
blood check
blood test
blood build --release -o mochi
```

Avatar changes must pass:

```sh
node .agents/skills/generate-avatar/scripts/validate.mjs --strict assets/avatar/mochi.json
```

## Pull requests

1. Fork and branch from `main`.
2. Keep the change focused.
3. Run `blood check`, `blood test`, and `blood lint` in `app/`, and `blood check` in `engine/`.
4. Update docs if behavior, install, or metrics changed.
5. Fill in the pull request template.

What happens next:

- A maintainer approves the CI run on your pull request. Workflows from forks don't start on their own.
- `ci (windows)` and `ci (macos)` must pass. Changes to `engine/` also run the benchmarks; those numbers come from shared VMs and don't block a merge.
- A code owner reviews. Pushing again after an approval asks for a fresh review.
- Nobody pushes to `main` directly, maintainers included.

Maintainers may refuse a change that weakens local-first privacy, adds telemetry by default, or ships an unexplained binary.

## Reporting bugs

Open a GitHub issue with OS, CPU, RAM, Blood version, the command, and the transcript or error. Do not attach other people's audio.

Security reports go through [SECURITY.md](SECURITY.md), not a public issue.
