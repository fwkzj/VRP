#!/usr/bin/env python3
"""
Summarize experiment CSV to:
  1) aggregate CSV
  2) markdown report snippet
"""

import argparse
import csv
import os
import statistics
from collections import defaultdict


def load_rows(path):
    with open(path, "r", encoding="utf-8") as f:
        return list(csv.DictReader(f))


def cfg_key(row):
    return (
        f"init={row['init']},iter={row['max_iterations']},fi={row['first_improvement']},"
        f"shake={row['shake_moves']},rand={row['randomize_operator_order']},"
        f"oropt={row['enable_or_opt']},2opt*={row['enable_two_opt_star']}"
    )


def summarize(rows):
    groups = defaultdict(list)
    for r in rows:
        groups[(r["instance"], cfg_key(r))].append(r)

    summary = []
    for (instance, cfg), vals in groups.items():
        finals = [float(v["final_distance"]) for v in vals]
        initials = [float(v["initial_distance"]) for v in vals]
        runtimes = [float(v["runtime_ms"]) for v in vals]
        feasible = [1.0 if v["feasible"] == "YES" else 0.0 for v in vals]

        improv = []
        for i, f in zip(initials, finals):
            if i > 1e-9:
                improv.append((i - f) / i * 100.0)
            else:
                improv.append(0.0)

        summary.append(
            {
                "instance": instance,
                "config": cfg,
                "samples": len(vals),
                "avg_final_distance": statistics.mean(finals),
                "std_final_distance": statistics.pstdev(finals) if len(finals) > 1 else 0.0,
                "avg_improvement_pct": statistics.mean(improv),
                "avg_runtime_ms": statistics.mean(runtimes),
                "feasible_rate": statistics.mean(feasible),
            }
        )
    return sorted(summary, key=lambda x: (x["instance"], x["avg_final_distance"]))


def write_summary_csv(path, summary):
    os.makedirs(os.path.dirname(path) or ".", exist_ok=True)
    with open(path, "w", newline="", encoding="utf-8") as f:
        fields = [
            "instance",
            "config",
            "samples",
            "avg_final_distance",
            "std_final_distance",
            "avg_improvement_pct",
            "avg_runtime_ms",
            "feasible_rate",
        ]
        writer = csv.DictWriter(f, fieldnames=fields)
        writer.writeheader()
        for row in summary:
            writer.writerow(
                {
                    "instance": row["instance"],
                    "config": row["config"],
                    "samples": row["samples"],
                    "avg_final_distance": f"{row['avg_final_distance']:.3f}",
                    "std_final_distance": f"{row['std_final_distance']:.3f}",
                    "avg_improvement_pct": f"{row['avg_improvement_pct']:.3f}",
                    "avg_runtime_ms": f"{row['avg_runtime_ms']:.3f}",
                    "feasible_rate": f"{row['feasible_rate']:.3f}",
                }
            )


def write_markdown(path, summary):
    os.makedirs(os.path.dirname(path) or ".", exist_ok=True)
    with open(path, "w", encoding="utf-8") as f:
        f.write("# Experiment Summary\n\n")
        f.write("| Instance | Config | Samples | Avg Final | Std Final | Avg Improve(%) | Avg Runtime(ms) | Feasible Rate |\n")
        f.write("|---|---|---:|---:|---:|---:|---:|---:|\n")
        for row in summary:
            f.write(
                f"| {row['instance']} | `{row['config']}` | {row['samples']} | "
                f"{row['avg_final_distance']:.2f} | {row['std_final_distance']:.2f} | "
                f"{row['avg_improvement_pct']:.2f} | {row['avg_runtime_ms']:.2f} | "
                f"{row['feasible_rate']:.2f} |\n"
            )

        # best row per instance
        f.write("\n## Best Config Per Instance\n\n")
        best = {}
        for row in summary:
            inst = row["instance"]
            if inst not in best or row["avg_final_distance"] < best[inst]["avg_final_distance"]:
                best[inst] = row
        for inst in sorted(best.keys()):
            row = best[inst]
            f.write(
                f"- **{inst}**: `{row['config']}` "
                f"(avg final={row['avg_final_distance']:.2f}, avg runtime={row['avg_runtime_ms']:.2f} ms)\n"
            )


def main():
    parser = argparse.ArgumentParser()
    parser.add_argument("--input_csv", required=True)
    parser.add_argument("--output_summary_csv", default="results/summary.csv")
    parser.add_argument("--output_markdown", default="results/summary.md")
    args = parser.parse_args()

    rows = load_rows(args.input_csv)
    summary = summarize(rows)
    write_summary_csv(args.output_summary_csv, summary)
    write_markdown(args.output_markdown, summary)
    print(f"Summary rows: {len(summary)}")
    print(f"CSV: {args.output_summary_csv}")
    print(f"Markdown: {args.output_markdown}")


if __name__ == "__main__":
    main()
