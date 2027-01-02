### VirtualMac2,1 · macOS 26.7.3 · 2027-01-02T02:55:52Z

- CPU: Apple M1 (Virtual), 3 cores / 3 threads
- RAM: 7 GB
- GPU: none found
- Blood: blood 0.0.28 (#43475fb3, store vintage #b6a0044a); Clang: Apple clang version 21.0.0 (clang-2100.1.1.101)
- Machine: GitHub Actions macOS runner, image macos26 20261215.0569.1 (a shared VM; numbers vary run to run)
- Command: `python scripts/bench.py --models models` (3 warm runs, median)

| Language | Run | Device | Audio | Load | Cold | Warm | VAD | Encoder | Decoder | RTF | Oracle | Engine RAM |
|---|---|---|---:|---:|---:|---:|---:|---:|---:|---:|---|---:|
| en | default | gpu-encoder+cpu-decoder | 5352 ms | 789 ms | 989 ms | 202 ms | 12 | 48 | 115 | 0.038 | match | 399 MB |
| en | --cpu | cpu | 5352 ms | 107 ms | 834 ms | 639 ms | 11 | 526 | 85 | 0.119 | match | 161 MB |
| ru | default | gpu-encoder+cpu-decoder | 5568 ms | 362 ms | 943 ms | 200 ms | 13 | 34 | 122 | 0.036 | match | 399 MB |
| ru | --cpu | cpu | 5568 ms | 102 ms | 830 ms | 852 ms | 15 | 666 | 136 | 0.153 | match | 172 MB |
| hi | default | gpu-encoder+cpu-decoder | 6984 ms | 345 ms | 1078 ms | 290 ms | 25 | 42 | 221 | 0.042 | match | 409 MB |
| hi | --cpu | cpu | 6984 ms | 121 ms | 1330 ms | 1321 ms | 27 | 1064 | 222 | 0.189 | match | 204 MB |
| hi-Deva | default | gpu-encoder+cpu-decoder | 6984 ms | 351 ms | 1026 ms | 266 ms | 20 | 39 | 206 | 0.038 | match | 409 MB |
| hi-Deva | --cpu | cpu | 6984 ms | 93 ms | 1052 ms | 1360 ms | 29 | 1049 | 271 | 0.195 | match | 204 MB |
| ur | default | gpu-encoder+cpu-decoder | 4128 ms | 356 ms | 817 ms | 218 ms | 15 | 30 | 169 | 0.053 | match | 409 MB |
| ur | --cpu | cpu | 4128 ms | 116 ms | 999 ms | 971 ms | 16 | 763 | 189 | 0.235 | match | 190 MB |
| zh-Hans | default | gpu-encoder+cpu-decoder | 4368 ms | 328 ms | 1021 ms | 273 ms | 14 | 31 | 227 | 0.062 | match | 417 MB |
| zh-Hans | --cpu | cpu | 4368 ms | 172 ms | 962 ms | 918 ms | 14 | 681 | 222 | 0.21 | match | 197 MB |
| ja | default | cpu | 5592 ms | 162 ms | 1365 ms | 1450 ms | 18 | 1254 | 208 | 0.259 | match | 210 MB |
| ja | --cpu | cpu | 5592 ms | 113 ms | 1478 ms | 1445 ms | 13 | 1249 | 186 | 0.258 | match | 205 MB |
| ja-Hira | default | cpu | 5592 ms | 158 ms | 1401 ms | 1261 ms | 13 | 1057 | 174 | 0.226 | match | 210 MB |
| ja-Hira | --cpu | cpu | 5592 ms | 107 ms | 1512 ms | 1598 ms | 12 | 1416 | 195 | 0.286 | match | 204 MB |
| ja-Kana | default | cpu | 5592 ms | 103 ms | 1758 ms | 1471 ms | 15 | 1255 | 178 | 0.263 | match | 210 MB |
| ja-Kana | --cpu | cpu | 5592 ms | 112 ms | 1376 ms | 1397 ms | 15 | 1207 | 177 | 0.25 | match | 205 MB |

Disk: en-ru-uk.tzf 36.5 MB, hi-mr-ur.tzf 40.9 MB, ja.tzf 41.3 MB, silero_vad.onnx 2.1 MB, tinylid.bin 4.2 MB, tinypar.tpar 0.8 MB, zh.tzf 47.5 MB, mochi-engine 1.3 MB
