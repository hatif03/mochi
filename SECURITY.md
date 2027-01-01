# Security

## Supported versions

Security fixes land on `main` and on the latest GitHub Release.

## Report a vulnerability

Use GitHub private vulnerability reporting on [hatif03/mochi](https://github.com/hatif03/mochi/security/advisories/new). Do not file a public issue for a vulnerability.

Include:

- Affected version or commit
- OS and architecture
- Steps to reproduce
- Impact

We will acknowledge the report and work on a fix before any public write-up.

## What Mochi does with data

- Dictation audio stays on the machine
- Transcripts are pasted locally
- Language packs download over HTTPS from Hugging Face when the user adds a language
- There is no account and no default telemetry

## Download safety

Install only from [GitHub Releases](https://github.com/hatif03/mochi/releases) for this repository. Compare SHA-256 hashes in `SHA256SUMS.txt`.

Mochi Windows and Mac builds are currently unsigned. Treat a binary from any other site as untrusted.

## Repository protections

- `main` is the release branch
- Pull requests from forks run with read-only `contents` permission
- CI builds from source; it does not download third-party app binaries
- Secrets, model weights, and `.env` files stay out of git
- Do not commit executables. Releases attach the zips.

## Out of scope

Blood 0.0.28, TinyASR models, and Hugging Face hosting have their own security processes. Report Blood issues to the Blood project. Report model issues to TinyASR.
