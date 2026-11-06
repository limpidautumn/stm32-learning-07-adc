# NTC

[ntc.hpp](../Core/Inc/ntc.hpp) solves the one-dimensional nonlinear inverse problem

$$
D \longmapsto T
$$

## LnQ24
$$
\texttt{LnQ24}(x) \approx \ln x \cdot 2^{24},\quad x \in \{1,\dots,4095\}
$$

Implementation:

$$
e(x) = \lfloor \log_2 x \rfloor = 31 - \texttt{clz}(x)\\
x = 2^{e(x)} (1 + v(x)),\quad v(x) \in [0,1)\\
u(x) = x \cdot 2^{11-e(x)} - 2^{11} = 2^{11} v(x),\quad u(x) \in \mathbb N
$$

Here, $\texttt{clz}(x)$ is the number of leading zeros in the binary representation of $x$.

$$
\ln x = e(x) \ln 2 + \ln(1+v(x))
$$

For $\ln(1+v)$, we have the following result (the proof is in [series](ntc-ln-series.md)):

$$
\ln(1+v) = v \sum_{k \ge 0} \frac{(-1)^k v^k}{k+1}
$$

The polynomial is fitted using Horner's recurrence.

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

## NTC Voltage Divider Model

<img src="assets/ntc-circuit.drawio.svg" alt="Example circuit diagram" height="250" align="right" hspace="5" vspace="5">

One end of the NTC resistor is connected to ground, and the other end is connected to a pull-up resistor $R_p = 10\,\mathrm{k\Omega}$ and a 12-bit ADC. The circuit is shown on the right.

Let the effective temperature range of the NTC be $\mathcal T$. For each $T \in \mathcal T$, let $R(T)$ denote the NTC resistance and $D(T)$ the 12-bit ADC output code. $V_\text{REF}=V_\text{DD}$, and $D(T) \in \{0,\dots,4095\}$.

$$
D(T) = \text{clamp}( \left\lfloor 4096 \frac{R(T)}{R(T) + R_p} \right\rfloor,\ 0,\ 4095)\\
\frac{R(T)}{10\,\mathrm{k\Omega}} \approx \frac{D(T)}{4096-D(T)}
$$

Define:

$$
\begin{aligned}
d(T) &= \text{clamp}(D(T),\ 1,\ 4095)\\
l(T) &= \texttt{LnQ24}(d(T)) - \texttt{LnQ24}(4096 - d(T))\\
\rho(T_a,T_b) &= \left\lvert \frac{10^3 \cdot (T_a - T_b) / \mathrm{^\circ C}}{D(T_a) - D(T_b)} \right\rvert,\quad D(T_a) \neq D(T_b)
\end{aligned}
$$

## Temperature Polynomial

Polynomial fitting. The fitting samples come from the NTC resistance [temperature-resistance table](../data/ntc-tr-table.csv).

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

## Note: About the Coefficient-Fitting Objective

In practice, we found that [ntc-polyfit](../tools/ntc-polyfit/) can easily reduce the maximum temperature-fitting residual across all 4096 ADC codes to the level of a few m°C. Over the full temperature range, it can also approximately achieve "best accuracy near room temperature." Therefore, the final fitting objective did not use a weighting scheme.

At the same time, to keep the algorithm easy to implement, we perform linear interpolation on $(T,\ln R)$: for each ADC code $D$, the voltage-divider model $R_D = R_p \cdot \frac{D}{4096-D}$ is used to infer the corresponding ideal NTC resistance $R_D$, and the temperature $T_D$ obtained by linear interpolation on $(T,\ln R)$ is used as the fitting target.

Therefore, when fitting the temperature-polynomial coefficients, the objective is

$$
b = \arg \min_b \max_{0 \le D < 4096} \bigl\lvert F_b(T_D) - 10^3 \frac{T_D}{\mathrm{^\circ C}} \bigr\rvert
$$

Note: the equation above constrains only the 4096 sample points. As the temperature changes continuously, $T_D$ lies at the hot end of the temperature interval corresponding to each ADC code, so the error accumulates to about 1 LSB at the cold end of the interval. The actual maximum absolute error over the full temperature range (-40°C to 105°C) is about 0.16°C, and the worst point is at $T \approx 104.74\,\mathrm{^\circ C}$ ($D = 224$).

This note is included for clarification.

## Notes
The derivation above is complete. For ease of understanding, we provide the following notes:
- Except for $T$, $t$, $T_i$, $R$, and $R_p$, all quantities in this document are dimensionless. `Qn` means that the corresponding real number is the integer divided by $2^n$.
- **LnQ24**: $u$ is the `Q11` fixed-point representation of $v$. $c_k$ is a `Q24` fixed-point value. The minimax criterion is used to choose $c$, so that $F_c$ approximates $2^{24}\ln x$ in the sense of minimum maximum absolute error.
- **Voltage divider model**: $l \approx 2^{24} \ln(R/R_p)$. $\rho$ is in units of m°C/LSB and approximates the ADC resolution in a given temperature interval.
- **Temperature polynomial**: $b_k$ is a dimensionless `Q16` fixed-point value. The $\text{clamp}$ bounds of $F_b$, $[-40000,105000]$, are in m°C. The weighted minimax criterion is used to choose $b$, so that $F_b$ minimizes the maximum equivalent LSB error with respect to $T / \mathrm{m ^\circ C}$.
