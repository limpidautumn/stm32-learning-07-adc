# tools/ntc-polyfit

An offline fitting tool.

It reads an NTC temperature-resistance table, uses a differential evolution (DE) algorithm to fit the two-stage fixed-point polynomials in [`Core/Inc/ntc.hpp`](../../Core/Inc/ntc.hpp) — `LnQ24` (hereafter the Ln polynomial) and `Millidegrees` (hereafter the temperature polynomial) — and generates the coefficient header [`Core/Inc/ntc_coeff.hpp`](../../Core/Inc/ntc_coeff.hpp).

## Algorithm Principles

`de.hpp` is based on DE/rand/1/bin, with a few adaptive changes (see below).

Storn, Rainer & Price, Kenneth. (1997). Differential Evolution - A Simple and Efficient Heuristic for Global Optimization over Continuous Spaces. Journal of Global Optimization. 11. 341-359. 10.1023/A:1008202821328. [PDF - Metabolic economics](https://www.metabolic-economics.de/pages/seminar_theoretische_biologie_2007/literatur/schaber/Storn1997JGlobOpt11.pdf).

**Mutation Discretization**

The continuous mutation in DE/rand/1/bin is

$$
\mathbf{v}^* = \mathbf{x}_{r1} + F (\mathbf{x}_{r2} - \mathbf{x}_{r3})
$$

In this project, the parameter vector $\mathbf{x}$ to be fitted consists of fixed-point polynomial coefficients.

$$
\mathbf{x} = (x_1,\dots,x_D) \\
x_j \in \mathbb Z,\quad -2^{31} \le x_j \le 2^{31} - 1, \quad j = 1,\dots,D
$$

Define

$$
m_j = F (x_{r2,j} - x_{r3,j})
$$

When $\lvert m_j \rvert < 0.5$, rounding $m_j$ directly would erase the differential information and sharply reduce diversity.

Random rounding is used here to ensure that $\mathbb E[v_j] = v_j^*$.

$$
v_j = x_{r_1,j} + \lfloor m_j \rfloor + B_j,\quad B_j \sim \text{Bernoulli}(m_j - \lfloor m_j \rfloor)
$$

This produces the mutant vector $\mathbf{v}$.

**Binomial Crossover**

Same as the original DE/rand/1/bin.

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

This produces the trial vector $\mathbf{u}$.

**New: Stagnation Protection**

If after rounding $\mathbf{u} = \mathbf{x}$ (that is, the trial vector is the same as the target vector), then one dimension is chosen at random and changed by $\pm 1$ to avoid wasting an evaluation.

In the implementation, the forced crossover dimension $j_r$ is reused.

$$
k = j_r,\quad \delta \sim \text{Uniform}(\lbrace +1,-1 \rbrace),\quad u_k \larr u_k + \delta
$$

**Greedy Selection**

Same as the original DE/rand/1/bin; this produces the parameter vector $\mathbf{x}$ for the next generation.

## Workflow

1. First copy [`Core/Inc/ntc.hpp`](../../Core/Inc/ntc.hpp) to `include/ntc.hpp`, then build, so that the production and fitting code use the same implementation.
2. Read the temperature-resistance table specified by `--tr-table`, convert it using the voltage-divider model, and interpolate the ideal temperature (m°C) for all 4096 ADC codes.
3. Fit the Q24 coefficients of the Ln polynomial so that the maximum error over $x = 1,\dots,4095$ is minimized.
4. Fix the Ln polynomial coefficients and fit the Q16 coefficients of the temperature polynomial so that the maximum temperature error over all ADC codes is minimized.
5. Optional joint refinement: use the results of the two steps above as the initial values and fine-tune both sets of coefficients. This is skipped by default.
6. Write the coefficient header [`Core/Inc/ntc_coeff.hpp`](../../Core/Inc/ntc_coeff.hpp), and record the two maximum errors in a comment at the top of the file.

## Directory Structure

```
tools/ntc-polyfit/
├── CMakeLists.txt     # Build configuration
├── include
│   ├── de.hpp         # Integer DE/rand/1/bin parallel solver
│   ├── presets.hpp    # Polynomial-degree configuration, cost functions, and DE solver presets for each step
│   ├── ntc.hpp        # Polynomial recurrence methods, synchronized from Core/Inc/ntc.hpp
│   ├── ntc_coeff.hpp  # Coefficient view and storage
│   ├── isv_calc.hpp   # Ideal-temperature lookup table for each ADC code
│   ├── fit.hpp        # Fitting entry point
│   ├── args.hpp       # Command-line parsing
│   └── output.hpp     # Result header generation
└── src                # Module implementations and main.cpp
```

## Usage

### Installing Dependencies

Requires Clang and a matching version of `libomp-dev`.

### Parameter Configuration

Configure the following in [`include/presets.hpp`](./include/presets.hpp):

| Parameter, default value | Description |
| :--- | :--- |
| `kNpPerD = 10` | Population size as a multiple of the dimension, $\frac{\text{NP}}{D}$ |
| `kMaxG = 1e4` | Number of iterations, $G_\text{max}$ |
| `kF = 0.5` | Differential weight $F$ |
| `kCr = 0.5` | Crossover probability $CR$ |
| `kSeed = 42` | Root random seed |
| `FitLn::kNumTerms = 5` | Number of terms in the Ln polynomial |
| `FitTemp::kNumTerms = 6` | Number of terms in the temperature polynomial |
| `kSkipFitJoint = true` | Whether to skip joint refinement |
| `FitJoint::LnRadius`</br>`FitJoint::TempRadius` | Initial search radii for joint refinement |

Command-line arguments:

```bash
ntc-polyfit --tr-table=<path> --out-header=<path> [--log=<path>]
```

| Argument | Required | Description |
| :--- | :--: | :--- |
| `--tr-table` | Yes | Path to the temperature-resistance table in CSV format</br>Header: `T/°C, R/Ω`</br>Describes the target NTC's resistance-temperature behavior |
| `--out-header` | Yes | Path of the generated coefficient header</br>This should be [`Core/Inc/ntc_coeff.hpp`](../../Core/Inc/ntc_coeff.hpp) |
| `--log` | No | Log file; by default, output goes to stderr |

### Build and Run

From the root of the `stm32-learning-07-adc` project, run

```bash
./scripts/fit_ntc.sh        # Release mode
./scripts/fit_ntc.sh Debug  # Debug mode
```
