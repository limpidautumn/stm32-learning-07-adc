# 牛顿–墨卡托级数

求证:
$$
\frac{\ln(1+v)}{v} = \sum_{n = 0}^\infty \frac{(-1)^n v^n}{n+1},\quad v \in [0,1]
$$

证明:

等式左边可以连续延拓至 $v=0$.
$$
\lim_{v \to 0} \frac{\ln(1+v)}{v} = 1
$$

等式右边可以幂级数在 $0$ 的值为其常数项 $1$.
$$
\sum_{n \ge 0} \frac{(-1)^n v^n}{n+1} \bigg|_{v=0} = 1
$$

故在延拓意义下, $v=0$ 时等式成立. 以下设 $v \in (0,1]$.

$$
\frac{1}{1+t} = \sum_{n=0}^{N-1} (-1)^n t^n + \frac{(-1)^N t^N}{1+t}
$$

$$
\int_0^v \frac{dt}{1+t} = \sum_{n=0}^{N-1} (-1)^n \int_0^v t^n dt + \int_0^v \frac{(-1)^N t^N}{1+t} dt
$$

$$
\ln(1+v) = \sum_{n=0}^{N-1} \frac{(-1)^n v^{n+1}}{n+1} + R_N(v),\quad R_N(v) = (-1)^N \int_0^v \frac{t^N}{1+t}dt
$$

$$
\lvert R_N(v) \rvert = \int_0^v \frac{t^N}{1+t}dt \le \int_0^v t^N dt = \frac{v^{N+1}}{N+1} \le \frac{1}{N+1} \to 0\\
R_N(\cdot)\rightrightarrows 0\quad(N \to \infty,\ v \in (0,1]).
$$

令 $N \to \infty$, 因 $R_N(v)\to 0$ 得:

$$
\ln(1+v) = \sum_{n=0}^\infty \frac{(-1)^n v^{n+1}}{n+1}\\
\frac{\ln(1+v)}{v} = \sum_{n=0}^\infty \frac{(-1)^n v^n}{n+1},\quad v \in (0,1]
$$

结合对 $v=0$ 的连续延拓, 等式在整个 $[0,1]$ 上成立.
