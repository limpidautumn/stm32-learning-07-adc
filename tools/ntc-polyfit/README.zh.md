# tools/ntc-polyfit

一个离线拟合工具。

读取 NTC 温度-阻值表，用差分进化 (DE) 算法拟合 [`Core/Inc/ntc.hpp`](../../Core/Inc/ntc.hpp) 中 `LnQ24` (下文称 Ln 多项式) 与 `Millidegrees` (下文称温度多项式) 两级定点多项式，并生成系数头文件 [`Core/Inc/ntc_coeff.hpp`](../../Core/Inc/ntc_coeff.hpp)。

## 算法原理

`de.hpp` 基于 DE/rand/1/bin 构建，有少量适应性更改 (见下文)。

Storn, Rainer & Price, Kenneth. (1997). Differential Evolution - A Simple and Efficient Heuristic for Global Optimization over Continuous Spaces. Journal of Global Optimization. 11. 341-359. 10.1023/A:1008202821328. [PDF - Metabolic economics](https://www.metabolic-economics.de/pages/seminar_theoretische_biologie_2007/literatur/schaber/Storn1997JGlobOpt11.pdf).

**变异离散化**

DE/rand/1/bin 中的连续变异是

$$
\mathbf{v}^* = \mathbf{x}_{r1} + F (\mathbf{x}_{r2} - \mathbf{x}_{r3})
$$

项目中，待拟合的参数向量 $\mathbf{x}$ 是定点精度的多项式系数。

$$
\mathbf{x} = (x_1,\dots,x_D) \\
x_j \in \mathbb Z,\quad -2^{31} \le x_j \le 2^{31} - 1, \quad j = 1,\dots,D
$$

定义

$$
m_j = F (x_{r2,j} - x_{r3,j})
$$

当 $\lvert m_j \rvert < 0.5$ 时，直接将 $m_j$ 四舍五入会导致差分信息被抹掉，多样性急剧下降。

这里使用随机取整，以确保 $\mathbb E[v_j] = v_j^*$。

$$
v_j = x_{r_1,j} + \lfloor m_j \rfloor + B_j,\quad B_j \sim \text{Bernoulli}(m_j - \lfloor m_j \rfloor)
$$

生成 mutant vector $\mathbf{v}$。

**二项交叉**

与原始 DE/rand/1/bin 一致。

$$
j_r \sim \text{Uniform}(\lbrace 1,\dots,D \rbrace)\\
R_j \sim \text{Uniform}( [0,1) ),\qquad j = 1,\dots,D
$$

$$
u_j = \begin{cases}
v_j, & R_{j} \le CR \lor j = j_r, \\
x_j, & \text{otherwise}.
\end{cases},\qquad j = 1,\dots,D
$$

生成 trial vector $\mathbf{u}$。

**新增: 停滞保护**

若取整后 $\mathbf{u} = \mathbf{x}$ (即 trial vector 与 target vector 一致)，则随机挑一维 $\pm 1$，避免浪费一次评估。

实现时，复用强制交叉维度 $j_r$。

$$
k = j_r,\quad \delta \sim \text{Uniform}(\lbrace +1,-1 \rbrace),\quad u_k \larr u_k + \delta
$$

**贪婪选择**

与原始 DE/rand/1/bin 一致，生成下一代参数向量 $\mathbf{x}$。

## 工作流程

1. 先将 [`Core/Inc/ntc.hpp`](../../Core/Inc/ntc.hpp) 拷贝至 `include/ntc.hpp`，然后构建，以确保生产和拟合过程中所用的代码一致。
2. 读取 `--tr-table` 指定的温度-阻值表，按分压模型换算，并插值出全部 4096 个 ADC 码对应的理想温度 (m°C)。
3. 拟合 Ln 多项式的 Q24 系数，使 $x = 1,\dots,4095$ 上的最大误差最小。
4. 固定 Ln 多项式系数，拟合温度多项式的 Q16 系数，使所有 ADC 码上的最大温度误差最小。
5. 联合精细调整 (可选)：将以上两步结果作为初始值，微调两组系数。默认跳过。
6. 写出系数头文件 [`Core/Inc/ntc_coeff.hpp`](../../Core/Inc/ntc_coeff.hpp)，并在文件头注释中记录两项最大误差。

## 目录结构

```
tools/ntc-polyfit/
├── CMakeLists.txt     # 构建配置
├── include
│   ├── de.hpp         # 整型 DE/rand/1/bin 并行求解器
│   ├── presets.hpp    # 多项式阶数配置, 代价函数及各步骤的 DE 求解预设
│   ├── ntc.hpp        # 多项式递推方法, 从 Core/Inc/ntc.hpp 同步
│   ├── ntc_coeff.hpp  # 系数视图与存储
│   ├── isv_calc.hpp   # 各 ADC 码对应的理想温度查找表
│   ├── fit.hpp        # 拟合入口
│   ├── args.hpp       # 命令行解析
│   └── output.hpp     # 结果头文件生成
└── src                # 各模块实现及 main.cpp
```

## 用法

### 安装依赖

依赖 Clang 及对应版本的 `libomp-dev`。

### 参数配置

在 [`include/presets.hpp`](./include/presets.hpp) 中配置：

| 参数, 默认值 | 说明 |
| :--- | :--- |
| `kNpPerD = 10` | 种群规模相对维度的倍数 $\frac{\text{NP}}{D}$ |
| `kMaxG = 1e4` | 迭代次数 $G_\text{max}$ |
| `kF = 0.5` | 差分权重 $F$ |
| `kCr = 0.5` | 交叉概率 $CR$ |
| `kSeed = 42` | 根随机种子 |
| `FitLn::kNumTerms = 5` | Ln 多项式项数 |
| `FitTemp::kNumTerms = 6` | 温度多项式项数 |
| `kSkipFitJoint = true` | 是否跳过联合精修 |
| `FitJoint::LnRadius`</br>`FitJoint::TempRadius` | 联合精修的初始搜索半径 |

命令行参数：

```bash
ntc-polyfit --tr-table=<path> --out-header=<path> [--log=<path>]
```

| 参数 | 必填 | 说明 |
| :--- | :--: | :--- |
| `--tr-table` | 是 | CSV 格式的温度-阻值表</br>表头 `T/°C, R/Ω`</br>表征目标 NTC 电阻的温度特性 |
| `--out-header` | 是 | 生成的系数头文件路径</br>应为 [`Core/Inc/ntc_coeff.hpp`](../../Core/Inc/ntc_coeff.hpp) |
| `--log` | 否 | 日志文件; 缺省输出到 stderr |

### 构建与运行

返回项目 `stm32-learning-07-adc` 根目录后执行

```bash
./scripts/fit_ntc.sh        # Release mode
./scripts/fit_ntc.sh Debug  # Debug mode
```
