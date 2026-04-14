# Experiment Scripts Tutorial

## Project Overview

These Python scripts automate large-scale experiments for the C++ CVRP solver:

- `run_experiments.py`: runs predefined experiment batches (quick/full modes)
- `run_tuning.py`: searches local-search hyper-parameters and recommends the best configuration

They are useful because they turn manual command execution into a repeatable workflow with structured outputs (`CSV`), which is critical for optimization research and interview-ready project evidence.

## Setup Instructions

Prerequisites:

- Python 3.8+
- Built solver binary (`solve_cvrp.exe` on Windows)
- Benchmark `.vrp` files under `data/benchmarks/`

From project root:

```bash
# Check script CLI
python -B scripts/run_experiments.py --help
python -B scripts/run_tuning.py --help
```

Quick batch experiment:

```bash
python scripts/run_experiments.py \
  --solver .\\solve_cvrp.exe \
  --instances_dir data/benchmarks \
  --mode quick \
  --seeds 2026,2027,2028 \
  --output_csv results/experiments.csv
```

Hyper-parameter tuning:

```bash
python scripts/run_tuning.py \
  --solver .\\solve_cvrp.exe \
  --instances_dir data/benchmarks \
  --seeds 2026,2027,2028 \
  --max_configs 20 \
  --output_dir results/tuning
```

## How It Works

`run_experiments.py` flow:

1. Parse arguments and validate seeds.
2. Collect benchmark instances (`small_n30`, `medium_n80`, `large_n120`) with fallback to all `.vrp`.
3. Build experiment configs (`quick` or `full`).
4. Iterate over `(instance, config, seed)` and call solver once per combination.
5. Solver appends one row per run to output CSV.

`run_tuning.py` flow:

1. Build a grid of candidate local-search parameters.
2. Run solver for every `(instance, seed, config)` tuple.
3. Group trial rows by parameter settings.
4. Compute mean/stdev objective, runtime, and feasibility.
5. Rank configs with a score: objective + runtime penalty + infeasible penalty.
6. Export:
   - `tuning_trials.csv`
   - `tuning_summary.csv`
   - `best_config.txt`

## Example Usage

```python
import subprocess

cmd = [
    "python",
    "scripts/run_experiments.py",
    "--solver", ".\\solve_cvrp.exe",
    "--instances_dir", "data/benchmarks",
    "--mode", "quick",
    "--seeds", "2026,2027",
    "--output_csv", "results/experiments_demo.csv",
]

subprocess.run(cmd, check=True)
```

## Sample Output

Terminal sample:

```text
RUN medium_n80.vrp seed=2026 baseline_fast
RUN medium_n80.vrp seed=2027 baseline_fast
Finished. Result CSV: results/experiments_demo.csv
```

CSV sample columns:

```text
instance,init,ls,seed,max_iterations,max_no_improve,...,final_distance,runtime_ms,...
```
