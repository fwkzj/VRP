#!/usr/bin/env python3
"""
Automatic parameter tuning for CVRP local search.
Outputs:
  - trial level CSV
  - config level summary CSV
  - best config recommendation text
"""

import argparse
import csv
import itertools
import os
import statistics
import subprocess
from collections import defaultdict
from dataclasses import dataclass
from typing import Dict, List, Tuple


PREFERRED_INSTANCES = {"small_n30.vrp", "medium_n80.vrp", "large_n120.vrp"}
RUNTIME_PENALTY_WEIGHT = 0.02
INFEASIBLE_PENALTY = 1e6


@dataclass(frozen=True)
class TuningConfig:
    """One candidate hyper-parameter setting for local search."""

    max_iter: int
    first_improvement: bool
    shake: int
    random_order: bool
    enable_or_opt: bool
    enable_two_opt_star: bool
    or_opt_max_len: int = 3


def parse_seed_list(raw_seed_text: str) -> List[int]:
    seeds = [int(chunk.strip()) for chunk in raw_seed_text.split(",") if chunk.strip()]
    if not seeds:
        raise RuntimeError("No seeds found.")
    return seeds


def collect_instance_paths(instances_dir: str) -> List[str]:
    files: List[str] = []  # Instance paths used in tuning objective aggregation.
    for name in sorted(os.listdir(instances_dir)):
        if name.lower() in PREFERRED_INSTANCES:
            files.append(os.path.join(instances_dir, name))
    if not files:
        for name in sorted(os.listdir(instances_dir)):
            if name.lower().endswith(".vrp"):
                files.append(os.path.join(instances_dir, name))
    return files


def build_tuning_grid() -> List[TuningConfig]:
    """Build a coarse-to-medium grid that balances quality and runtime."""

    grid: List[TuningConfig] = []
    for max_iter in [200, 400, 700]:
        for first_improvement in [True, False]:
            for shake in [0, 2, 4]:
                for random_order in [False, True]:
                    for enable_two_opt_star in [False, True]:
                        for enable_or_opt in [False, True]:
                            if (not enable_or_opt) and (not enable_two_opt_star) and max_iter > 400:
                                continue
                            grid.append(
                                TuningConfig(
                                    max_iter=max_iter,
                                    first_improvement=first_improvement,
                                    shake=shake,
                                    random_order=random_order,
                                    enable_or_opt=enable_or_opt,
                                    enable_two_opt_star=enable_two_opt_star,
                                )
                            )
    return grid


def build_solver_cmd(
    solver_path: str,
    instance_path: str,
    seed: int,
    config: TuningConfig,
    output_csv: str,
) -> List[str]:
    """Translate one config into solver CLI flags."""

    cmd = [
        solver_path,
        "--instance",
        instance_path,
        "--init",
        "savings",
        "--ls",
        "full",
        "--max-iter",
        str(config.max_iter),
        "--max-no-improve",
        str(max(80, config.max_iter // 2)),
        "--or-opt-max-len",
        str(config.or_opt_max_len),
        "--seed",
        str(seed),
        "--shake",
        str(config.shake),
        "--quiet",
        "--result-csv",
        output_csv,  # Trial-level output file.
    ]
    if not config.first_improvement:
        cmd.append("--best-improvement")
    if config.random_order:
        cmd.append("--random-op-order")
    if not config.enable_or_opt:
        cmd.append("--disable-or-opt")
    if not config.enable_two_opt_star:
        cmd.append("--disable-two-opt-star")
    return cmd


def config_key(config: TuningConfig) -> str:
    first_improve_flag = int(config.first_improvement)
    random_order_flag = int(config.random_order)
    or_opt_flag = int(config.enable_or_opt)
    two_opt_star_flag = int(config.enable_two_opt_star)
    return (
        f"iter={config.max_iter}_fi={first_improve_flag}_shake={config.shake}"
        f"_rand={random_order_flag}_oropt={or_opt_flag}"
        f"_2optstar={two_opt_star_flag}"
    )


def load_rows(csv_path: str) -> List[Dict[str, str]]:
    with open(csv_path, "r", encoding="utf-8") as f:
        return list(csv.DictReader(f))


def build_arg_parser() -> argparse.ArgumentParser:
    parser = argparse.ArgumentParser(
        description="Search local-search parameter combinations for CVRP solver."
    )
    parser.add_argument("--solver", required=True)
    parser.add_argument("--instances_dir", default="data/benchmarks")
    parser.add_argument("--seeds", default="2026,2027,2028")
    parser.add_argument("--max_configs", type=int, default=40)
    parser.add_argument("--output_dir", default="results/tuning")
    return parser


def compute_config_score(
    avg_final_distance: float, avg_runtime_ms: float, feasible_rate: float
) -> float:
    infeasible_penalty = (1.0 - feasible_rate) * INFEASIBLE_PENALTY
    runtime_penalty = RUNTIME_PENALTY_WEIGHT * avg_runtime_ms
    return avg_final_distance + runtime_penalty + infeasible_penalty


def build_group_key(row: Dict[str, str]) -> Tuple[str, str, str, str, str, str]:
    return (
        row["max_iterations"],
        row["first_improvement"],
        row["shake_moves"],
        row["randomize_operator_order"],
        row["enable_or_opt"],
        row["enable_two_opt_star"],
    )


def summarize_group(rows: List[Dict[str, str]]) -> Tuple[float, float, float, float]:
    finals = [float(row["final_distance"]) for row in rows]  # Objective values.
    runtimes = [float(row["runtime_ms"]) for row in rows]    # Runtime values in ms.
    feasible = [1.0 if row["feasible"] == "YES" else 0.0 for row in rows]  # Feasibility flags.

    avg_final = statistics.mean(finals)
    std_final = statistics.pstdev(finals) if len(finals) > 1 else 0.0
    avg_runtime = statistics.mean(runtimes)
    feasible_rate = statistics.mean(feasible)
    return avg_final, std_final, avg_runtime, feasible_rate


def main() -> None:
    args = build_arg_parser().parse_args()

    os.makedirs(args.output_dir, exist_ok=True)
    instance_paths = collect_instance_paths(args.instances_dir)
    seeds = parse_seed_list(args.seeds)
    if not instance_paths:
        raise RuntimeError("No instances found.")

    grid = build_tuning_grid()[: args.max_configs]  # Candidate parameter list.
    trial_csv = os.path.join(args.output_dir, "tuning_trials.csv")  # Per-run raw results.
    if os.path.exists(trial_csv):
        os.remove(trial_csv)

    # Every row in trial CSV comes from one (instance, seed, config) run.
    for idx, config in enumerate(grid, start=1):
        print(f"[{idx}/{len(grid)}] {config_key(config)}")
        for instance_path, seed in itertools.product(instance_paths, seeds):
            cmd = build_solver_cmd(args.solver, instance_path, seed, config, trial_csv)
            subprocess.run(cmd, check=True)

    rows = load_rows(trial_csv)
    groups: Dict[Tuple[str, str, str, str, str, str], List[Dict[str, str]]] = defaultdict(list)
    for row in rows:
        key = build_group_key(row)
        groups[key].append(row)

    summary_csv = os.path.join(args.output_dir, "tuning_summary.csv")  # Aggregated metrics.
    with open(summary_csv, "w", newline="", encoding="utf-8") as f:
        fields = [
            "config_key",
            "max_iterations",
            "first_improvement",
            "shake_moves",
            "randomize_operator_order",
            "enable_or_opt",
            "enable_two_opt_star",
            "avg_final_distance",
            "std_final_distance",
            "avg_runtime_ms",
            "feasible_rate",
            "samples",
        ]
        writer = csv.DictWriter(f, fieldnames=fields)
        writer.writeheader()

        scored = []
        # We score each config by objective value, then lightly penalize long runtime.
        for key, vals in groups.items():
            avg_final, std_final, avg_runtime, feasible_rate = summarize_group(vals)
            score = compute_config_score(avg_final, avg_runtime, feasible_rate)

            row = {
                "config_key": (
                    f"iter={key[0]}_fi={key[1]}_shake={key[2]}_rand={key[3]}"
                    f"_oropt={key[4]}_2optstar={key[5]}"
                ),
                "max_iterations": key[0],
                "first_improvement": key[1],
                "shake_moves": key[2],
                "randomize_operator_order": key[3],
                "enable_or_opt": key[4],
                "enable_two_opt_star": key[5],
                "avg_final_distance": f"{avg_final:.3f}",
                "std_final_distance": f"{std_final:.3f}",
                "avg_runtime_ms": f"{avg_runtime:.3f}",
                "feasible_rate": f"{feasible_rate:.3f}",
                "samples": len(vals),
            }
            scored.append((score, row))
            writer.writerow(row)

    scored.sort(key=lambda x: x[0])
    best = scored[0][1]
    best_txt = os.path.join(args.output_dir, "best_config.txt")
    with open(best_txt, "w", encoding="utf-8") as f:
        f.write("Best parameter suggestion (by avg distance + runtime penalty):\n")
        for k, v in best.items():
            f.write(f"- {k}: {v}\n")

    print("Tuning finished.")
    print("Trial CSV :", trial_csv)
    print("Summary   :", summary_csv)
    print("Best cfg  :", best_txt)


if __name__ == "__main__":
    main()
