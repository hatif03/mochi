### Microsoft Corporation Virtual Machine · Microsoft Windows Server 2025 Datacenter 10.0.26100 · 2027-01-02T02:27:59Z

- CPU: AMD EPYC 9V74 80-Core Processor, 2 cores / 4 threads
- RAM: 16 GB
- GPU: Microsoft Hyper-V Video
- Blood: blood 0.0.28 (#905363dd, store vintage #b6a0044a); Clang: clang version 20.1.8
- Machine: GitHub Actions Windows runner, image win25-vs2026 20261213.340.1 (a shared VM; numbers vary run to run)
- Command: `python scripts/bench.py --models models` (3 warm runs, median)

| Language | Run | Device | Audio | Load | Cold | Warm | VAD | Encoder | Decoder | RTF | Oracle | Engine RAM |
|---|---|---|---:|---:|---:|---:|---:|---:|---:|---:|---|---:|
| en | default | cpu | 5352 ms | 98 ms | 537 ms | 542 ms | 12 | 457 | 57 | 0.101 | match | 114 MB |
| ru | default | cpu | 5568 ms | 98 ms | 543 ms | 550 ms | 12 | 441 | 75 | 0.099 | match | 120 MB |
| hi | default | cpu | 6984 ms | 111 ms | 840 ms | 848 ms | 14 | 711 | 116 | 0.121 | match | 141 MB |
| hi-Deva | default | cpu | 6984 ms | 116 ms | 879 ms | 895 ms | 14 | 713 | 162 | 0.128 | match | 141 MB |
| ur | default | cpu | 4128 ms | 117 ms | 556 ms | 561 ms | 11 | 439 | 110 | 0.136 | match | 131 MB |
| zh-Hans | default | cpu | 4368 ms | 150 ms | 651 ms | 634 ms | 11 | 456 | 164 | 0.145 | match | 146 MB |
| ja | default | cpu | 5592 ms | 104 ms | 1044 ms | 1045 ms | 11 | 920 | 108 | 0.187 | match | 135 MB |
| ja-Hira | default | cpu | 5592 ms | 104 ms | 1043 ms | 1036 ms | 12 | 909 | 114 | 0.185 | match | 135 MB |
| ja-Kana | default | cpu | 5592 ms | 103 ms | 1044 ms | 1046 ms | 13 | 921 | 109 | 0.187 | match | 135 MB |

Disk: en-ru-uk.tzf 36.5 MB, hi-mr-ur.tzf 40.9 MB, ja.tzf 41.3 MB, silero_vad.onnx 2.1 MB, tinylid.bin 4.2 MB, tinypar.tpar 0.8 MB, zh.tzf 47.5 MB, mochi-engine.exe 1.4 MB
