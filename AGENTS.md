# Agent skills in this repo

Product work starts at [docs/AGENT_HANDOFF.md](docs/AGENT_HANDOFF.md) and [docs/PRD.md](docs/PRD.md). Record every new hard number in [docs/METRICS.md](docs/METRICS.md). Every benchmark row must name the machine: host, OS, CPU or chip, RAM, GPU if used, Blood version, and Clang version. Attach a screenshot of the machine and of RAM use when the measurement is local. Reuse [assets/avatar/mochi.json](assets/avatar/mochi.json).

This repository publishes three Agent Skills in the open `SKILL.md` format. Canonical copies live in `.agents/skills/`.

| Skill | Use when |
| --- | --- |
| `generate-avatar` | The user wants an Open Bot Avatar: one SVG silhouette plus eyes, as compact JSON |
| `blood` | The task touches Blood (`.blood`, `package.blood`, `blood` CLI, Blood diagnostics) |
| `tinyasr` | The task needs on-device speech-to-text, TinyASR models, tinylid, or the tinyasr C/Rust API |

## Discovery paths

Agents should load the skill that matches the task. These mirrors all point at the same folders:

- `.agents/skills/<name>/SKILL.md` — Codex, Cursor, Devin, Copilot, Gemini CLI, OpenCode
- `.claude/skills/<name>/SKILL.md` — Claude Code
- `.cursor/skills/<name>/SKILL.md` — Cursor
- `.codex/skills/<name>/SKILL.md` — older Codex installs
- `.devin/skills/<name>/SKILL.md` — Devin
- `.github/skills/<name>/SKILL.md` — GitHub Copilot

When a skill triggers, read that skill's `SKILL.md` first and follow it. Do not invent Blood syntax, avatar geometry, or tinyasr call sequences from memory.

## Local helpers

- Avatar validation: `node .agents/skills/generate-avatar/scripts/validate.mjs --strict <file.json>`
- tinyasr models: `python .agents/skills/tinyasr/scripts/fetch_models.py --pack en-ru-uk --out models`
- Blood: `blood` is installed at `%LOCALAPPDATA%\Programs\Blood\bin`. LLVM/Clang is at `C:\Program Files\LLVM\bin`. See the `blood` skill Install section if either is missing.
- This machine already has English (`models/en-ru-uk.tzf`) and Hindi (`models/hi-mr-ur.tzf`) packs plus `silero_vad.onnx`, `tinylid.bin`, and `tinypar.tpar`.
- Speech smoke test: `cargo run --release --manifest-path tools/tinyasr-smoke/Cargo.toml -- models`

Blood is early pre-alpha. tinyasr cryptography is unrelated; Blood cryptography and TLS are unaudited.
