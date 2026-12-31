# Mochi

Open-source, local-first dictation. Product requirements and agent handoff live in [docs/](docs/README.md). Start with [docs/PRD.md](docs/PRD.md) and [docs/AGENT_HANDOFF.md](docs/AGENT_HANDOFF.md). The canonical avatar is [assets/avatar/mochi.json](assets/avatar/mochi.json).

License: Apache-2.0. See [LICENSE](LICENSE) and [NOTICE](NOTICE). Speech engine sources live in [`engine/`](engine/). Starting Blood port referenced from [tinyasr.blood](https://github.com/mahimairaja/tinyasr.blood) by Mahimai Raja.

Local toolchain for an open-source, resource-efficient on-device dictation app:

- Blood 0.0.28 on `PATH` (`%LOCALAPPDATA%\Programs\Blood\bin`)
- LLVM/Clang 23 on `PATH` (`C:\Program Files\LLVM\bin`)
- tinyasr English pack `models/en-ru-uk.tzf` (`en`, `ru`, `uk`)
- tinyasr Hindi pack `models/hi-mr-ur.tzf` (`hi`, `hi-Deva`, `mr`, `mr-Deva`, `ur`)
- Shared helpers: `models/silero_vad.onnx`, `models/tinylid.bin`, `models/tinypar.tpar`

Confirm the speech stack:

```powershell
cargo run --release --manifest-path tools/tinyasr-smoke/Cargo.toml -- models
```

## Agent skills

Portable [Agent Skills](https://agentskills.io/specification) for:

- [Open Bot Avatar](https://github.com/DominikScholz/open-bot-avatar) → `generate-avatar`
- [Blood](https://blood-lang.org/) → `blood`
- [tinyasr](https://tinyasr.net/) → `tinyasr`

Any coding agent that reads `SKILL.md` can use them: Claude Code, Codex, Cursor, Devin, Copilot, Gemini CLI, and others.

## Layout

Canonical skills:

```
.agents/skills/generate-avatar/
.agents/skills/blood/
.agents/skills/tinyasr/
```

The same folders are mirrored for agents that only scan a vendor directory:

- `.claude/skills`
- `.cursor/skills`
- `.codex/skills`
- `.devin/skills`
- `.github/skills`

## Use

Open this folder in your agent, or copy/link the three skill directories into that agent's skills path.

User-level locations:

| Agent | Path |
| --- | --- |
| Shared / Codex / Cursor | `~/.agents/skills/<name>/` |
| Claude Code | `~/.claude/skills/<name>/` |
| Cursor | `~/.cursor/skills/<name>/` |
| Codex (legacy) | `~/.codex/skills/<name>/` |

Re-link or recopy after edits with `scripts/install-user-skills.ps1` on Windows or `scripts/install-user-skills.sh` on Unix.

## Try a skill

```bash
# Avatar
node .agents/skills/generate-avatar/scripts/validate.mjs --strict .agents/skills/generate-avatar/examples/watering-can.json

# tinyasr models for English and Hindi
python .agents/skills/tinyasr/scripts/fetch_models.py --pack en-ru-uk --out models
python .agents/skills/tinyasr/scripts/fetch_models.py --pack hi-mr-ur --out models
```

Blood needs the `blood` compiler on `PATH`. The `blood` skill has install commands for macOS, Linux, and Windows.

## Sources

- `generate-avatar` is the upstream Open Bot Avatar skill, with a bundled validator so it works outside that repo.
- `blood` is the upstream Blood skill from https://github.com/anomalyco/blood.
- `tinyasr` is written for agents from the tinyasr library docs, C headers, and model index. The library itself does not ship a `SKILL.md`.
