### Microsoft Corporation Virtual Machine · Microsoft Windows Server 2025 Datacenter 10.0.26100 · 2027-01-01T09:32:32Z

- CPU: AMD EPYC 7763 64-Core Processor, 2 cores / 4 threads
- RAM: 16 GB
- GPU: Microsoft Hyper-V Video
- Blood: blood 0.0.28 (#905363dd, store vintage #b6a0044a); Clang: clang version 20.1.8
- Machine: GitHub Actions Windows runner, image win25-vs2026 20261213.340.1 (a shared VM; numbers vary run to run)
- Command: `python scripts/bench.py --models models` (3 warm runs, median)

| Language | Run | Device | Audio | Load | Cold | Warm | VAD | Encoder | Decoder | RTF | Oracle | Engine RAM |
|---|---|---|---:|---:|---:|---:|---:|---:|---:|---:|---|---:|
| en | default | cpu | 5352 ms | 380 ms | 1489 ms | 1344 ms | 16 | 1075 | 258 | 0.251 | match | 292 MB |
| ru | default | cpu | 5568 ms | 348 ms | 1369 ms | 1344 ms | 15 | 971 | 331 | 0.241 | match | 292 MB |
| hi | default | cpu | 6984 ms | 390 ms | 2097 ms | 2247 ms | 20 | 1779 | 425 | 0.322 | match | 318 MB |
| hi-Deva | default | cpu | 6984 ms | 422 ms | 2648 ms | 2678 ms | 24 | 2016 | 636 | 0.383 | match | 318 MB |
| ur | default | cpu | 4128 ms | 429 ms | 1720 ms | 1688 ms | 14 | 1286 | 377 | 0.409 | match | 318 MB |
| zh-Hans | default | cpu | 4368 ms | 575 ms | 1945 ms | 1968 ms | 10 | 1427 | 522 | 0.451 | match | 358 MB |
| ja | default | cpu | 5592 ms | 426 ms | 3146 ms | 3005 ms | 18 | 2636 | 352 | 0.537 | match | 302 MB |
| ja-Hira | default | cpu | 5592 ms | 373 ms | 2553 ms | 2374 ms | 15 | 2046 | 310 | 0.425 | match | 302 MB |
| ja-Kana | default | cpu | 5592 ms | 352 ms | 2403 ms | 2422 ms | 15 | 2051 | 360 | 0.433 | match | 302 MB |

Disk: en-ru-uk.tzf 36.5 MB, hi-mr-ur.tzf 40.9 MB, ja.tzf 41.3 MB, silero_vad.onnx 2.1 MB, tinylid.bin 4.2 MB, tinypar.tpar 0.8 MB, zh.tzf 47.5 MB, mochi-engine.exe 1.3 MB
