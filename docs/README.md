# Mochi documentation

This folder is the product memory for Mochi. Read it before changing speech, UI, runtime, or claims about speed.

| File | What it is |
| --- | --- |
| [PRD.md](PRD.md) | Product requirements for the open-source Wispr Flow alternative |
| [ARCHITECTURE.md](ARCHITECTURE.md) | System design: Blood app, TinyASR models, rewrite, insert |
| [RUNTIME.md](RUNTIME.md) | Windows and Apple Silicon execution plan |
| [LANGUAGES.md](LANGUAGES.md) | Setup catalog of TinyASR packs and codes |
| [TINYASR_BLOOD.md](TINYASR_BLOOD.md) | Starting Blood port study, and the gaps the Mochi engine closes |
| [PACK_CENSUS.json](PACK_CENSUS.json) | TinyASR pack headers: TZF version, languages, LSTM, EOU, joiner ids |
| [OSS_RESEARCH.md](OSS_RESEARCH.md) | Handy, VoiceInk, OpenWhispr, and local-clone notes |
| [METRICS.md](METRICS.md) | Hard numbers ledger. Append every new measurement here |
| [AGENT_HANDOFF.md](AGENT_HANDOFF.md) | What already happened, what to do next, and how to resume |
| [AVATAR.md](AVATAR.md) | Canonical Mochi avatar JSON and validation command |
| [INSTALL.md](INSTALL.md) | Download and first launch without cloning |
| [MAC.md](MAC.md) | Apple Silicon build, run, and debug checklist |

Avatar files live in `assets/avatar/`.

Skills that must be loaded for implementation:

- Blood: `.agents/skills/blood/SKILL.md`
- tinyasr: `.agents/skills/tinyasr/SKILL.md`
- Avatar: `.agents/skills/generate-avatar/SKILL.md`
