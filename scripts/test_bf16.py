#!/usr/bin/env python3
"""Test script for pushk2pre4bf16.

Runs the pushk2pre4bf16 utility on every file in the `data` directory and
places the results in the `results` directory. Also tests error handling
for incorrect input (nonexistent file, non-multiple-of-uint16 size).
"""

import os
import subprocess
import sys
import tempfile

PROJECT_ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
DATA_DIR = os.path.join(PROJECT_ROOT, "data")
RESULTS_DIR = os.path.join(PROJECT_ROOT, "results")
UTILITY = os.path.join(PROJECT_ROOT, "build", "pushk2pre4bf16")


def run_utility(args: list[str]) -> subprocess.CompletedProcess:
    """Run pushk2pre4bf16 with the given arguments."""
    cmd = [UTILITY] + args
    print(f"Running: {' '.join(cmd)}")
    return subprocess.run(cmd, capture_output=True, text=True)


def run_utility_ok(infile: str, tag: str) -> None:
    """Run pushk2pre4bf16 with all output options for a single input file."""
    out_dir = os.path.join(RESULTS_DIR, tag)
    os.makedirs(out_dir, exist_ok=True)

    base = os.path.splitext(os.path.basename(infile))[0]

    result = run_utility([
        "-infile", infile,
        "-outfile_bf16_s1", os.path.join(out_dir, f"{base}_bf16_s1.bin"),
        "-outfile_bf16_s8", os.path.join(out_dir, f"{base}_bf16_s8.bin"),
        "-outfile_bf16_e8", os.path.join(out_dir, f"{base}_bf16_e8.bin"),
        "-outfile_bf16_m8", os.path.join(out_dir, f"{base}_bf16_m8.bin"),
        "-outfile_bf16_sm8", os.path.join(out_dir, f"{base}_bf16_sm8.bin"),
    ])

    if result.returncode != 0:
        print(f"  ERROR (exit {result.returncode}): {result.stderr.strip()}", file=sys.stderr)
    else:
        print(f"  OK -> {out_dir}")


def test_nonexistent_file() -> bool:
    """Utility should fail with non-zero exit on nonexistent input file."""
    print("\n=== Test: nonexistent input file ===")
    result = run_utility(["-infile", "/nonexistent/path/file.bf16"])
    ok = result.returncode != 0
    status = "PASS" if ok else "FAIL"
    print(f"  {status}: exit code {result.returncode} (expected non-zero)")
    if result.stderr.strip():
        print(f"  stderr: {result.stderr.strip()}")
    return ok


def test_non_multiple_of_uint16() -> bool:
    """Utility should fail with non-zero exit on file size not multiple of uint16_t."""
    print("\n=== Test: file size not multiple of uint16_t ===")
    ok = True

    with tempfile.NamedTemporaryFile(suffix=".bf16", delete=False) as tmp:
        # Write 3 bytes (not a multiple of 2)
        tmp.write(b"\x00\x01\x02")
        tmp_path = tmp.name

    try:
        result = run_utility(["-infile", tmp_path])
        test_ok = result.returncode != 0
        ok = ok and test_ok
        status = "PASS" if test_ok else "FAIL"
        print(f"  {status}: exit code {result.returncode} (expected non-zero)")
        if result.stderr.strip():
            print(f"  stderr: {result.stderr.strip()}")
    finally:
        os.unlink(tmp_path)

    return ok


def test_no_output_options() -> bool:
    """Utility with no -outfile_* should print count + size + usage and exit 0."""
    print("\n=== Test: no -outfile_* options ===")
    data_file = os.path.join(DATA_DIR, "Qwen3.5-0.8B-BF16-weight-vector.bf16")
    result = run_utility(["-infile", data_file])
    ok = result.returncode == 0 and "BF16 count:" in result.stdout
    status = "PASS" if ok else "FAIL"
    print(f"  {status}: exit code {result.returncode} (expected 0), "
          f"stdout contains 'BF16 count:': {'BF16 count:' in result.stdout}")
    return ok


def main() -> None:
    if not os.path.isdir(DATA_DIR):
        print(f"Data directory not found: {DATA_DIR}", file=sys.stderr)
        sys.exit(1)

    if not os.path.isfile(UTILITY):
        print(f"Utility not found: {UTILITY}", file=sys.stderr)
        print("Build the project first (e.g. cmake -B build && cmake --build build)", file=sys.stderr)
        sys.exit(1)

    os.makedirs(RESULTS_DIR, exist_ok=True)

    # --- Normal tests on data files ---
    files = sorted(
        os.path.join(DATA_DIR, f)
        for f in os.listdir(DATA_DIR)
        if os.path.isfile(os.path.join(DATA_DIR, f))
    )

    if not files:
        print(f"No files found in {DATA_DIR}")
    else:
        for infile in files:
            tag = os.path.splitext(os.path.basename(infile))[0]
            run_utility_ok(infile, tag)

    # --- Error handling tests ---
    all_ok = True
    all_ok &= test_nonexistent_file()
    all_ok &= test_non_multiple_of_uint16()
    all_ok &= test_no_output_options()

    print(f"\nResults written to {RESULTS_DIR}")
    print(f"\nError handling tests: {'ALL PASS' if all_ok else 'SOME FAILED'}")
    sys.exit(0 if all_ok else 1)


if __name__ == "__main__":
    main()
