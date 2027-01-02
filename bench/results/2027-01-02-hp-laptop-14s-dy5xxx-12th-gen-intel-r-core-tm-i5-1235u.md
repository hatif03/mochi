### HP Laptop 14s-dy5xxx · Microsoft Windows 11 Home Single Language 10.0.26300 · 2027-01-02T02:24:17Z

- CPU: 12th Gen Intel(R) Core(TM) i5-1235U, 10 cores / 12 threads
- RAM: 16 GB
- GPU: Intel(R) Iris(R) Xe Graphics
- Blood: blood 0.0.28 (#905363dd, store vintage #b6a0044a); Clang: clang version 23.1.7 (https://github.com/llvm/llvm-project 6532c21545b74e8dbc62183785d397da73e2442e)
- Command: `python scripts/bench.py --models models` (3 warm runs, median)

| Language | Run | Device | Audio | Load | Cold | Warm | VAD | Encoder | Decoder | RTF | Oracle | Engine RAM |
|---|---|---|---:|---:|---:|---:|---:|---:|---:|---:|---|---:|
| en | default | cpu | 5352 ms | 97 ms | 402 ms | 378 ms | 9 | 265 | 83 | 0.071 | match | 117 MB |
| ru | default | cpu | 5568 ms | 97 ms | 405 ms | 427 ms | 11 | 265 | 120 | 0.077 | match | 129 MB |
| hi | default | cpu | 6984 ms | 121 ms | 601 ms | 569 ms | 11 | 384 | 173 | 0.081 | match | 151 MB |
| hi-Deva | default | cpu | 6984 ms | 117 ms | 781 ms | 870 ms | 17 | 565 | 284 | 0.125 | match | 151 MB |
| ur | default | cpu | 4128 ms | 138 ms | 509 ms | 535 ms | 12 | 334 | 185 | 0.13 | match | 139 MB |
| zh-Hans | default | cpu | 4368 ms | 180 ms | 542 ms | 597 ms | 13 | 372 | 216 | 0.137 | match | 157 MB |
| ja | default | cpu | 5592 ms | 136 ms | 876 ms | 886 ms | 17 | 714 | 157 | 0.158 | match | 140 MB |
| ja-Hira | default | cpu | 5592 ms | 155 ms | 905 ms | 899 ms | 17 | 729 | 152 | 0.161 | match | 140 MB |
| ja-Kana | default | cpu | 5592 ms | 139 ms | 884 ms | 940 ms | 18 | 758 | 164 | 0.168 | match | 140 MB |

Disk: en-ru-uk.tzf 36.5 MB, hi-mr-ur.tzf 40.9 MB, ja.tzf 41.3 MB, silero_vad.onnx 2.1 MB, tinylid.bin 4.2 MB, tinypar.tpar 0.8 MB, vi.tzf 39.3 MB, zh.tzf 47.5 MB, mochi-engine.exe 1.4 MB
