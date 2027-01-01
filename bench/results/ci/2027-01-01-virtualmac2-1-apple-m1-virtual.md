### VirtualMac2,1 · macOS 26.7.3 · 2027-01-01T02:40:57Z

- CPU: Apple M1 (Virtual), 3 cores / 3 threads (3P + E)
- RAM: 7 GB
- GPU: none found
- Blood: blood 0.0.28 (#43475fb3, store vintage #b6a0044a); Clang: Apple clang version 21.0.0 (clang-2100.1.1.101)
- Machine: GitHub Actions macOS runner, image macos26 20261215.0569.1 (a shared VM; numbers vary run to run)
- Command: `python scripts/bench.py --models models` (3 warm runs, median)

| Language | Device | Audio | Load | Cold | Warm | VAD | Encoder | Decoder | RTF | Oracle | Engine RAM |
|---|---|---:|---:|---:|---:|---:|---:|---:|---:|---|---:|
| en | gpu-encoder+cpu-decoder | 5352 ms | 794 ms | 945 ms | 318 ms | 11 | 43 | 238 | 0.059 | match | 541 MB |
| en | cpu | 5352 ms | 254 ms | 1052 ms | 1253 ms | 12 | 989 | 256 | 0.234 | match | 324 MB |
| ru | gpu-encoder+cpu-decoder | 5568 ms | 358 ms | 1102 ms | 479 ms | 15 | 34 | 380 | 0.086 | match | 541 MB |
| ru | cpu | 5568 ms | 303 ms | 1551 ms | 1926 ms | 16 | 1294 | 438 | 0.346 | match | 334 MB |
| hi | gpu-encoder+cpu-decoder | 6984 ms | 767 ms | 1518 ms | 518 ms | 27 | 45 | 439 | 0.074 | match | 570 MB |
| hi | cpu | 6984 ms | 508 ms | 2573 ms | 2782 ms | 24 | 2007 | 567 | 0.398 | match | 374 MB |
| hi-Deva | gpu-encoder+cpu-decoder | 6984 ms | 864 ms | 1718 ms | 846 ms | 31 | 46 | 763 | 0.121 | match | 570 MB |
| hi-Deva | cpu | 6984 ms | 389 ms | 2714 ms | 2707 ms | 23 | 2184 | 641 | 0.388 | match | 374 MB |
| ur | gpu-encoder+cpu-decoder | 4128 ms | 642 ms | 1367 ms | 413 ms | 11 | 32 | 363 | 0.1 | match | 569 MB |
| ur | cpu | 4128 ms | 275 ms | 1226 ms | 1202 ms | 13 | 863 | 325 | 0.291 | match | 359 MB |
| zh-Hans | gpu-encoder+cpu-decoder | 4368 ms | 518 ms | 1203 ms | 536 ms | 11 | 32 | 494 | 0.123 | match | 608 MB |
| zh-Hans | cpu | 4368 ms | 384 ms | 1466 ms | 1706 ms | 10 | 1087 | 558 | 0.391 | match | 395 MB |
| ja | cpu | 5592 ms | 480 ms | 2331 ms | 2201 ms | 10 | 1823 | 364 | 0.394 | match | 365 MB |
| ja | cpu | 5592 ms | 368 ms | 2353 ms | 2607 ms | 17 | 2243 | 380 | 0.466 | match | 361 MB |
| ja-Hira | cpu | 5592 ms | 455 ms | 2767 ms | 3179 ms | 38 | 2720 | 451 | 0.568 | match | 365 MB |
| ja-Hira | cpu | 5592 ms | 549 ms | 2783 ms | 2652 ms | 16 | 2257 | 380 | 0.474 | match | 361 MB |
| ja-Kana | cpu | 5592 ms | 396 ms | 2617 ms | 1924 ms | 13 | 1600 | 310 | 0.344 | match | 365 MB |
| ja-Kana | cpu | 5592 ms | 265 ms | 2002 ms | 1884 ms | 11 | 1559 | 313 | 0.337 | match | 361 MB |

Disk: en-ru-uk.tzf 36.5 MB, hi-mr-ur.tzf 40.9 MB, ja.tzf 41.3 MB, silero_vad.onnx 2.1 MB, tinylid.bin 4.2 MB, tinypar.tpar 0.8 MB, zh.tzf 47.5 MB, mochi-engine 1.2 MB
