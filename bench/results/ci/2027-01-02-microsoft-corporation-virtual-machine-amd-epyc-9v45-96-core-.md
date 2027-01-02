### Microsoft Corporation Virtual Machine · Microsoft Windows Server 2025 Datacenter 10.0.26100 · 2027-01-02T02:54:43Z

- CPU: AMD EPYC 9V45 96-Core Processor, 2 cores / 4 threads
- RAM: 16 GB
- GPU: Microsoft Hyper-V Video
- Blood: blood 0.0.28 (#905363dd, store vintage #b6a0044a); Clang: clang version 20.1.8
- Machine: GitHub Actions Windows runner, image win25-vs2026 20261213.340.1 (a shared VM; numbers vary run to run)
- Command: `python scripts/bench.py --models models` (3 warm runs, median)

| Language | Run | Device | Audio | Load | Cold | Warm | VAD | Encoder | Decoder | RTF | Oracle | Engine RAM |
|---|---|---|---:|---:|---:|---:|---:|---:|---:|---:|---|---:|
| en | default | cpu | 5352 ms | 86 ms | 421 ms | 414 ms | 9 | 354 | 42 | 0.077 | match | 114 MB |
| ru | default | cpu | 5568 ms | 250 ms | 437 ms | 420 ms | 9 | 338 | 56 | 0.075 | match | 120 MB |
| hi | default | cpu | 6984 ms | 103 ms | 659 ms | 657 ms | 10 | 561 | 87 | 0.094 | match | 141 MB |
| hi-Deva | default | cpu | 6984 ms | 101 ms | 685 ms | 695 ms | 10 | 568 | 115 | 0.1 | match | 141 MB |
| ur | default | cpu | 4128 ms | 101 ms | 438 ms | 441 ms | 8 | 350 | 81 | 0.107 | match | 130 MB |
| zh-Hans | default | cpu | 4368 ms | 143 ms | 486 ms | 490 ms | 8 | 356 | 127 | 0.112 | match | 146 MB |
| ja | default | cpu | 5592 ms | 96 ms | 814 ms | 808 ms | 9 | 714 | 83 | 0.144 | match | 135 MB |
| ja-Hira | default | cpu | 5592 ms | 92 ms | 804 ms | 803 ms | 10 | 710 | 82 | 0.144 | match | 135 MB |
| ja-Kana | default | cpu | 5592 ms | 95 ms | 804 ms | 806 ms | 9 | 713 | 81 | 0.144 | match | 135 MB |

Disk: en-ru-uk.tzf 36.5 MB, hi-mr-ur.tzf 40.9 MB, ja.tzf 41.3 MB, silero_vad.onnx 2.1 MB, tinylid.bin 4.2 MB, tinypar.tpar 0.8 MB, zh.tzf 47.5 MB, mochi-engine.exe 1.4 MB
