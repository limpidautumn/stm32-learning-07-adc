# Newton–Mercator Series

Claim:
$$
\frac{\ln(1+v)}{v} = \sum_{n = 0}^\infty \frac{(-1)^n v^n}{n+1},\quad v \in [0,1]
$$

Proof:

The left-hand side can be extended continuously to $v=0$.
$$
\lim_{v \to 0} \frac{\ln(1+v)}{v} = 1
$$

At $0$, the value of the power series on the right-hand side is its constant term, $1$.
$$
\sum_{n \ge 0} \frac{(-1)^n v^n}{n+1} \bigg|_{v=0} = 1
$$

Therefore, in the sense of continuous extension, the equality holds at $v=0$. In what follows, assume $v \in (0,1]$.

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

Let $N \to \infty$. Since $R_N(v)\to 0$, we obtain:

$$
\ln(1+v) = \sum_{n=0}^\infty \frac{(-1)^n v^{n+1}}{n+1}\\
\frac{\ln(1+v)}{v} = \sum_{n=0}^\infty \frac{(-1)^n v^n}{n+1},\quad v \in (0,1]
$$

Combined with the continuous extension at $v=0$, the equality holds on the entire interval $[0,1]$.
