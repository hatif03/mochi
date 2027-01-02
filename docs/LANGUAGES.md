# Language setup catalog

Source of truth for codes: `.agents/skills/tinyasr/references/languages.md`. After a pack loads, trust the pack language list (`Models::langs` / Blood equivalent) if it differs.

TinyASR covers 75 languages and script variants. tinylid covers 78 languages. Mochi setup lists every pack below so the user can navigate and add languages.

Rules:

- One code per session
- Gunzip `.tzf.gz` before load
- Always install `silero_vad.onnx`
- Install `tinylid.bin` if Auto language is offered
- Install `tinypar.tpar` for paragraph breaks
- Prefer script variants when they exist

Download helper:

```
python .agents/skills/tinyasr/scripts/fetch_models.py --pack <pack> --out models
```

Blood setup (from `app/` after `blood build --release -o mochi`):

```
.\mochi.exe fetch <pack-or-code>
.\mochi.exe helpers
.\mochi.exe
```

Hugging Face: `https://huggingface.co/TelegramMessenger/TinyASR/resolve/cff162d1ec1a8cd3bd18ad1ac893c5718f9a4f98/models/<file>`, one fixed commit. Mochi checks each download against the SHA-256 in [app/catalog.blood](../app/catalog.blood) before it unpacks it. To move to a newer commit, change `HF_BASE` in [app/fetch.blood](../app/fetch.blood) and take the hashes from `https://huggingface.co/api/models/TelegramMessenger/TinyASR/tree/COMMIT/models?expand=true` (each file's `lfs.oid`).

## Packs and codes

| Pack | Codes | Languages |
| --- | --- | --- |
| `en-ru-uk` | `en`, `ru`, `uk` | English, Russian, Ukrainian |
| `en-es-it-pt` | `en`, `es`, `it`, `pt` | English, Spanish, Italian, Portuguese |
| `en-fa` | `en`, `fa` | English, Persian (alternate pack) |
| `en-km` | `en`, `km` | English, Khmer |
| `hi-mr-ur` | `hi`, `hi-Deva`, `mr`, `mr-Deva`, `ur` | Hindi, Marathi, Urdu |
| `fr-de` | `fr`, `de` | French, German |
| `ar` | `ar`, plus dialect codes such as `ar-EG`, `ar-Levantine`, `ar-Gulf` | Arabic |
| `zh` | `zh-Hans`, `zh-Hant` | Chinese |
| `ja` | `ja`, `ja-Hira`, `ja-Kana` | Japanese |
| `ta-te-kn-ml` | `ta`, `te`, `kn`, `ml` | Tamil, Telugu, Kannada, Malayalam |
| `tr-az` | `tr`, `az` | Turkish, Azerbaijani |
| `id-ms` | `id`, `ms` | Indonesian, Malay |
| `pl-cs-sk` | `pl`, `cs`, `sk` | Polish, Czech, Slovak |
| `th-lo` | `th`, `lo` | Thai, Lao |
| `vi` | `vi` | Vietnamese |
| `ko` | `ko` | Korean |
| `fa` | `fa` | Persian |
| `yue` | `yue` | Cantonese |
| `bn` | `bn` | Bengali |
| `gu-bn-pa-si-or-as` | `gu`, `bn`, `pa`, `si`, `or`, `as` | Gujarati, Bengali, Punjabi, Sinhala, Odia, Assamese |
| `nl-sv-no-da-is-af` | `nl`, `sv`, `no-Bokmål`, `no-Nynorsk`, `da`, `is`, `af` | Dutch, Swedish, Norwegian, Danish, Icelandic, Afrikaans |
| `bg-sr-hr-bs-sl-mk` | `bg`, `sr`, `sr_latn`, `hr`, `bs`, `sl`, `mk` | Bulgarian, Serbian, Croatian, Bosnian, Slovenian, Macedonian |
| `ro-sq` | `ro`, `sq` | Romanian, Albanian |
| `hu-fi-et` | `hu`, `fi`, `et` | Hungarian, Finnish, Estonian |
| `kk-ky` | `kk`, `ky` | Kazakh, Kyrgyz |
| `ka-hy` | `ka`, `hy` | Georgian, Armenian |
| `ku` | `ku-Kurmanji`, `ku-Sorani` | Kurdish |
| `lt-lv` | `lt`, `lv` | Lithuanian, Latvian |
| `tt-ba` | `tt`, `ba` | Tatar, Bashkir |
| `uz` | `en`, `uz-Latn`, `uz-Latin-Russian`, `uz-Cyrl` | English, Uzbek |
| `mn` | `mn` | Mongolian |
| `tg` | `tg` | Tajik |
| `tk` | `tk` | Turkmen |
| `be` | `be` | Belarusian |
| `el` | `el` | Greek |
| `my` | `my` | Burmese |
| `am` | `am` | Amharic |
| `he` | `he` | Hebrew |

38 packs.

## On this machine today

| File | Bytes | Confirmed langs |
| --- | --- | --- |
| `models/en-ru-uk.tzf` | 38,257,705 | `en`, `ru`, `uk` |
| `models/hi-mr-ur.tzf` | 42,916,681 | `hi`, `hi-Deva`, `mr`, `mr-Deva`, `ur` |
| `models/zh.tzf` | 49,852,403 | `zh-Hans`, `zh-Hant` |
| `models/ja.tzf` | 43,302,166 | `ja`, `ja-Hira`, `ja-Kana` |
| `models/vi.tzf` | 41,179,177 | `vi` |
| `models/silero_vad.onnx` | 2,204,103 | shared |
| `models/tinylid.bin` | 4,443,098 | shared |
| `models/tinypar.tpar` | 809,036 | shared |

Smoke test 2027-01-01: both packs load; 1 s silence yields empty transcripts.

## Setup UX

1. Search by English name, native name, or code
2. Adding a language downloads its pack if missing
3. User picks a default code
4. Auto uses tinylid over installed codes only
5. Script pairs stay separate rows (`zh-Hans` and `zh-Hant`, `ja` and `ja-Hira`)

## Engine note

The Mochi engine selects `lang_embed` and joiner rows from `--lang`. After a pack loads, trust that pack's language list. Census: [PACK_CENSUS.json](PACK_CENSUS.json). See [TINYASR_BLOOD.md](TINYASR_BLOOD.md).
