### HP Laptop 14s-dy5xxx · Microsoft Windows 11 Home Single Language 10.0.26300 · 2027-01-01T02:24:33Z

- CPU: 12th Gen Intel(R) Core(TM) i5-1235U, 10 cores / 12 threads
- RAM: 16 GB
- GPU: Intel(R) Iris(R) Xe Graphics
- Blood: blood 0.0.28 (#905363dd, store vintage #b6a0044a); Clang: clang version 23.1.7 (https://github.com/llvm/llvm-project 6532c21545b74e8dbc62183785d397da73e2442e)
- Command: `python scripts/bench.py --card docs\media\bench-2027-01-01-i5-1235u.png` (3 warm runs, median)

| Language | Device | Audio | Load | Cold | Warm | VAD | Encoder | Decoder | RTF | Oracle | Engine RAM |
|---|---|---:|---:|---:|---:|---:|---:|---:|---:|---|---:|
| en | cpu | 5352 ms | 276 ms | 1022 ms | 1105 ms | 9 | 720 | 314 | 0.206 | match | 292 MB |
| ru | cpu | 5568 ms | 288 ms | 1079 ms | 1079 ms | 9 | 604 | 430 | 0.194 | match | 292 MB |
| hi | cpu | 6984 ms | 309 ms | 1434 ms | 1435 ms | 12 | 924 | 509 | 0.205 | match | 319 MB |
| hi-Deva | cpu | 6984 ms | 359 ms | 2027 ms | 1965 ms | 13 | 1193 | 765 | 0.281 | match | 319 MB |
| ur | cpu | 4128 ms | 348 ms | 1349 ms | 1282 ms | 9 | 772 | 494 | 0.311 | match | 319 MB |
| zh-Hans | cpu | 4368 ms | 422 ms | 1745 ms | 1811 ms | 9 | 892 | 800 | 0.415 | match | 359 MB |
| ja | cpu | 5592 ms | 335 ms | 1946 ms | 1876 ms | 12 | 1413 | 447 | 0.335 | match | 302 MB |
| ja-Hira | cpu | 5592 ms | 335 ms | 1862 ms | 3283 ms | 12 | 1466 | 456 | 0.587 | match | 302 MB |
| ja-Kana | cpu | 5592 ms | 348 ms | 1951 ms | 2196 ms | 14 | 1676 | 506 | 0.393 | match | 302 MB |

Disk: en-ru-uk.tzf 36.5 MB, hi-mr-ur.tzf 40.9 MB, ja.tzf 41.3 MB, silero_vad.onnx 2.1 MB, tinylid.bin 4.2 MB, tinypar.tpar 0.8 MB, vi.tzf 39.3 MB, zh.tzf 47.5 MB, mochi-engine.exe 1.3 MB
