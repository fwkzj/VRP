# CVRP 项目实验报告（第二轮扩展）

## 1. 目标与设计思路

本轮目标是把当前 C++ CVRP 项目从“可运行求解器”推进到“可复现实验闭环”：

1. 自动化批量实验：不同规模、不同配置、不同随机种子。
2. 自动调参：给出可解释的参数建议，不只看单次最优。
3. 算子层分析：统计每类邻域算子调用次数与成功改进次数。
4. 报告化输出：CSV + Markdown，支持简历与面试复述。

核心设计原则：

- 先保证正确性和可解释性，再做性能优化。
- 每个实验都能复现（固定数据种子 + 算法种子）。
- 指标必须可对比（同实例、同参数口径、同输出字段）。

## 2. 实验环境与数据

## 2.1 数据集（CVRPLIB 风格，固定种子生成）

- `small_n30`：30 客户
- `medium_n80`：80 客户
- `large_n120`：120 客户

生成脚本：`scripts/generate_benchmark_data.py`

## 2.2 实验配置

Full 实验配置（`scripts/run_experiments.py --mode full`）：

- `baseline_fast`: savings + 200 iter
- `baseline_deep`: savings + 600 iter
- `new_ops`: savings + 400 iter（启用新算子）
- `new_ops_randomized`: savings + 400 iter + random order + shake=3
- `nn_start`: nn + 400 iter

随机种子：`2026, 2027, 2028, 2029, 2030`

## 2.3 调参配置

调参脚本：`scripts/run_tuning.py`

- 本轮：`max_configs=16`，`seeds=2026,2027,2028`
- 覆盖参数：`max_iter`, `shake`, `randomize_operator_order`, `enable_or_opt`, `enable_two_opt_star`

## 3. 关键结果

## 3.1 各规模最优配置（Full 实验）

| 实例 | 最优平均 final distance | seed 标准差 | 最优配置 |
|---|---:|---:|---|
| large_n120 | 9359.40 | 212.37 | savings, iter=400, shake=3, random order=1, or-opt=1, 2-opt*=1 |
| medium_n80 | 7923.00 | 0.00 | nn, iter=400, shake=0, random order=0, or-opt=1, 2-opt*=1 |
| small_n30 | 5104.00 | 0.00 | savings, iter=200, shake=0, random order=0, or-opt=1, 2-opt*=1 |

观察：

- 大规模实例上，`shake + random order` 帮助跳出局部最优，均值显著下降（但波动变大）。
- 中小规模上，确定性配置更稳定，且不一定需要随机扰动。

## 3.2 随机化策略的效果（对比 400 iter savings）

- 基准（无随机）  
  - large: 9689.0  
  - medium: 8613.0  
  - small: 5104.0
- 随机化（shake=3 + random order）  
  - large: 9359.4（更优）  
  - medium: 8289.2（更优）  
  - small: 5206.4（变差）

结论：随机化在大中规模更有价值，在小规模可能带来不必要扰动。

## 3.3 算子统计（Full 实验全样本汇总）

| 算子 | 调用次数 | 成功改进次数 | 成功率 |
|---|---:|---:|---:|
| relocate | 11689 | 1363 | 11.66% |
| swap | 10547 | 214 | 2.03% |
| 2-opt | 10495 | 198 | 1.89% |
| or-opt | 10475 | 197 | 1.88% |
| 2-opt* | 10398 | 136 | 1.31% |

解读：

- `relocate` 是当前最主要的有效改进来源。
- `2-opt*` 改进率低于 `relocate`，但在跨路径结构修复上仍有意义（对大规模更关键）。

## 3.4 调参结果（Round2）

调参器给出的最佳配置（综合距离 + 运行时间惩罚）：

- `max_iter=200`
- `first_improvement=1`
- `shake=2`
- `randomize_operator_order=1`
- `enable_or_opt=0`
- `enable_two_opt_star=1`

参数影响（16 组配置平均）：

- 开启 `2-opt*`：平均目标值更低（7768.8 vs 7895.8），耗时上升（6583ms vs 5231ms）。
- 开启 `or-opt`：本轮平均目标改善不明显（7835.4 vs 7829.3），但耗时明显增加（7579ms vs 4234ms）。
- 开启 `randomize_operator_order` 与 `shake=2`：平均目标值有小幅改善。

## 4. 结论与建议

1. 若追求稳定低时延（默认线上策略）：  
   使用 `savings + first-improvement + 200 iter + 2-opt*`，关闭 or-opt。
2. 若追求更好解质量（离线批量优化）：  
   开启 `shake + random order`，并增加迭代预算。
3. 当前项目已经具备“可复现实验闭环”，能支持简历中的“算法改进 + 实验验证”表达。

## 5. 当前局限与下一步

当前局限：

- 邻域评估仍是“候选解深拷贝 + 全量重算”，大规模耗时偏高。
- 尚未做增量代价与候选邻接剪枝。
- 缺少 OR-Tools 同口径自动对照脚本。

下一步建议：

1. 引入增量 delta 评估（先改 relocate/swap）。
2. 增加候选列表（k-nearest）减少搜索空间。
3. 增加 OR-Tools baseline runner，输出统一对比表。

## 6. 复现实验命令

```bash
# 1) 生成数据
python scripts/generate_benchmark_data.py --out_dir data/benchmarks

# 2) Full 批量实验
python scripts/run_experiments.py \
  --solver .\\solve_cvrp.exe \
  --instances_dir data/benchmarks \
  --mode full \
  --seeds 2026,2027,2028,2029,2030 \
  --output_csv results/experiments_full.csv

# 3) 汇总报告
python scripts/summarize_results.py \
  --input_csv results/experiments_full.csv \
  --output_summary_csv results/summary_full.csv \
  --output_markdown results/summary_full.md

# 4) 自动调参
python scripts/run_tuning.py \
  --solver .\\solve_cvrp.exe \
  --instances_dir data/benchmarks \
  --seeds 2026,2027,2028 \
  --max_configs 16 \
  --output_dir results/tuning_round2
```
