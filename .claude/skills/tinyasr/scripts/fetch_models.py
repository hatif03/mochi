#!/usr/bin/env python3
"""Download and unpack tinyasr models from Hugging Face."""

from __future__ import annotations

import argparse
import gzip
import shutil
import sys
import urllib.request
from pathlib import Path

BASE = "https://huggingface.co/TelegramMessenger/TinyASR/resolve/main/models"
HELPERS = ("silero_vad.onnx.gz", "tinylid.bin.gz", "tinypar.tpar.gz")


def download(url: str, dest: Path) -> None:
    dest.parent.mkdir(parents=True, exist_ok=True)
    print(f"fetch {url}")
    with urllib.request.urlopen(url) as response, dest.open("wb") as out:
        shutil.copyfileobj(response, out)


def gunzip(src: Path, dest: Path) -> None:
    with gzip.open(src, "rb") as inn, dest.open("wb") as out:
        shutil.copyfileobj(inn, out)
    src.unlink()
    print(f"wrote {dest}")


def fetch_gz(name: str, out_dir: Path, keep_gz: bool) -> Path:
    gz_path = out_dir / name
    raw_path = out_dir / name[: -3] if name.endswith(".gz") else out_dir / name
    if raw_path.exists() and raw_path.stat().st_size > 0:
        print(f"have {raw_path}")
        return raw_path
    download(f"{BASE}/{name}", gz_path)
    if name.endswith(".gz"):
        gunzip(gz_path, raw_path)
        if keep_gz:
            download(f"{BASE}/{name}", gz_path)
        return raw_path
    return gz_path


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--pack", required=True, help="Pack id, e.g. en-ru-uk or hi-mr-ur")
    parser.add_argument("--out", default="models", help="Output directory")
    parser.add_argument("--no-lid", action="store_true", help="Skip tinylid.bin")
    parser.add_argument("--no-para", action="store_true", help="Skip tinypar.tpar")
    parser.add_argument("--keep-gz", action="store_true", help="Keep compressed downloads")
    args = parser.parse_args()

    out_dir = Path(args.out)
    pack = args.pack.removesuffix(".tzf.gz").removesuffix(".tzf")
    fetch_gz(f"{pack}.tzf.gz", out_dir, args.keep_gz)
    fetch_gz("silero_vad.onnx.gz", out_dir, args.keep_gz)
    if not args.no_lid:
        fetch_gz("tinylid.bin.gz", out_dir, args.keep_gz)
    if not args.no_para:
        fetch_gz("tinypar.tpar.gz", out_dir, args.keep_gz)
    return 0


if __name__ == "__main__":
    sys.exit(main())
