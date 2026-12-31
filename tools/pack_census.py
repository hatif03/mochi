#!/usr/bin/env python3
"""Inspect TinyASR pack headers. Uses local .tzf files when present, else HTTP Range."""

from __future__ import annotations

import json
import struct
import sys
import urllib.request
from pathlib import Path

BASE = "https://huggingface.co/TelegramMessenger/TinyASR/resolve/main/models"
PACKS = [
    "en-ru-uk", "en-es-it-pt", "en-fa", "en-km", "hi-mr-ur", "fr-de", "ar", "zh", "ja",
    "ta-te-kn-ml", "tr-az", "id-ms", "pl-cs-sk", "th-lo", "vi", "ko", "fa", "yue", "bn",
    "gu-bn-pa-si-or-as", "nl-sv-no-da-is-af", "bg-sr-hr-bs-sl-mk", "ro-sq", "hu-fi-et",
    "kk-ky", "ka-hy", "ku", "lt-lv", "tt-ba", "uz", "mn", "tg", "tk", "be", "el", "my",
    "am", "he",
]


def rd_u16(b: bytes, p: int) -> tuple[int, int]:
    return struct.unpack_from("<H", b, p)[0], p + 2


def rd_u32(b: bytes, p: int) -> tuple[int, int]:
    return struct.unpack_from("<I", b, p)[0], p + 4


def rd_str(b: bytes, p: int) -> tuple[str, int]:
    n, p = rd_u16(b, p)
    s = b[p : p + n].decode("utf-8", "replace")
    return s, p + n


def parse_header(b: bytes) -> dict:
    magic = b[:4].decode("ascii", "replace")
    v2 = magic != "TZF1"
    v3 = v2 and magic != "TZF2"
    p = 4
    n_cfg, p = rd_u32(b, p)
    cfg = {}
    for _ in range(n_cfg):
        k, p = rd_str(b, p)
        v, p = rd_u32(b, p)
        cfg[k] = struct.unpack("<i", struct.pack("<I", v))[0]
    text = {}
    if v3:
        n_text, p = rd_u32(b, p)
        for _ in range(n_text):
            k, p = rd_str(b, p)
            v, p = rd_str(b, p)
            text[k] = v
    n_langs = int(cfg.get("n_langs", 1))
    langs = []
    for k in range(n_langs):
        langs.append(text.get(f"lang.{k}", text.get(f"lang.{k}.", "")))
    ids = []
    shared = int(cfg.get("shared", 0))
    size = int(cfg.get("lang_size", 0))
    first_all = cfg.get("first_block_all", 1) != 0
    for k in range(n_langs):
        first = shared + size if first_all or k == 0 else shared
        n = first + (0 if k == 0 else size)
        ids.append(n)
    return {
        "magic": magic,
        "arch": text.get("arch", str(cfg.get("arch", 0))),
        "n_langs": n_langs,
        "langs": langs,
        "shared": shared,
        "lang_size": size,
        "first_block_all": first_all,
        "joiner_ids": ids,
        "lstm": None,
        "lang_dec": None,
        "eou": None,
        "vad_on": text.get("vad_on", "0.5"),
        "vad_off": text.get("vad_off", "0.35" if "vad_on" not in text else str(float(text["vad_on"]) * 0.7)),
        "dec_conv2_k": cfg.get("dec_conv2_k", 0),
        "header_bytes": p,
        "cfg_keys": sorted(cfg),
        "text_keys": sorted(text),
    }


def tensor_names(b: bytes, start: int, magic: str) -> list[str]:
    v2 = magic != "TZF1"
    p = start
    if p + 4 > len(b):
        return []
    n_t, p = rd_u32(b, p)
    names = []
    for _ in range(n_t):
        if p + 2 > len(b):
            break
        name, p = rd_str(b, p)
        names.append(name)
        integer = False
        if v2:
            if p >= len(b):
                break
            integer = b[p] == 1
            p += 1
        if p >= len(b):
            break
        nd = b[p]
        p += 1
        n = 1
        dims = []
        for _d in range(nd):
            if p + 4 > len(b):
                return names
            x, p = rd_u32(b, p)
            dims.append(x)
            n *= x
        if not integer:
            p += (4 - p % 4) % 4
            p += n * 4
            continue
        if p + 6 > len(b):
            break
        bits = b[p]
        p += 1
        group, p = rd_u32(b, p)
        st = b[p]
        p += 1
        p += (4 - p % 4) % 4
        rows = dims[0] if dims else 1
        k = n // rows if rows else 0
        row = (k + group - 1) // group * group if group else 0
        total = rows * row
        raw_len = total if bits == 8 else (total + 1) // 2
        p += raw_len
        p += (4 - p % 4) % 4
        sw = 2 if st == 1 else 4
        p += (total // group) * sw if group else 0
    return names


def fetch_full(pack: str) -> bytes:
    import gzip
    url = f"{BASE}/{pack}.tzf.gz"
    req = urllib.request.Request(url)
    with urllib.request.urlopen(req, timeout=180) as r:
        with gzip.GzipFile(fileobj=r) as g:
            return g.read()


def inspect_pack(pack: str, models: Path) -> dict:
    local = models / f"{pack}.tzf"
    if local.exists():
        data = local.read_bytes()
        src = str(local)
    else:
        data = fetch_full(pack)
        src = "huggingface-full"
    if len(data) < 16:
        return {"pack": pack, "error": "could not read header", "src": src}
    info = parse_header(data)
    names = tensor_names(data, info["header_bytes"], info["magic"])
    info["pack"] = pack
    info["src"] = src
    info["bytes"] = local.stat().st_size if local.exists() else None
    info["lstm"] = any(n.startswith("decoder.lstm") for n in names)
    info["lang_dec"] = any(n.startswith("lang_dec") for n in names)
    info["eou"] = any(n.startswith("eou_head") for n in names)
    info["n_tensors_seen"] = len(names)
    info["zap"] = info["arch"] in ("zapformer", "1") or info.get("arch") == "1"
    return info


def main() -> int:
    root = Path(__file__).resolve().parents[1]
    models = root / "models"
    out = []
    for pack in PACKS:
        print(f"inspect {pack}", flush=True)
        try:
            out.append(inspect_pack(pack, models))
        except Exception as e:
            out.append({"pack": pack, "error": str(e)})
    dest = root / "docs" / "PACK_CENSUS.json"
    dest.write_text(json.dumps(out, indent=2, ensure_ascii=False), encoding="utf-8")
    print(f"wrote {dest}")
    return 0


if __name__ == "__main__":
    sys.exit(main())
