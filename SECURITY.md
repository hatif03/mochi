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
- Language packs download over HTTPS from Hugging Face when the user adds a language, from one fixed commit of `TelegramMessenger/TinyASR`. Each file must match the SHA-256 that `app/catalog.blood` (or `app/fetch.blood`, for the shared files) gives for it, or it is not saved
- Updates: only when the user chooses Check for updates (Settings → About), Mochi asks `api.github.com` for this repository's latest release. On an installed Windows copy, Update downloads that release's `Mochi-Setup-x64.exe` from a URL Mochi builds from the version number, and runs it only if its SHA-256 matches the digest GitHub lists for it
- There is no account and no default telemetry

## Download safety

Install only from [GitHub Releases](https://github.com/hatif03/mochi/releases) for this repository. Compare SHA-256 hashes in `SHA256SUMS.txt`.

Every release file from v0.2.0 on also has a signed build attestation. With the [GitHub CLI](https://cli.github.com):

```sh
gh attestation verify Mochi-Setup-x64.exe --repo hatif03/mochi
```

A pass means the file was built by this repository's release workflow from a release tag, and was not changed after.

Mochi Windows and Mac builds are not code-signed yet. Treat a binary from any other site as untrusted.

## Repository protections

- `main` is the release branch. It changes only through pull requests. A merge needs a code owner's approval of the latest push, passing `ci (windows)` and `ci (macos)` checks, and resolved review threads. Force pushes and deleting `main` are blocked. The maintainer can merge their own pull request without a second reviewer, but can't push to `main` directly.
- Release tags (`v*`) build and publish the downloads. Only repository admins can create, move, or delete them.
- Workflows get a read-only token. Only the release job that publishes can write, and only to create the release and its attestations.
- Workflows from outside contributors wait for a maintainer to approve them before they run.
- Actions are pinned to full commit SHAs. Only GitHub's own actions and `softprops/action-gh-release` may run. Dependabot proposes updates weekly, skipping releases less than 7 days old.
- Secret scanning with push protection, Dependabot alerts, and CodeQL (workflows, Python, JavaScript) are on.
- CI builds from source; it does not download third-party app binaries. The Blood toolchain is checked against its published SHA-256.
- Secrets, model weights, and `.env` files stay out of git
- Do not commit executables. Releases attach the zips.

## Out of scope

Blood 0.0.28, TinyASR models, and Hugging Face hosting have their own security processes. Report Blood issues to the Blood project. Report model issues to TinyASR.
