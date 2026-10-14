# NTC

<!--
已知问题 (不需要再提醒):
1. 应为最小化最大误差, 代码写最小二乘. 代码参数需调整, 还没改.
2. 代码中写 p = ((p * u) >> 15) + kC[i], 未保证算术右移.
3. 所有拟合参数都需要重新量化, 请忽略代码内的数值及注释.
-->

[ntc.hpp](../Core/Inc/ntc.hpp) 求解一维非线性反演:

$$
D \longmapsto T
$$

## LnQ24
$$
\texttt{LnQ24}(x) \approx \ln x \cdot 2^{24},\quad x \in \{1,\dots,4095\}
$$

实现:

$$
e(x) = \lfloor \log_2 x \rfloor = 31 - \texttt{clz}(x)\\
x = 2^{e(x)} (1 + v(x)),\quad v(x) \in [0,1)\\
u(x) = x \cdot 2^{15-e(x)} - 2^{15} = 2^{15} v(x),\quad u(x) \in \mathbb N
$$

其中, $\texttt{clz}(x)$ 表示 $x$ 在二进制下的前导零个数.

$$
\ln x = e(x) \ln 2 + \ln(1+v(x))
$$

$\ln(1+v)$ 有结论 (证明见 [series](assets/ntc-ln-series.zh.md)):

$$
\ln(1+v) = v \sum_{k \ge 0} \frac{(-1)^k v^k}{k+1}
$$

多项式拟合, 使用 Horner 递推.

$$
F_c(x) = e(x) C_{\ln 2} + H_c(u(x))\\
C_{\ln 2} = 11629080 \approx 2^{24} \ln 2
$$

$$
c = (c_0,\dots,c_6),\quad c_k \in \mathbb Z\\
c = \arg \min_c \max_{1 \le x \le 4095} \bigl\lvert F_c(x) - 2^{24} \ln x \bigr\rvert\\
$$

$$
p_6 = c_6 \\
p_k = \left\lfloor \frac{p_{k+1}u}{2^{15}} \right\rfloor + c_k,\quad k = 5,\dots,0 \\
H_c(u) \coloneqq p_0
$$

$$
\texttt{LnQ24}(x) = F_c(x)\\
$$

## NTC 分压模型

<img src="assets/ntc-circuit.drawio.svg" alt="Example circuit diagram" height="250" align="right" hspace="5" vspace="5">

NTC 电阻一端接地, 另一端接上拉电阻 $R_p = 10\,\mathrm{k\Omega}$ 和一个 12-bit ADC. 电路如右图所示.

设 NTC 的有效温度范围为 $\mathcal T$. 对每个 $T \in \mathcal T$, 令 $R(T)$ 表述 NTC 电阻, $D(T)$ 表示 12 位 ADC 输出码. $V_\text{REF}=V_\text{DD}$, $D(T) \in \{0,\dots,4095\}$.

$$
D = \text{clamp}( \left\lfloor 4096 \frac{R}{R + R_p} \right\rfloor,\ 0,\ 4095)\\
\frac{R}{10\,\mathrm{k\Omega}} \approx \frac{D}{4096-D}
$$

定义:

$$
\begin{aligned}
d(T) &= \text{clamp}(D(T),\ 1,\ 4095)\\
l(T) &= \texttt{LnQ24}(d(T)) - \texttt{LnQ24}(4096 - d(T))
\end{aligned}
$$

## 温度多项式

多项式拟合. 拟合采样点取 NTC 电阻的 [温度-阻值表](../data/ntc-tr-table.csv).

$$
F_b(T) = \text{clamp}(\left\lfloor \frac{H_b(l(T))}{2^{16}} \right\rfloor,\ -40000,\ 105000)
$$

$$
\mathcal S = \{(T_i,R_i) \mid i=1,\dots,146 \}
$$

$$
b = (b_0,\dots,b_5),\quad b_k \in \mathbb Z\\
b = \arg \min_b \max_{1 \le i \le 146} \bigl\lvert F_b(T_i) - 10^3 T_i / \mathrm{^\circ C} \bigr\rvert
$$

$$
y_5 = b_5\\
y_k = \left\lfloor \frac{y_{k+1}l}{2^{24}} \right\rfloor + b_k,\quad k = 4,\dots,0\\
H_b(l) \coloneqq y_0
$$

$$
t / \mathrm{m ^\circ C} = F_b(T) \\
T / \mathrm{^\circ C} \approx 10^{-3} t / \mathrm{m ^\circ C} \\
$$

## 注释
上述过程是完整的. 为便于理解, 现作说明:
- 除 $T$, $t$, $T_i$, $R$, $R_p$ 外, 文中数均为无量纲数. `Qn` 表示对应实数为该整数除以 $2^n$.
- **LnQ24**: $u$ 是 $v$ 的 `Q15` 定点数. $c_k$ 是 `Q24` 定点数. 通过 minimax 准则选择 $c$, 使 $F_c$ 大绝对误差意义下逼近 $2^{24}\ln x$.
- **分压模型**: $l \approx 2^{24} \ln(R/R_p)$.
- **温度多项式**: $b_k$ 是无量纲 `Q16` 定点数. $F_b$ 的 $\text{clamp}$ 边界 $[-40000,105000]$ 是以 m°C 为单位的温度数值. 通过 minimax 准则选择 $b$, 使 $F_b$ 在最大绝对误差意义下逼近 $10^3 T / \mathrm{^\circ C}$.
