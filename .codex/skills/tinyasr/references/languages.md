# tinyasr language packs and codes

Download from `https://huggingface.co/TelegramMessenger/TinyASR/resolve/main/models/<file>`.
Gunzip `.gz` files before loading. Pass **one** code from the Codes column.

Always also fetch:

- `silero_vad.onnx.gz`
- `tinylid.bin.gz` when the language is unknown
- `tinypar.tpar.gz` when paragraph breaks are wanted

| Pack file | Codes | Languages |
| --- | --- | --- |
| `en-ru-uk.tzf.gz` | `en`, `ru`, `uk` | English, Russian, Ukrainian |
| `en-es-it-pt.tzf.gz` | `es`, `it`, `pt` | Spanish, Italian, Portuguese |
| `en-fa.tzf.gz` | `en`, `fa` | English, Persian (alternate Persian/English pack) |
| `en-km.tzf.gz` | `en`, `km` | English, Khmer |
| `hi-mr-ur.tzf.gz` | `hi`, `hi-Deva`, `mr`, `mr-Deva`, `ur` | Hindi, Marathi, Urdu |
| `fr-de.tzf.gz` | `fr`, `de` | French, German |
| `ar.tzf.gz` | `ar` plus dialect codes such as `ar-EG`, `ar-Levantine`, `ar-Gulf` | Arabic |
| `zh.tzf.gz` | `zh-Hans`, `zh-Hant` | Chinese |
| `ja.tzf.gz` | `ja`, `ja-Hira`, `ja-Kana` | Japanese |
| `ta-te-kn-ml.tzf.gz` | `ta`, `te`, `kn`, `ml` | Tamil, Telugu, Kannada, Malayalam |
| `tr-az.tzf.gz` | `tr`, `az` | Turkish, Azerbaijani |
| `id-ms.tzf.gz` | `id`, `ms` | Indonesian, Malay |
| `pl-cs-sk.tzf.gz` | `pl`, `cs`, `sk` | Polish, Czech, Slovak |
| `th-lo.tzf.gz` | `th`, `lo` | Thai, Lao |
| `vi.tzf.gz` | `vi` | Vietnamese |
| `ko.tzf.gz` | `ko` | Korean |
| `fa.tzf.gz` | `fa` | Persian |
| `yue.tzf.gz` | `yue` | Cantonese |
| `bn.tzf.gz` | `bn` | Bengali |
| `gu-bn-pa-si-or-as.tzf.gz` | `gu`, `bn`, `pa`, `si`, `or`, `as` | Gujarati, Bengali, Punjabi, Sinhala, Odia, Assamese |
| `nl-sv-no-da-is-af.tzf.gz` | `nl`, `sv`, `no-Bokmal`, `no-Nynorsk`, `da`, `is`, `af` | Dutch, Swedish, Norwegian, Danish, Icelandic, Afrikaans |
| `bg-sr-hr-bs-sl-mk.tzf.gz` | `bg`, `sr`, `sr_latn`, `hr`, `bs`, `sl`, `mk` | Bulgarian, Serbian, Croatian, Bosnian, Slovenian, Macedonian |
| `ro-sq.tzf.gz` | `ro`, `sq` | Romanian, Albanian |
| `hu-fi-et.tzf.gz` | `hu`, `fi`, `et` | Hungarian, Finnish, Estonian |
| `kk-ky.tzf.gz` | `kk`, `ky` | Kazakh, Kyrgyz |
| `ka-hy.tzf.gz` | `ka`, `hy` | Georgian, Armenian |
| `ku.tzf.gz` | `ku-Kurmanji`, `ku-Sorani` | Kurdish |
| `lt-lv.tzf.gz` | `lt`, `lv` | Lithuanian, Latvian |
| `tt-ba.tzf.gz` | `tt`, `ba` | Tatar, Bashkir |
| `uz.tzf.gz` | `uz-Latn`, `uz-Cyrl`, `uz-Latin-Russian` | Uzbek |
| `mn.tzf.gz` | `mn` | Mongolian |
| `tg.tzf.gz` | `tg` | Tajik |
| `tk.tzf.gz` | `tk` | Turkmen |
| `be.tzf.gz` | `be` | Belarusian |
| `el.tzf.gz` | `el` | Greek |
| `my.tzf.gz` | `my` | Burmese |
| `am.tzf.gz` | `am` | Amharic |
| `he.tzf.gz` | `he` | Hebrew |

After load, trust `tinyasr_lang` / `Models::langs` over this table if a code differs. The model file is the source of truth.

English is in `en-ru-uk`. Spanish/Italian/Portuguese use `en-es-it-pt` even though that pack name includes `en`. Confirm with `Models::langs` after loading.

For Norwegian, Uzbek, Kurdish, Chinese, Japanese, and Serbian, pass the script or variant code, not only the base language.
