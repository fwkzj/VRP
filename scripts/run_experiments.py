#!/usr/bin/env python3
"""
Batch experiment runner for CVRP solver.
Generates a structured CSV by invoking solve_cvrp with different configs and seeds.
"""

import argparse
import itertools
import os
import subprocess
from dataclasses import dataclass
from typing import List


PREFERRED_INSTANCES = {"small_n30.vrp", "medium_n80.vrp", "large_n120.vrp"}


@dataclass(frozen=True)
class ExperimentConfig:
    """A named solver argument bundle for one experiment strategy."""

    name: str
    args: List[str]


def parse_seed_list(raw_seed_text: str) -> List[int]:
    """Convert comma-separated seed text into a validated integer list."""

    seeds = [int(chunk.strip()) for chunk in raw_seed_text.split(",") if chunk.strip()]
    if not seeds:
        raise RuntimeError("No valid seeds provided.")
    return seeds


def collect_instance_paths(instances_dir: str) -> List[str]:
    """Collect benchmark instances with preferred order, then fallback to all .vrp files."""

    files: List[str] = []  # Absolute/relative paths to .vrp files to run.
    for name in sorted(os.listdir(instances_dir)):
        if name.lower() in PREFERRED_INSTANCES:
            files.append(os.path.join(instances_dir, name))

    if not files:
        for name in sorted(os.listdir(instances_dir)):
            if name.lower().endswith(".vrp"):
                files.append(os.path.join(instances_dir, name))

    return files


def build_experiment_configs(mode: str) -> List[ExperimentConfig]:
    """Return predefined experiment sets for quick or full runs."""

    if mode == "quick":
        return [
            ExperimentConfig(
                name="baseline",
                args=["--init", "savings", "--ls", "full", "--max-iter", "140"],
            ),
            ExperimentConfig(
                name="with_new_ops",
                args=[
                    "--init",
                    "savings",
                    "--ls",
                    "full",
                    "--max-iter",
                    "140",
                    "--or-opt-max-len",
                    "3",
                ],
            ),
            ExperimentConfig(
                name="ablation_old_ops_only",
                args=[
                    "--init",
                    "savings",
                    "--ls",
                    "full",
                    "--max-iter",
                    "140",
                    "--disable-or-opt",
                    "--disable-two-opt-star",
                ],
            ),
        ]

    return [
        ExperimentConfig(
            name="baseline_fast",
            args=["--init", "savings", "--ls", "full", "--max-iter", "200"],
        ),
        ExperimentConfig(
            name="baseline_deep",
            args=[
                "--init",
                "savings",
                "--ls",
                "full",
                "--max-iter",
                "600",
                "--max-no-improve",
                "200",
            ],
        ),
        ExperimentConfig(
            name="new_ops",
            args=[
                "--init",
                "savings",
                "--ls",
                "full",
                "--max-iter",
                "400",
                "--or-opt-max-len",
                "3",
            ],
        ),
        ExperimentConfig(
            name="new_ops_randomized",
            args=[
                "--init",
                "savings",
                "--ls",
                "full",
                "--max-iter",
                "400",
                "--or-opt-max-len",
                "3",
                "--random-op-order",
                "--shake",
                "3",
            ],
        ),
        ExperimentConfig(
            name="nn_start",
            args=["--init", "nn", "--ls", "full", "--max-iter", "400"],
        ),
    ]


def run_single_experiment(
    solver_path: str,
    instance_path: str,
    seed: int,
    config: ExperimentConfig,
    output_csv: str,
) -> None:
    """Run one solver invocation and append one result row to output CSV."""

    # The solver writes a CSV row itself. We only orchestrate command composition.
    cmd = [
        solver_path,
        "--instance",
        instance_path,
        "--seed",
        str(seed),
        "--quiet",
        "--result-csv",
        output_csv,  # Solver appends one CSV row for this run.
    ] + config.args

    print("RUN", os.path.basename(instance_path), f"seed={seed}", config.name)
    subprocess.run(cmd, check=True)


def build_arg_parser() -> argparse.ArgumentParser:
    parser = argparse.ArgumentParser(
        description="Run CVRP solver across multiple instances, seeds, and config sets."
    )
    parser.add_argument("--solver", required=True)
    parser.add_argument("--instances_dir", default="data/benchmarks")
    parser.add_argument("--seeds", default="2026,2027,2028,2029,2030")
    parser.add_argument("--mode", choices=["quick", "full"], default="quick")
    parser.add_argument("--output_csv", default="results/experiments.csv")
    return parser


def main() -> None:
    args = build_arg_parser().parse_args()

    instance_paths = collect_instance_paths(args.instances_dir)  # Benchmark file list.
    if not instance_paths:
        raise RuntimeError(f"No .vrp instances found under {args.instances_dir}")

    seeds = parse_seed_list(args.seeds)  # Repeated trials for stability analysis.

    # Start from a clean output file so repeated runs do not mix old rows.
    os.makedirs(os.path.dirname(args.output_csv) or ".", exist_ok=True)
    if os.path.exists(args.output_csv):
        os.remove(args.output_csv)

    configs = build_experiment_configs(args.mode)  # Predefined experiment variants.
    for instance_path, config, seed in itertools.product(instance_paths, configs, seeds):
        run_single_experiment(args.solver, instance_path, seed, config, args.output_csv)

    print(f"Finished. Result CSV: {args.output_csv}")


if __name__ == "__main__":
    main()
