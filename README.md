# pushk2pre4bf16 — BF16 weight splitter (sign / exponent / mantissa)


[![C++](https://img.shields.io/badge/C%2B%2B-17-blue.svg)](https://isocpp.org/)
[![CMake](https://img.shields.io/badge/CMake-3.10+-green.svg)](https://cmake.org/)
[![License](https://img.shields.io/badge/License-MIT-yellow.svg)](https://opensource.org/licenses/MIT)


**Filter name** `pushk2pre4bf16`  

**Author** vigatron  

**Version** 0.1.0  


---

## Description

The `pushk2pre4bf16` utility is a command-line tool written in C++17 that takes an input file containing a raw array of BF16 (Brain Floating Point 16-bit) values stored as consecutive little-endian `uint16_t` numbers, and splits each value into its constituent fields:

- **Sign** (1 bit, bit 15)
- **Exponent** (8 bits, bits 14–7)
- **Mantissa** (7 bits, bits 6–0)

The extracted fields can be written to separate output files in several formats:

| Output format | Description |
|---------------|-------------|
| `bf16_s1` | Sign bit array — 1 bit per value, packed MSB-first into bytes |
| `bf16_s8` | Sign byte array — one `uint8_t` per value (0 or 1) |
| `bf16_e8` | Exponent byte array — one `uint8_t` per value (0–255) |
| `bf16_m8` | Mantissa byte array — one `uint8_t` per value (0–127) |
| `bf16_sm8` | Combined sign + mantissa byte array — sign in bit 7, mantissa in bits 6–0 |

The input files in the `data/` directory are weight vectors of Qwen models (Qwen3.5-0.8B, Qwen3.5-2B, Qwen3.5-4B, Qwen3.5-9B) extracted from GGUF files as raw BF16 arrays.

---

## Usage

```bash
    pushk2pre4bf16 -infile <input_file> [options]
```

### Command Line Parameters

| Parameter | Description |
|-----------|-------------|
| `-infile <file>` | Input file with raw `uint16_t` BF16 values (little-endian) |
| `-outfile_bf16_s1 <file>` | Generate sign bit array `bf16_s1` (1 bit per value, MSB-first) |
| `-outfile_bf16_s8 <file>` | Generate sign byte array `bf16_s8` (`uint8_t` per value) |
| `-outfile_bf16_e8 <file>` | Generate exponent byte array `bf16_e8` (`uint8_t` per value) |
| `-outfile_bf16_m8 <file>` | Generate mantissa byte array `bf16_m8` (`uint8_t` per value) |
| `-outfile_bf16_sm8 <file>` | Generate sign + mantissa byte array `bf16_sm8` (`uint8_t` per value) |
| `-v`, `--version` | Print version and exit |
| `-h`, `--help` | Print usage help and exit |

If no `-outfile_*` option is given, the program prints the BF16 count, the input file size, and the usage help.

### Example

```bash
    pushk2pre4bf16 -infile data/Qwen3.5-0.8B-BF16-weight-vector.bf16 \
        -outfile_bf16_s1 results/s1.bin \
        -outfile_bf16_s8 results/s8.bin \
        -outfile_bf16_e8 results/e8.bin \
        -outfile_bf16_m8 results/m8.bin \
        -outfile_bf16_sm8 results/sm8.bin
```

---

## Build

This project uses CMake and depends on three submodules located in `src/submodules/`:

- `vhlibplatform` — https://github.com/vigatron/vhlibplatform
- `vhlibargs` — https://github.com/vigatron/vhlibargs
- `vhlibfsys` — https://github.com/vigatron/vhlibfsys

```bash
cd src/submodules
git submodule add https://github.com/vigatron/vhlibplatform
git submodule add https://github.com/vigatron/vhlibargs
git submodule add https://github.com/vigatron/vhlibfsys
cd ../..

cmake -B build
cmake --build build
```

The resulting binary is `build/pushk2pre4bf16`.

---

## Output

Result files are written to the `results/` directory when using the test script (`scripts/test_bf16.py`).

---

## BF16 layout

Each `uint16_t` value is interpreted as:

- bit 15   : sign
- bits 14–7: exponent (8 bits)
- bits 6–0 : mantissa (7 bits)

Input file byte order: **little-endian**.

---

## License

Project code is distributed under the **MIT License**:

```
MIT License

Copyright (c) 2026 vigatron

Permission is hereby granted, free of charge, to any person obtaining a copy
of this software and associated documentation files (the "Software"), to deal
in the Software without restriction, including without limitation the rights
to use, copy, modify, merge, publish, distribute, sublicense, and/or sell
copies of the Software, and to permit persons to whom the Software is
furnished to do so, subject to the following conditions:

The above copyright notice and this permission notice shall be included in all
copies or substantial portions of the Software.

THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE
AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER
LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM,
OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN THE
SOFTWARE.
```

**Test data:** The `data/` directory contains raw BF16 weight vectors extracted from Qwen model GGUF files (Qwen3.5-0.8B, Qwen3.5-2B, Qwen3.5-4B, Qwen3.5-9B). These model weights are distributed under the **Apache License 2.0** and are used in this project for testing purposes. The license text is in [`data/LICENSE`](data/LICENSE); attribution, scope and checksums are in [`data/NOTICE`](data/NOTICE). Apache 2.0 applies to the test data only — the source code of this tool is MIT-licensed.

---

(C) 2026 Viktor Glebov / V01G04A81
