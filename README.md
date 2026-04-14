# CityDispatch-CVRP (C++17)

一个面向“同城电商前置仓末端配送”的工程化 CVRP 求解器项目。  
目标不是刷题，而是模拟真实公司优化系统的落地链路：业务抽象 -> 运筹建模 -> 启发式求解 -> 局部搜索 -> benchmark 对比 -> 结果复盘。

## 1. 业务背景（真实场景）

某即时零售平台在城市内布局前置仓（dark store），在晚高峰集中处理一波订单。  
每辆配送车/骑手有载重上限，订单存在空间分布差异。  
调度系统要在有限计算时间内生成可执行路线，核心诉求：

- 降低总里程与每单履约成本
- 避免超载，保证可执行性
- 在峰值期快速产出稳定近优解

本项目对应单仓静态批量派单的一期版本：`CVRP`。  
后续可扩展：时窗（CVRPTW）、多仓、多车型、动态插单。

## 2. 数学模型（CVRP）

给定图 \(G=(V,E)\)，其中 `0` 为仓（depot），`V\{0}` 为客户点。

- 参数：
  - \(d_{ij}\)：点 \(i\) 到 \(j\) 的距离
  - \(q_i\)：客户 \(i\) 需求量
  - \(Q\)：车辆容量上限
- 决策变量：
  - \(x_{ij}^k \in \{0,1\}\)：车辆 \(k\) 是否经过弧 \((i,j)\)

目标函数（最小化总路程）：

\[
\min \sum_k \sum_i \sum_j d_{ij} x_{ij}^k
\]

约束（工程实现中通过路径可行性检查与邻域操作维护）：

- 每个客户恰好访问一次
- 每条路线从 depot 出发并回 depot
- 每辆车承载需求总和不超过 \(Q\)

## 3. 算法设计

### 3.1 初始解

- `Nearest Neighbor (NN)`：快速，适合在线兜底
- `Clarke-Wright Savings`：质量通常更高，作为默认基线

### 3.2 局部搜索

- `Relocate`：将客户从一条路径移动到另一条路径（或同一路径不同位置）
- `Swap`：交换两个客户点
- `2-opt`：同一路径段反转优化

策略支持：

- `first-improvement`（默认）：更快收敛
- `best-improvement`：更激进搜索，通常耗时更高

### 3.3 可扩展方向

- 在 `LocalSearch` 层叠加 `Tabu Search` 或 `Simulated Annealing`
- 增量代价缓存、候选邻接表、并行邻域评估

## 4. 工程结构

```text
CityDispatch-CVRP/
├─ include/
│  ├─ core/        # 数据结构、距离矩阵、代价与可行性检查
│  ├─ io/          # CVRPLIB 解析
│  ├─ algorithm/   # 初始解 + 邻域算子 + 局部搜索
│  ├─ solver/      # 求解流程编排
│  ├─ experiment/  # 结果打印与评估
│  └─ utils/       # 计时、日志、随机工具
├─ src/
├─ data/
│  ├─ samples/     # toy 示例
│  └─ cvrplib/     # 公开 benchmark 放置目录
├─ scripts/        # 批量实验脚本
└─ tests/
```

## 5. 开发路线（与你简历一致）

1. 定义问题实体和数据结构（`Instance/Route/Solution`）
2. 实现 CVRPLIB 解析与距离矩阵
3. 完成 NN 与 Savings 初始构造器
4. 完成 Relocate/Swap/2-opt 局部搜索
5. 构建 CLI + 实验脚本 + 单元测试
6. 在 CVRPLIB 风格实例上评估并做基线对比

## 6. 构建与运行

### 6.1 构建

```bash
cmake -S . -B build
cmake --build build -j
```

### 6.2 单实例运行

```bash
./build/solve_cvrp --instance data/samples/toy_21.vrp --init savings --ls full --max-iter 400
```

参数说明：

- `--init nn|savings`
- `--ls none|full`
- `--max-iter N`
- `--best-improvement`（默认是 first-improvement）

### 6.3 测试

```bash
ctest --test-dir build --output-on-failure
```

## 7. 与公开 benchmark / OR-Tools 对比

## 7.1 数据集建议

- 使用 CVRPLIB 的 `A/B/E/P` 系列实例
- 将 `.vrp` 文件放到 `data/cvrplib/`

## 7.2 跑批

```powershell
powershell -ExecutionPolicy Bypass -File scripts/run_benchmark.ps1 `
  -InstancesDir data/cvrplib `
  -SolverPath build/solve_cvrp.exe `
  -OutputCsv results/benchmark.csv
```

## 7.3 对比口径（重点）

和 OR-Tools 对比时必须统一：

- 相同实例集
- 相同距离定义（EUC_2D）
- 相同时间预算（例如每例 10s）
- 相同硬件与线程配置

建议指标：

- 总距离（越小越好）
- 相对 BKS 的 Gap（%）
- 平均耗时与 P95 耗时
- 可行率（是否出现 infeasible）

## 7.4 OR-Tools 基线思路（不抄代码）

- 参考 OR-Tools Routing 的建模方式（距离回调、容量维度）
- 将 OR-Tools 结果作为“外部强基线”
- 本项目保持独立 C++ 实现，便于展示自研启发式能力

## 8. 开源借鉴边界说明

借鉴思路：

- OR-Tools：问题建模、benchmark 对比方法
- VROOM：工程模块组织、CLI 工具化表达

独立实现：

- CVRPLIB 解析器、距离矩阵
- NN/Savings 构造、Relocate/Swap/2-opt 实现
- 局部搜索流程、实验脚本、测试代码

即：借鉴“方法论和工程表达”，不复制其核心实现代码。

## 9. 简历项目描述（可直接使用）

项目：同城前置仓 CVRP 路径优化引擎（C++17）

- 面向即时零售末端配送场景，抽象并实现容量约束车辆路径问题（CVRP）求解器，支持 CVRPLIB 风格数据输入。
- 设计并实现两类初始解（Nearest Neighbor / Clarke-Wright Savings）与三类局部搜索算子（Relocate / Swap / 2-opt），形成可扩展启发式框架。
- 采用 CMake 进行模块化工程搭建，完成解析、求解、评估、测试闭环，支持命令行参数化运行与批量 benchmark。
- 对齐 OR-Tools benchmark 口径进行结果对比，输出总距离、耗时、可行率等指标，为后续接入时窗和动态插单提供基础。

可补一句量化（你跑完实验后替换）：

- 在 A-n32-k5 等公开实例上，相比纯构造解平均里程下降 `X%`，在 `Y ms` 内稳定给出可行解。

## 10. 面试问答（高频）

1. 为什么不用精确算法而用启发式？  
   同城配送属于 NP-hard，线上需要秒级稳定输出。启发式在“解质量/时延”之间可控，适合生产环境一期落地。

2. Savings 与 NN 的角色是什么？  
   NN 极快可兜底；Savings 质量更好作为默认基线。工程上两者并存可提高鲁棒性。

3. 局部搜索为什么选这三个算子？  
   Relocate 负责跨路径重分配，Swap 改善路径间点位匹配，2-opt 消除路径内部交叉，覆盖主要结构性改进来源。

4. 如何保证解可行？  
   算子执行前做容量约束检查，执行后统一做 route load 与 solution feasible 校验。

5. 如何做性能优化？  
   可从增量代价、候选邻接、算子剪枝、并行评估入手；当前版本优先保证正确性和可解释性。

6. 和 OR-Tools 的关系？  
   OR-Tools 是强基线和建模参考，本项目是独立实现，用于体现算法与 C++ 工程能力。

## 11. 下一步升级建议

- 增加 `Tabu Search`/`SA`
- 增加 CVRPTW（时窗）与软约束惩罚
- 支持 GeoJSON/订单 CSV 输入与可视化输出
- 接入线上调度系统的滚动优化接口
