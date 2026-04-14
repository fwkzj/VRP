#!/usr/bin/env python3
"""
Aggregate solver summary logs into CSV.

Usage:
  python scripts/parse_results.py --input_dir results/logs --output results/parsed.csv
"""

import argparse
import csv
import os
import re


PATTERNS = {
    "instance": r"Instance\s*:\s*(.+)",
    "init": r"Init Constructor\s*:\s*(.+)",
    "ls": r"Local Search\s*:\s*(.+)",
    "initial_distance": r"Initial Distance\s*:\s*([0-9.]+)",
    "final_distance": r"Final Distance\s*:\s*([0-9.]+)",
    "runtime_ms": r"Runtime \(ms\)\s*:\s*([0-9.]+)",
    "feasible": r"Feasible\s*:\s*(YES|NO)",
}


def parse_one_log(text: str):
    row = {}
    for key, pattern in PATTERNS.items():
        m = re.search(pattern, text)
        row[key] = m.group(1).strip() if m else "NA"
    return row


def main():
    parser = argparse.ArgumentParser()
    parser.add_argument("--input_dir", required=True)
    parser.add_argument("--output", required=True)
    args = parser.parse_args()

    rows = []
    for file_name in sorted(os.listdir(args.input_dir)):
        if not file_name.endswith(".log"):
            continue
        full_path = os.path.join(args.input_dir, file_name)
        with open(full_path, "r", encoding="utf-8", errors="ignore") as f:
            text = f.read()
        row = parse_one_log(text)
        row["file"] = file_name
        rows.append(row)

    output_dir = os.path.dirname(args.output)
    if output_dir:
        os.makedirs(output_dir, exist_ok=True)
    fields = [
        "file",
        "instance",
        "init",
        "ls",
        "initial_distance",
        "final_distance",
        "runtime_ms",
        "feasible",
    ]
    with open(args.output, "w", newline="", encoding="utf-8") as f:
        writer = csv.DictWriter(f, fieldnames=fields)
        writer.writeheader()
        writer.writerows(rows)

    print(f"Parsed {len(rows)} logs into {args.output}")


if __name__ == "__main__":
    main()
