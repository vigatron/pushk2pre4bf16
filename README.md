# pushk2pre4bf16

Utility written in C++17 that splits an array of BF16 numbers (`uint16_t arr[]`)
into separate arrays of signs, exponents, and mantissas.

## License

```
Copyright (c) 2026 vigatron

Licensed under the Apache License, Version 2.0 (the "License");
you may not use this file except in compliance with the License.
You may obtain a copy of the License at

    http://www.apache.org/licenses/LICENSE-2.0

Unless required by applicable law or agreed to in writing, software
distributed under the License is distributed on an "AS IS" BASIS,
WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
See the License for the specific language governing permissions and
limitations under the License.
```

## Input data

The example vectors in the `data/` directory are weights of Qwen models
(Qwen3.5-0.8B, Qwen3.5-2B, Qwen3.5-4B, Qwen3.5-9B) stored as raw BF16
(`uint16_t`, little-endian) extracted from GGUF files. They are distributed
under the Apache License, and their use is permitted accordingly.

## Build

This project uses CMake and depends on three submodules located in
`src/submodules/`:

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

## Usage

```bash
pushk2pre4bf16 -infile <file> [options]
```

Options:

| Option | Description |
|--------|-------------|
| `-v`, `--version` | Print version and exit |
| `-h`, `--help` | Print usage and exit |
| `-infile <file>` | Input file with raw `uint16_t` BF16 values (little-endian) |
| `-outfile_bf16_s1 <file>` | Sign bit array (1 bit per value, MSB-first) |
| `-outfile_bf16_s8 <file>` | Sign byte array (`uint8_t` per value) |
| `-outfile_bf16_e8 <file>` | Exponent byte array (`uint8_t` per value) |
| `-outfile_bf16_m8 <file>` | Mantissa byte array (`uint8_t` per value) |
| `-outfile_bf16_sm8 <file>` | Sign + mantissa byte array (sign in bit 7, mantissa in bits 6-0) |

If no `-outfile_*` option is given, the program prints the BF16 count,
the input file size, and the usage help.

## Output

Result files are written to the `results/` directory when using the test
script (`scripts/test_bf16.py`).

## BF16 layout

Each `uint16_t` value is interpreted as:

- bit 15   : sign
- bits 14-7: exponent (8 bits)
- bits 6-0 : mantissa (7 bits)
