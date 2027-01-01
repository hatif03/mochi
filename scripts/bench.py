"""Benchmark the Mochi engine on this machine and record the machine it ran on.

  python scripts/bench.py [--engine PATH] [--models DIR] [--runs 3] [--out bench/results]

For every fixture whose pack is in the models folder: one resident `mochi-engine serve` per case,
one cold clip and N warm clips, text checked against fixtures/oracle. On Apple Silicon each case
runs on Metal and again with --cpu. Writes JSON and Markdown to --out and prints the Markdown.
Standard library only. The machine record leaves out the host name and user name."""
import argparse
import datetime
import json
import os
import pathlib
import platform
import re
import shutil
import statistics
import subprocess
import sys

ROOT = pathlib.Path(__file__).resolve().parent.parent
CASES = [  # pack, language, fixture, oracle
    ("en-ru-uk", "en", "en", "en"), ("en-ru-uk", "ru", "ru", "ru"),
    ("hi-mr-ur", "hi", "hi", "hi"), ("hi-mr-ur", "hi-Deva", "hi-Deva", "hi-Deva"), ("hi-mr-ur", "ur", "ur", "ur"),
    ("zh", "zh-Hans", "zh-Hans", "zh-Hans"),
    ("ja", "ja", "ja", "ja"), ("ja", "ja-Hira", "ja", "ja-Hira"), ("ja", "ja-Kana", "ja", "ja-Kana"),
]


def sh(cmd):
    try:
        return subprocess.run(cmd, capture_output=True, text=True, encoding="utf-8", errors="replace", timeout=60).stdout.strip()
    except (OSError, subprocess.SubprocessError):
        return ""


def machine():
    m = {"os": platform.platform(), "arch": platform.machine(), "python": platform.python_version()}
    if sys.platform == "win32":
        ps = ("$c=Get-CimInstance Win32_ComputerSystem; $p=Get-CimInstance Win32_Processor | Select-Object -First 1; "
              "$o=Get-CimInstance Win32_OperatingSystem; $g=@(Get-CimInstance Win32_VideoController | ForEach-Object Name); "
              "$mk=if ($c.Model.StartsWith($c.Manufacturer)) { $c.Model } else { \"$($c.Manufacturer) $($c.Model)\" }; "
              "@{model=$mk; cpu=$p.Name.Trim(); cores=$p.NumberOfCores; threads=$p.NumberOfLogicalProcessors; "
              "ram_bytes=$c.TotalPhysicalMemory; ram_free_bytes=[int64]$o.FreePhysicalMemory*1024; "
              "os_name=\"$($o.Caption) $($o.Version)\"; gpus=$g} | ConvertTo-Json -Compress")
        got = sh(["powershell", "-NoProfile", "-Command", ps])
        if got:
            m.update(json.loads(got))
    elif sys.platform == "darwin":
        m["model"] = sh(["sysctl", "-n", "hw.model"])
        m["cpu"] = sh(["sysctl", "-n", "machdep.cpu.brand_string"])
        m["cores"] = sh(["sysctl", "-n", "hw.physicalcpu"])
        m["p_cores"] = sh(["sysctl", "-n", "hw.perflevel0.physicalcpu"])
        m["e_cores"] = sh(["sysctl", "-n", "hw.perflevel1.physicalcpu"])
        m["threads"] = sh(["sysctl", "-n", "hw.logicalcpu"])
        m["ram_bytes"] = int(sh(["sysctl", "-n", "hw.memsize"]) or 0)
        m["os_name"] = "macOS " + sh(["sw_vers", "-productVersion"])
        try:
            gpus = json.loads(sh(["system_profiler", "SPDisplaysDataType", "-json"]) or "{}").get("SPDisplaysDataType", [])
            m["gpus"] = [f"{g.get('sppci_model', '?')} ({g.get('sppci_cores', '?')} cores)" for g in gpus]
        except json.JSONDecodeError:
            m["gpus"] = []
    else:
        info = pathlib.Path("/proc/cpuinfo").read_text(errors="replace") if pathlib.Path("/proc/cpuinfo").exists() else ""
        names = re.findall(r"model name\s*:\s*(.+)", info)
        m["cpu"] = names[0].strip() if names else platform.processor()
        m["threads"] = os.cpu_count()
        mem = re.search(r"MemTotal:\s*(\d+) kB", pathlib.Path("/proc/meminfo").read_text()) if pathlib.Path("/proc/meminfo").exists() else None
        m["ram_bytes"] = int(mem.group(1)) * 1024 if mem else 0
        avail = re.search(r"MemAvailable:\s*(\d+) kB", pathlib.Path("/proc/meminfo").read_text()) if mem else None
        m["ram_free_bytes"] = int(avail.group(1)) * 1024 if avail else None
        m["gpus"] = [l.split(": ", 1)[-1] for l in sh(["lspci"]).splitlines() if "VGA" in l or "3D" in l]
    m["blood"] = sh(["blood", "--version"]).splitlines()[0] if shutil.which("blood") else ""
    clang = sh(["clang", "--version"]) if shutil.which("clang") else ""
    m["clang"] = clang.splitlines()[0] if clang else ""
    if os.environ.get("GITHUB_ACTIONS"):
        m["ci"] = f"GitHub Actions {os.environ.get('RUNNER_OS', '')} runner, image {os.environ.get('ImageOS', '?')} {os.environ.get('ImageVersion', '')}".strip()
    return m


def read_text(path):
    b = path.read_bytes()
    return b.decode("utf-16") if b[:2] in (b"\xff\xfe", b"\xfe\xff") else b.decode("utf-8-sig")


def resident_mb(pid):
    """Memory the resident engine holds after the runs (Windows: peak working set; else current RSS)."""
    if sys.platform == "win32":
        got = sh(["powershell", "-NoProfile", "-Command", f"(Get-Process -Id {pid}).PeakWorkingSet64"])
        return round(int(got) / 1048576) if got.isdigit() else None
    status = pathlib.Path(f"/proc/{pid}/status")
    if status.exists():
        hwm = re.search(r"VmHWM:\s*(\d+) kB", status.read_text())
        return round(int(hwm.group(1)) / 1024) if hwm else None
    got = sh(["ps", "-o", "rss=", "-p", str(pid)])
    return round(int(got) / 1024) if got.isdigit() else None


def run_case(engine, models, pack, lang, wav, runs, cpu):
    cmd = [str(engine), "serve", str(models / f"{pack}.tzf"), "--vad", str(models / "silero_vad.onnx"), "--lang", lang]
    if cpu:
        cmd.append("--cpu")
    p = subprocess.Popen(cmd, stdin=subprocess.PIPE, stdout=subprocess.PIPE, stderr=subprocess.DEVNULL, text=True, encoding="utf-8")
    load = json.loads(p.stdout.readline())
    replies = []
    for _ in range(1 + runs):
        p.stdin.write(f"T {wav}\n")
        p.stdin.flush()
        replies.append(json.loads(p.stdout.readline()))
    mem = resident_mb(p.pid)
    p.stdin.write("Q\n")
    p.stdin.close()
    p.wait(timeout=30)
    return load, replies, mem


def card(path, lines):
    """The ledger wants a picture of the machine and its RAM next to local rows (docs/METRICS.md)."""
    from PIL import Image, ImageDraw, ImageFont  # optional: only for --card
    def font(size, bold=False):
        for name in (("segoeuib.ttf" if bold else "segoeui.ttf"), ("Arial Bold.ttf" if bold else "Arial.ttf"), "DejaVuSans.ttf"):
            for d in ("C:/Windows/Fonts", "/System/Library/Fonts/Supplemental", "/usr/share/fonts/truetype/dejavu"):
                if pathlib.Path(d, name).exists():
                    return ImageFont.truetype(str(pathlib.Path(d, name)), size)
        return ImageFont.load_default()
    img = Image.new("RGB", (1200, 80 + 36 * len(lines)), "#FBF7F0")
    d = ImageDraw.Draw(img)
    d.text((40, 28), lines[0], fill="#7A1F2B", font=font(30, True))
    for i, line in enumerate(lines[1:]):
        d.text((40, 84 + 36 * i), line, fill="#1C1417", font=font(20))
    img.save(path)


def main():
    ap = argparse.ArgumentParser()
    exe = "mochi-engine.exe" if sys.platform == "win32" else "mochi-engine"
    ap.add_argument("--engine", default=str(ROOT / "engine" / exe))
    ap.add_argument("--models", default=str(ROOT / "models"))
    ap.add_argument("--runs", type=int, default=3)
    ap.add_argument("--out", default=str(ROOT / "bench" / "results"))
    ap.add_argument("--card", help="also draw the machine and RAM card to this PNG (needs Pillow)")
    a = ap.parse_args()
    sys.stdout.reconfigure(encoding="utf-8")
    engine, models, fixtures = pathlib.Path(a.engine), pathlib.Path(a.models), ROOT / "fixtures"
    modes = [False, True] if (sys.platform == "darwin" and platform.machine() == "arm64") else [False]
    rows = []
    for pack, lang, wav, oracle in CASES:
        if not (models / f"{pack}.tzf").exists():
            continue
        want = " ".join(read_text(fixtures / "oracle" / f"{oracle}.txt").split())
        for cpu in modes:
            load, replies, mem = run_case(engine, models, pack, lang, fixtures / f"{wav}.wav", a.runs, cpu)
            warm = replies[1:]
            med = lambda k: round(statistics.median(r[k] for r in warm))
            audio = warm[0]["audio_ms"]
            rows.append({
                "pack": pack, "lang": lang, "mode": "--cpu" if cpu else "default", "device": load.get("device", "cpu"),
                "load_ms": load.get("load_ms"),
                "audio_ms": audio, "cold_ms": replies[0]["total_ms"], "warm_ms": med("total_ms"),
                "vad_ms": med("vad_ms"), "enc_ms": med("enc_ms"), "dec_ms": med("dec_ms"),
                "rtf": round(med("total_ms") / audio, 3) if audio else None,
                "match": " ".join(warm[-1]["text"].split()) == want, "resident_mb": mem,
            })
            print(f"{lang:8} {rows[-1]['device']:5} warm {rows[-1]['warm_ms']:5} ms  rtf {rows[-1]['rtf']}  "
                  f"{'match' if rows[-1]['match'] else 'DIFF'}", file=sys.stderr)
    m = machine()
    disk = {p.name: p.stat().st_size for p in sorted(models.glob("*")) if p.suffix in (".tzf", ".onnx", ".bin", ".tpar")}
    disk[engine.name] = engine.stat().st_size
    when = datetime.datetime.now(datetime.timezone.utc).strftime("%Y-%m-%dT%H:%M:%SZ")
    doc = {"when": when, "machine": m, "runs": a.runs, "engine": engine.name, "results": rows, "disk_bytes": disk,
           "command": "python scripts/bench.py " + " ".join(sys.argv[1:])}
    gpus = ", ".join(m.get("gpus") or []) or "none found"
    ram = f"{m.get('ram_bytes', 0) / 1073741824:.0f} GB" if m.get("ram_bytes") else "?"
    cores = f"{m.get('cores', '?')} cores / {m.get('threads', '?')} threads"
    if m.get("p_cores") and m.get("e_cores"):
        cores += f" ({m['p_cores']}P + {m['e_cores']}E)"
    md = [f"### {m.get('model', '?')} · {m.get('os_name', m['os'])} · {when}", "",
          f"- CPU: {m.get('cpu', '?')}, {cores}", f"- RAM: {ram}", f"- GPU: {gpus}",
          f"- Blood: {m['blood'] or '?'}; Clang: {m['clang'] or '?'}"]
    if m.get("ci"):
        md.append(f"- Machine: {m['ci']} (a shared VM; numbers vary run to run)")
    md += [f"- Command: `{doc['command']}` ({a.runs} warm runs, median)", "",
           "| Language | Run | Device | Audio | Load | Cold | Warm | VAD | Encoder | Decoder | RTF | Oracle | Engine RAM |",
           "|---|---|---|---:|---:|---:|---:|---:|---:|---:|---:|---|---:|"]
    for r in rows:
        md.append(f"| {r['lang']} | {r['mode']} | {r['device']} | {r['audio_ms']} ms | {r['load_ms']} ms | {r['cold_ms']} ms | {r['warm_ms']} ms | "
                  f"{r['vad_ms']} | {r['enc_ms']} | {r['dec_ms']} | {r['rtf']} | {'match' if r['match'] else 'differs'} | "
                  f"{r['resident_mb'] if r['resident_mb'] is not None else '?'} MB |")
    md += ["", "Disk: " + ", ".join(f"{k} {v / 1048576:.1f} MB" for k, v in disk.items())]
    text = "\n".join(md) + "\n"
    out = pathlib.Path(a.out)
    out.mkdir(parents=True, exist_ok=True)
    slug = re.sub(r"[^a-z0-9]+", "-", f"{m.get('model', '')}-{m.get('cpu', '')}".lower()).strip("-")[:60] or "machine"
    stem = f"{when[:10]}-{slug}"
    (out / f"{stem}.json").write_text(json.dumps(doc, indent=2) + "\n", encoding="utf-8")
    (out / f"{stem}.md").write_text(text, encoding="utf-8")
    if a.card:
        free = m.get("ram_free_bytes")
        peak = max((r["resident_mb"] or 0) for r in rows) if rows else 0
        card(a.card, ["Mochi benchmark machine", f"Date: {when}", f"Machine: {m.get('model', '?')}", f"OS: {m.get('os_name', m['os'])}",
                      f"CPU: {m.get('cpu', '?')}, {cores}", f"GPU: {gpus}", f"RAM total: {m.get('ram_bytes', 0):,} bytes",
                      f"RAM free at the end: {free:,} bytes" if free else "RAM free: not read on this OS",
                      f"Engine peak resident memory across cases: {peak} MB",
                      f"Blood: {m['blood'] or '?'}", f"Clang: {m['clang'] or '?'}",
                      f"Cases: {len(rows)}, oracle matches: {sum(r['match'] for r in rows)}"])
    if os.environ.get("GITHUB_STEP_SUMMARY"):
        with open(os.environ["GITHUB_STEP_SUMMARY"], "a", encoding="utf-8") as f:
            f.write(text)
    sys.stdout.write(text)
    return 0 if rows and all(r["match"] for r in rows) else 1


if __name__ == "__main__":
    sys.exit(main())
