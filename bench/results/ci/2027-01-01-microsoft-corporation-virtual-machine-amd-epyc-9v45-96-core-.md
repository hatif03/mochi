### Microsoft Corporation Virtual Machine · Microsoft Windows Server 2025 Datacenter 10.0.26100 · 2027-01-01T02:32:23Z

- CPU: AMD EPYC 9V45 96-Core Processor, 2 cores / 4 threads
- RAM: 16 GB
- GPU: Microsoft Hyper-V Video
- Blood: blood 0.0.28 (#905363dd, store vintage #b6a0044a); Clang: clang version 20.1.8
- Machine: GitHub Actions Windows runner, image win25-vs2026 20261213.340.1 (a shared VM; numbers vary run to run)
- Command: `python scripts/bench.py --models models` (3 warm runs, median)

| Language | Device | Audio | Load | Cold | Warm | VAD | Encoder | Decoder | RTF | Oracle | Engine RAM |
|---|---|---:|---:|---:|---:|---:|---:|---:|---:|---|---:|
| en | cpu | 5352 ms | 201 ms | 648 ms | 651 ms | 7 | 524 | 109 | 0.122 | match | 292 MB |
| ru | cpu | 5568 ms | 204 ms | 704 ms | 712 ms | 8 | 536 | 150 | 0.128 | match | 292 MB |
| hi | cpu | 6984 ms | 230 ms | 1137 ms | 1141 ms | 9 | 924 | 197 | 0.163 | match | 318 MB |
| hi-Deva | cpu | 6984 ms | 226 ms | 1190 ms | 1183 ms | 8 | 924 | 246 | 0.169 | match | 318 MB |
| ur | cpu | 4128 ms | 233 ms | 733 ms | 725 ms | 6 | 552 | 165 | 0.176 | match | 318 MB |
| zh-Hans | cpu | 4368 ms | 277 ms | 886 ms | 868 ms | 6 | 573 | 276 | 0.199 | match | 358 MB |
| ja | cpu | 5592 ms | 215 ms | 1287 ms | 1277 ms | 7 | 1120 | 147 | 0.228 | match | 302 MB |
| ja-Hira | cpu | 5592 ms | 202 ms | 1245 ms | 1282 ms | 7 | 1116 | 157 | 0.229 | match | 302 MB |
| ja-Kana | cpu | 5592 ms | 212 ms | 1286 ms | 1277 ms | 8 | 1112 | 156 | 0.228 | match | 302 MB |

Disk: en-ru-uk.tzf 36.5 MB, hi-mr-ur.tzf 40.9 MB, ja.tzf 41.3 MB, silero_vad.onnx 2.1 MB, tinylid.bin 4.2 MB, tinypar.tpar 0.8 MB, zh.tzf 47.5 MB, mochi-engine.exe 1.3 MB
