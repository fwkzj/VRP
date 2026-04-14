#!/usr/bin/env python3
"""
Generate reproducible CVRPLIB-style benchmark instances with three scales:
small / medium / large.
"""

import argparse
import os
import random
from dataclasses import dataclass


@dataclass
class Scenario:
    name: str
    n_customers: int
    capacity: int
    demand_low: int
    demand_high: int
    seed: int


SCENARIOS = [
    Scenario("small_n30", n_customers=30, capacity=120, demand_low=4, demand_high=18, seed=101),
    Scenario("medium_n80", n_customers=80, capacity=220, demand_low=3, demand_high=15, seed=202),
    Scenario("large_n120", n_customers=120, capacity=280, demand_low=2, demand_high=10, seed=303),
]


def build_instance(s: Scenario, out_dir: str):
    rng = random.Random(s.seed)
    dim = s.n_customers + 1
    depot_x, depot_y = 500, 500

    coords = [(1, depot_x, depot_y)]
    demands = [(1, 0)]

    for i in range(2, dim + 1):
        x = rng.randint(20, 980)
        y = rng.randint(20, 980)
        d = rng.randint(s.demand_low, s.demand_high)
        coords.append((i, x, y))
        demands.append((i, d))

    path = os.path.join(out_dir, f"{s.name}.vrp")
    with open(path, "w", encoding="utf-8") as f:
        f.write(f"NAME : {s.name}\n")
        f.write(f"COMMENT : Auto-generated benchmark ({s.name})\n")
        f.write("TYPE : CVRP\n")
        f.write(f"DIMENSION : {dim}\n")
        f.write("EDGE_WEIGHT_TYPE : EUC_2D\n")
        f.write(f"CAPACITY : {s.capacity}\n")
        f.write("NODE_COORD_SECTION\n")
        for i, x, y in coords:
            f.write(f"{i} {x} {y}\n")
        f.write("DEMAND_SECTION\n")
        for i, d in demands:
            f.write(f"{i} {d}\n")
        f.write("DEPOT_SECTION\n")
        f.write("1\n")
        f.write("-1\n")
        f.write("EOF\n")
    return path


def main():
    parser = argparse.ArgumentParser()
    parser.add_argument("--out_dir", default="data/benchmarks")
    args = parser.parse_args()

    os.makedirs(args.out_dir, exist_ok=True)
    generated = [build_instance(s, args.out_dir) for s in SCENARIOS]
    print("Generated benchmark files:")
    for p in generated:
        print(p)


if __name__ == "__main__":
    main()
