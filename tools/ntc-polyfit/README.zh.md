# tools/ntc-polyfit

实现拟合算法，生成 [ntc_coeff.hpp](../../Core/Inc/ntc_coeff.hpp)。

目前写了一半。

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

## 目录结构

```
TODO
```

## 用法

### 安装依赖

依赖 Clang 及对应版本的 `libomp-dev`。

### 参数配置

1. 在 [`include/ntc_coeff.hpp`](./include/ntc_coeff.hpp) 中配置多项式项数
2. 在 [`include/presets.hpp`](./include/presets.hpp) 中配置差分进化相关参数

### 构建与运行

返回项目 `stm32-learning-07-adc` 根目录后执行

```bash
./scripts/fit_ntc.sh        # Release mode
./scripts/fit_ntc.sh Debug  # Debug mode
```
