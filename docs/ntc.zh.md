# NTC

<!--
已知问题 (不需要再提醒):
1. 应为最小化最大误差, 代码写最小二乘. 代码参数需调整, 还没改.
2. 代码中写 p = ((p * u) >> 15) + kC[i], 未保证算术右移.
-->

[ntc.hpp](../Core/Inc/ntc.hpp) 求解一维非线性反演:

$$
D \longmapsto R_T \longmapsto t
$$

## LnQ24
$$
\texttt{LnQ24}(x) \approx \ln x \cdot 2^{24},\quad x \in \{1,\dots,4095\}
$$

实现:

$$
e = \lfloor \log_2 x \rfloor = 31 - \texttt{clz}(x)\\
x = 2^e (1 + v(x)),\quad v(x) \in [0,1)\\
u = x \cdot 2^{15-e} - 2^{15} = 2^{15} v
$$

其中, $\texttt{clz}(x)$ 表示 $x$ 在二进制下的前导零个数.

记 $\mathcal U = \{u(x) \mid x \in \{1,\dots,4095\}\}$.

$$
\ln x = e \ln 2 + \ln(1+v(x))
$$

$\ln(1+v)$ 有结论 (证明见 [series](assets/ntc-ln-series.zh.md)):

$$
\ln(1+v) = v \sum_{k \ge 0} \frac{(-1)^k v^k}{k+1}
$$

多项式拟合, 使用 Hornor 递推:

$$
L(v) = 2^{24} \ln(1+v)\\
c = (c_0,c_1,\dots,c_6)\\
c = \arg \min_c \sup_{u \in \mathcal U} \bigl\lvert H_c(u) - L(v) \bigr\rvert\\
$$

$$
p_6 = c_6 \\
p_k = \left\lfloor \frac{p_{k+1}u}{2^{15}} \right\rfloor + c_k,\quad k = 5,\dots,0 \\
H_c(u) \coloneqq p_0
$$

输出:

$$
\texttt{LnQ24}(x) = e C_{\ln 2} + H_c(u(x))\\
C_{\ln 2} = 11629080 \approx 2^{24} \ln 2
$$

## NTC 分压模型

<img src="assets/ntc-circuit.drawio.svg" alt="Example circuit diagram" width="25%" align="right" hspace="5" vspace="5">

设 NTC 电阻为 $R_T$. $B = 3950\,\mathrm{K}$. 25°C 时, $R_{25}=10\,\mathrm{k\Omega}$.  
$R_T$ 一端接地, 另一端接上拉电阻 $R_p = 10\,\mathrm{k\Omega}$ 和一个 12-bit ADC. 电路如右图所示.

设 ADC 采样电压为 $V$, $V_\text{REF}=V_\text{DD}$. 设 ADC 数字码为 $D$, $D \in \{0,\dots,4095\}$.

$$
\begin{aligned}
V &= V_\text{REF} \cdot \frac{R_T}{R_T + R_p} \\
D &= \text{clamp}( \left\lfloor 4096 \times \frac{V}{V_\text{REF}} \right\rfloor,\ 0,\ 4095)
\end{aligned}
$$

化简得:

$$
\frac{R_T}{10\,\mathrm{k\Omega}} \in [\frac{D}{4096-D},\frac{D+1}{4095-D})\\
\frac{R_T}{10\,\mathrm{k\Omega}} \approx \frac{D}{4096-D}
$$

## 温度多项式

$$
d = \text{clamp}(D,\ 1,\ 4095)\\
x = \ln d - \ln(4096-d) \approx \ln \frac{R_T}{10\,\mathrm{k\Omega}}\\
l = \texttt{LnQ24}(d) - \texttt{LnQ24}(4096 - d) \approx 2^{24} x
$$

多项式拟合.

拟合采样点取 NTC 电阻的 [温度-阻值表](../data/ntc-tr-table.csv):

$$
\mathcal S = \{(T_i,R_i) \mid i=1,\dots,146 \}\\
l_i = 2^{24} \ln \frac{R_i}{10\,\mathrm{k\Omega}},\quad y_i = 2^{16} \cdot 10^3 T_i / \mathrm{^\circ C}\\
b = (b_0,\dots,b_5) = \arg \min_b \max_{1 \le i \le 146} \bigl\lvert H_b(l_i) - y_i \bigr\rvert
$$

$$
y_5 = b_5\\
y_k = \left\lfloor \frac{y_{k+1}l}{2^{24}} \right\rfloor + b_k,\quad k = 4,\dots,0\\
H_b(l) \coloneqq y_0
$$

$$
t / \mathrm{m ^\circ C} = \text{clamp}(\left\lfloor \frac{H_b(l) + 2^{15}}{2^{16}} \right\rfloor,\ -40000,\ 105000) \\
T / \mathrm{^\circ C} = 10^{-3} t / \mathrm{m ^\circ C} \\
$$
