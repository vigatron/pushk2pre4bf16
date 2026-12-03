#!/usr/bin/env python3
"""Test script for pushk2pre4bf16.

Runs the pushk2pre4bf16 utility on every file in the `data` directory and
places the results in the `results` directory.
"""

import os
import subprocess
import sys

PROJECT_ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
DATA_DIR = os.path.join(PROJECT_ROOT, "data")
RESULTS_DIR = os.path.join(PROJECT_ROOT, "results")
UTILITY = os.path.join(PROJECT_ROOT, "build", "pushk2pre4bf16")


def run_utility(infile: str, tag: str) -> None:
    """Run pushk2pre4bf16 with all output options for a single input file."""
    out_dir = os.path.join(RESULTS_DIR, tag)
    os.makedirs(out_dir, exist_ok=True)

    base = os.path.splitext(os.path.basename(infile))[0]

    cmd = [
        UTILITY,
        "-infile", infile,
        "-outfile_bf16_s1", os.path.join(out_dir, f"{base}_bf16_s1.bin"),
        "-outfile_bf16_s8", os.path.join(out_dir, f"{base}_bf16_s8.bin"),
        "-outfile_bf16_e8", os.path.join(out_dir, f"{base}_bf16_e8.bin"),
        "-outfile_bf16_m8", os.path.join(out_dir, f"{base}_bf16_m8.bin"),
        "-outfile_bf16_sm8", os.path.join(out_dir, f"{base}_bf16_sm8.bin"),
    ]

    print(f"Running: {' '.join(cmd)}")
    result = subprocess.run(cmd, capture_output=True, text=True)
    if result.returncode != 0:
        print(f"  ERROR (exit {result.returncode}): {result.stderr.strip()}", file=sys.stderr)
    else:
        print(f"  OK -> {out_dir}")


def main() -> None:
    if not os.path.isdir(DATA_DIR):
        print(f"Data directory not found: {DATA_DIR}", file=sys.stderr)
        sys.exit(1)

    if not os.path.isfile(UTILITY):
        print(f"Utility not found: {UTILITY}", file=sys.stderr)
        print("Build the project first (e.g. cmake -B build && cmake --build build)", file=sys.stderr)
        sys.exit(1)

    os.makedirs(RESULTS_DIR, exist_ok=True)

    files = sorted(
        os.path.join(DATA_DIR, f)
        for f in os.listdir(DATA_DIR)
        if os.path.isfile(os.path.join(DATA_DIR, f))
    )

    if not files:
        print(f"No files found in {DATA_DIR}")
        return

    for infile in files:
        tag = os.path.splitext(os.path.basename(infile))[0]
        run_utility(infile, tag)

    print(f"\nResults written to {RESULTS_DIR}")


if __name__ == "__main__":
    main()
