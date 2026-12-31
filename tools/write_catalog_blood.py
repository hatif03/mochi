#!/usr/bin/env python3
"""Write app/catalog.blood from the pack census."""
import json
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
NAMES = {
    "en": "English", "ru": "Russian", "uk": "Ukrainian", "es": "Spanish", "it": "Italian",
    "pt": "Portuguese", "fa": "Persian", "km": "Khmer", "hi": "Hindi", "hi-Deva": "Hindi (Devanagari)",
    "mr": "Marathi", "mr-Deva": "Marathi (Devanagari)", "ur": "Urdu", "fr": "French", "de": "German",
    "ar": "Arabic", "zh-Hans": "Chinese (Simplified)", "zh-Hant": "Chinese (Traditional)",
    "ja": "Japanese", "ja-Hira": "Japanese (Hiragana)", "ja-Kana": "Japanese (Katakana)",
    "ta": "Tamil", "te": "Telugu", "kn": "Kannada", "ml": "Malayalam", "tr": "Turkish",
    "az": "Azerbaijani", "id": "Indonesian", "ms": "Malay", "pl": "Polish", "cs": "Czech",
    "sk": "Slovak", "th": "Thai", "lo": "Lao", "vi": "Vietnamese", "ko": "Korean",
    "yue": "Cantonese", "bn": "Bengali", "gu": "Gujarati", "pa": "Punjabi", "si": "Sinhala",
    "or": "Odia", "as": "Assamese", "nl": "Dutch", "sv": "Swedish", "no-Bokmål": "Norwegian Bokmål",
    "no-Nynorsk": "Norwegian Nynorsk", "da": "Danish", "is": "Icelandic", "af": "Afrikaans",
    "bg": "Bulgarian", "sr": "Serbian", "sr_latn": "Serbian (Latin)", "hr": "Croatian",
    "bs": "Bosnian", "sl": "Slovenian", "mk": "Macedonian", "ro": "Romanian", "sq": "Albanian",
    "hu": "Hungarian", "fi": "Finnish", "et": "Estonian", "kk": "Kazakh", "ky": "Kyrgyz",
    "ka": "Georgian", "hy": "Armenian", "ku-Kurmanji": "Kurdish (Kurmanji)",
    "ku-Sorani": "Kurdish (Sorani)", "lt": "Lithuanian", "lv": "Latvian", "tt": "Tatar",
    "ba": "Bashkir", "uz-Latn": "Uzbek (Latin)", "uz-Cyrl": "Uzbek (Cyrillic)",
    "uz-Latin-Russian": "Uzbek (Latin, Russian)", "mn": "Mongolian", "tg": "Tajik",
    "tk": "Turkmen", "be": "Belarusian", "el": "Greek", "my": "Burmese", "am": "Amharic",
    "he": "Hebrew",
}

def q(s: str) -> str:
    return '"' + s.replace("\\", "\\\\").replace('"', '\\"') + '"'

def dialect_name(code: str) -> str:
    if code in NAMES:
        return NAMES[code]
    if code.startswith("ar-"):
        return "Arabic (" + code[3:] + ")"
    return code

def main() -> None:
    packs = json.loads((ROOT / "docs" / "PACK_CENSUS.json").read_text(encoding="utf-8"))
    lines = [
        "/// TinyASR pack catalog for Mochi setup. Codes come from docs/PACK_CENSUS.json.",
        "namespace mochi",
        "",
        "pub struct Pack {",
        "    pub id: str",
        "    pub codes: Vec<str>",
        "    pub names: Vec<str>",
        "}",
        "",
        "pub fn catalog() -> Vec<Pack> {",
        "    let out: Vec<Pack> = []",
    ]
    for p in packs:
        codes = ", ".join(q(c) for c in p["langs"])
        names = ", ".join(q(dialect_name(c)) for c in p["langs"])
        lines.append(f'    out.push(Pack {{ id: {q(p["pack"])}, codes: [{codes}], names: [{names}] }})')
    lines += [
        "    out",
        "}",
        "",
        "pub fn pack_for(code: str) -> Option<str> {",
        "    for p in catalog() {",
        "        for c in p.codes { if c == code { return .Some(p.id.clone()) } }",
        "    }",
        "    .None",
        "}",
        "",
        "pub fn catalog_text() -> str {",
        "    let s = \"\"",
        "    for p in catalog() {",
        "        s.push(p.id)",
        "        s.push(\": \")",
        "        let first = true",
        "        for i in 0u64..p.codes.len() {",
        "            if !first { s.push(\", \") }",
        "            first = false",
        "            s.push(p.names[i])",
        "            s.push(\" (\")",
        "            s.push(p.codes[i])",
        "            s.push(\")\")",
        "        }",
        "        s.push(\"\\n\")",
        "    }",
        "    s",
        "}",
        "",
    ]
    (ROOT / "app" / "catalog.blood").write_text("\n".join(lines), encoding="utf-8")
    print("wrote app/catalog.blood", len(packs), "packs")

if __name__ == "__main__":
    main()
