# NTC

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
u(x) = x \cdot 2^{11-e(x)} - 2^{11} = 2^{11} v(x),\quad u(x) \in \mathbb N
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
p_k = \left\lfloor \frac{p_{k+1}u}{2^{11}} \right\rfloor + c_k,\quad k = 5,\dots,0 \\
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
D(T) = \text{clamp}( \left\lfloor 4096 \frac{R(T)}{R(T) + R_p} \right\rfloor,\ 0,\ 4095)\\
\frac{R(T)}{10\,\mathrm{k\Omega}} \approx \frac{D(T)}{4096-D(T)}
$$

定义:

$$
\begin{aligned}
d(T) &= \text{clamp}(D(T),\ 1,\ 4095)\\
l(T) &= \texttt{LnQ24}(d(T)) - \texttt{LnQ24}(4096 - d(T))\\
\rho(T_a,T_b) &= \left\lvert \frac{10^3 \cdot (T_a - T_b) / \mathrm{^\circ C}}{D(T_a) - D(T_b)} \right\rvert,\quad D(T_a) \neq D(T_b)
\end{aligned}
$$

## 温度多项式

多项式拟合. 拟合采样点取 NTC 电阻的 [温度-阻值表](../data/ntc-tr-table.csv).

$$
F_b(T) = \text{clamp}(\left\lfloor \frac{H_b(l(T))}{2^{16}} \right\rfloor,\ -40000,\ 105000)
$$

$$
\mathcal S = \{(T_i,R_i) \mid i=1,\dots,n \},\quad n = 146
$$

$$
\rho_i = \rho(T_{\max\{i-1,1\}}, T_{\min\{i+1,n\}})
$$

$$
b = (b_0,\dots,b_5),\quad b_k \in \mathbb Z\\
b = \arg \min_b \max_{1 \le i \le n} \frac{1}{\rho_i} \bigl\lvert F_b(T_i) - 10^3 \frac{T_i}{\mathrm{^\circ C}} \bigr\rvert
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

## 说明：关于系数拟合目标

实测发现，[ntc-polyfit](../tools/ntc-polyfit/) 可以轻易将全部 4096 个 ADC 码对应温度的拟合残差的最大值降低到几 m°C 的级别；同时在全温度范围上，可以近似做到“室温附近精度最佳”。所以最终拟合目标并未采用加权方案。

同时，考虑到算法实现难度，对 $(T,\ln R)$ 做线性插值：根据每个 ADC 码 $D$ 由分压模型 $R_D = R_p \cdot \frac{D}{4096-D}$ 反推对应对应的理想 NTC 电阻 $R_D$，计算由 $(T,\ln R)$ 线性插值得到的温度 $T_D$ 作为拟合目标。

故在温度多项式系数的拟合过程中，目标是

$$
b = \arg \min_b \max_{0 \le D < 4096} \bigl\lvert F_b(T_D) - 10^3 \frac{T_D}{\mathrm{^\circ C}} \bigr\rvert
$$

注意：上式只约束 4096 个采样点。温度连续变化时，$T_D$ 位于每个 ADC 码对应温度区间的热端，故误差在区间冷端累积到约 1 个 LSB；全温度范围 (-40°C~105°C) 内的实际最大绝对误差约为 0.16°C，最坏点在 $T \approx 104.74\,\mathrm{^\circ C}$ ($D = 224$)。

特此说明。

## 注释
上述过程是完整的. 为便于理解, 现作说明:
- 除 $T$, $t$, $T_i$, $R$, $R_p$ 外, 文中数均为无量纲数. `Qn` 表示对应实数为该整数除以 $2^n$.
- **LnQ24**: $u$ 是 $v$ 的 `Q11` 定点数. $c_k$ 是 `Q24` 定点数. 通过 minimax 准则选择 $c$, 使 $F_c$ 在最大绝对误差意义下逼近 $2^{24}\ln x$.
- **分压模型**: $l \approx 2^{24} \ln(R/R_p)$. $\rho$ 以 m°C/LSB 为单位, 近似于 ADC 在某温度区间内的分辨率.
- **温度多项式**: $b_k$ 是无量纲 `Q16` 定点数. $F_b$ 的 $\text{clamp}$ 边界 $[-40000,105000]$ 以 m°C 为单位. 通过加权 minimax 准则选择 $b$, 使 $F_b$ 对 $T / \mathrm{m ^\circ C}$ 的最大等效 LSB 误差最小.
