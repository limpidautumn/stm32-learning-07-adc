#pragma once

#include <omp.h>

#include <algorithm>
#include <array>
#include <cassert>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <cstring>
#include <limits>
#include <random>
#include <utility>
#include <vector>

namespace de {

namespace internal {

template <typename To, typename From>
To BitCast(const From& src) noexcept {
  static_assert(std::is_trivially_copyable_v<From>);
  static_assert(std::is_trivially_copyable_v<To>);
  static_assert(sizeof(From) == sizeof(To));
  To dst;
  std::memcpy(&dst, &src, sizeof dst);
  return dst;
}

}  // namespace internal

using Idx32 = std::uint32_t;  // 32-bit unsigned index
using Gene = std::int32_t;    // 32-bit signed gene

// Preconditions:
// threads > 0, seeds.size() == threads, D * NP <= 2^32 - 1,
// D != 0, NP >= 4, F in (0, 2], CR in [0, 1].
struct Config {
  Idx32 threads;                     // Number of threads
  std::vector<std::uint64_t> seeds;  // Random seeds for each thread
  Idx32 d;                           // Dimension
  Idx32 np;                          // Population
  Idx32 max_g;                       // Generations
  double f;                          // Differential weights
  double cr;                         // Crossover probability

  // Per-dimension inclusive initialization range: init_range[j] is the {lo, hi}
  // pair for dimension j, with lo <= hi. Must have exactly d entries.
  std::vector<std::array<Gene, 2>> init_range;
};

// CostFunc must be thread-safe and must not retain the g pointer.
template <class CostFunc>
class DifferentialEvolution {
 public:
  struct Solution {
    std::vector<Gene> genes;
    double cost;
  };

  DifferentialEvolution(Config cfg, CostFunc cost_func)
      : cfg_(std::move(cfg)),
        cr32_(ComputeCr32(cfg_.cr)),
        cost_func_(std::move(cost_func)) {
    assert(cfg_.threads != 0 && cfg_.threads == cfg_.seeds.size());
    assert(static_cast<std::uint64_t>(cfg_.d) * cfg_.np <=
           std::numeric_limits<std::uint32_t>::max());
    assert(cfg_.d != 0 && cfg_.np >= 4);
    assert(cfg_.f > 0 && cfg_.f <= 2);
    assert(cfg_.cr >= 0 && cfg_.cr <= 1);
    assert(cfg_.init_range.size() == cfg_.d);

    for (auto& g : genes_) g.resize(cfg_.np * cfg_.d);
    for (auto& c : costs_) c.resize(cfg_.np);
  }

  Solution Run() {
    const auto& d = cfg_.d;
    const auto& np = cfg_.np;

    std::vector<ThreadRng> thread_rngs;
    thread_rngs.reserve(cfg_.threads);
    for (Idx32 t = 0; t < cfg_.threads; ++t)
      thread_rngs.emplace_back(cfg_.seeds[t], 2 * d);

    omp_set_dynamic(0);

    // Population initialization
#pragma omp parallel for schedule(static) num_threads(cfg_.threads)
    for (Idx32 i = 0; i < np; ++i) {
      auto* g = &genes_[0][i * d];
      auto& c = costs_[0][i];
      auto& rng = thread_rngs[omp_get_thread_num()];
      for (Idx32 j = 0; j < d; ++j) {
        const auto& [lo, hi] = cfg_.init_range[j];
        g[j] = rng.RandI32(lo, hi);
      }
      c = cost_func_(g);
    }

    // Population iteration
    for (Idx32 gen = 0; gen < cfg_.max_g; ++gen) {
#pragma omp parallel for schedule(static) num_threads(cfg_.threads)
      for (Idx32 i = 0; i < np; ++i) {
        const auto b = gen & 1;
        Evolve(i, b, thread_rngs[omp_get_thread_num()]);
      }
    }

    // The last generation
    const bool cur_b = cfg_.max_g & 1;
    const auto& cur_g = genes_[cur_b];
    const auto& cur_c = costs_[cur_b];

    // The best individual
    const auto best_c = std::min_element(cur_c.begin(), cur_c.end());
    const Idx32 best_idx = best_c - cur_c.begin();
    const auto best_g_start = cur_g.begin() + best_idx * d;
    const auto best_g_end = cur_g.begin() + (best_idx + 1) * d;
    return {{best_g_start, best_g_end}, *best_c};
  }

 private:
  using Rng = std::mt19937_64;

  class ThreadRng {
   public:
    ThreadRng(std::uint64_t seed, std::size_t buf_size)
        : rng_(seed), buf_(buf_size) {}

    ThreadRng(const ThreadRng&) = delete;
    ThreadRng& operator=(const ThreadRng&) = delete;
    ThreadRng(ThreadRng&&) = default;
    ThreadRng& operator=(ThreadRng&&) = default;

    std::int32_t RandI32() {
      const std::uint32_t x_u32 = RandU32();
      return internal::BitCast<std::int32_t>(x_u32);
    }

    std::uint32_t RandU32() {
      if (has_half_) {
        has_half_ = false;
        return half_;
      }
      const std::uint64_t v = rng_();
      half_ = static_cast<std::uint32_t>(v >> 32);
      has_half_ = true;
      return static_cast<std::uint32_t>(v & 0xFFFFFFFFu);
    }

    // Returns a random integer in [0, n), slightly biased.
    std::uint32_t RandU32(std::uint32_t n) {
      return static_cast<std::uint32_t>(
          (static_cast<std::uint64_t>(RandU32()) * n) >> 32);
    }

    // Returns a random integer in [l, r], slightly biased.
    std::int32_t RandI32(std::int32_t l, std::int32_t r) {
      assert(l <= r);
      if (l == r) return l;
      const auto l_u32 = static_cast<std::uint32_t>(l);
      const auto r_u32 = static_cast<std::uint32_t>(r);
      const auto d = r_u32 - l_u32 + 1u;
      const auto res_u32 = d == 0 ? RandU32() : RandU32(d);
      return internal::BitCast<std::int32_t>(l_u32 + res_u32);
    }

    void FillBuf() {
      for (auto& x : buf_) x = RandU32();
    }

    template <typename T>
    std::uint32_t BufU32(T idx) const noexcept {
      return buf_[idx];
    }

    template <typename T>
    double BufD01(T idx) const noexcept {
      return UniformD01(buf_[idx]);
    }

   private:
    // Uniform double in [0, 1), 32-bit precision.
    static double UniformD01(std::uint32_t x) { return x * 0x1.0p-32; }

    Rng rng_;
    bool has_half_ = false;
    std::uint32_t half_ = 0;

    std::vector<std::uint32_t> buf_;
  };

  static std::uint32_t ComputeCr32(double cr) {
    constexpr auto kMaxUint32 = std::numeric_limits<std::uint32_t>::max();
    return cr >= 1.0 ? kMaxUint32 : static_cast<std::uint32_t>(cr * 0x1.0p+32);
  }

  static Gene FromI64(std::int64_t x_i64) noexcept {
    const std::uint32_t x_u32 = static_cast<std::uint32_t>(x_i64);
    return internal::BitCast<Gene>(x_u32);
  }

  void Evolve(Idx32 i, bool b, ThreadRng& thr_rng) {
    const auto& g_src = genes_[b];
    auto& g_dst = genes_[b ^ 1];
    const auto& c_src = costs_[b];
    auto& c_dst = costs_[b ^ 1];

    const auto& d = cfg_.d;
    const auto& np = cfg_.np;

    // r1 in [0, np) \ {i}
    const Idx32 r1 = [&] {
      Idx32 r = thr_rng.RandU32(np - 1);
      r += r >= i;
      return r;
    }();

    // r2 in [0, np) \ {i, r1}
    const Idx32 r2 = [&] {
      const auto [a, b] = std::minmax(i, r1);
      Idx32 r = thr_rng.RandU32(np - 2);
      r += (r >= a) + (r >= b - 1);
      return r;
    }();

    // r3 in [0, np) \ {i, r1, r2}
    const Idx32 r3 = [&] {
      const auto lo = std::min({i, r1, r2});
      const auto hi = std::max({i, r1, r2});
      const auto mid = i + r1 + r2 - lo - hi;
      Idx32 r = thr_rng.RandU32(np - 3);
      r += (r >= lo) + (r >= mid - 1) + (r >= hi - 2);
      return r;
    }();

    // Index of the forced-variation dimension
    const Idx32 jr = thr_rng.RandU32(d);

    const auto* x = &g_src[i * d];
    const auto* x1 = &g_src[r1 * d];
    const auto* x2 = &g_src[r2 * d];
    const auto* x3 = &g_src[r3 * d];
    auto* u = &g_dst[i * d];  // "x" of the next generation

    thr_rng.FillBuf();

#pragma omp simd
    for (Idx32 j = 0; j < d; ++j) {
      // Mutation
      const double m = cfg_.f * (static_cast<double>(x2[j]) - x3[j]);
      const double fm = std::floor(m);
      const Gene fm32 = FromI64(static_cast<std::int64_t>(fm));
      const Gene rounding = thr_rng.BufD01(j) < m - fm;  // Random rounding
      const Gene v_j = x1[j] + fm32 + rounding;

      // Crossover
      u[j] = (j == jr || thr_rng.BufU32(d + j) <= cr32_) ? v_j : x[j];
    }

    const auto bytes = d * sizeof(Gene);

    // Stall protection
    if (std::memcmp(u, x, bytes) == 0)
      u[jr] += (thr_rng.BufU32(d + jr) & 1) ? 1 : -1;

    // Selection
    double c = cost_func_(u);
    if (c < c_src[i]) {
      c_dst[i] = c;  // Apply
    } else {
      std::memcpy(u, x, bytes);  // Roll back
      c_dst[i] = c_src[i];
    }
  }

  const Config cfg_;
  const std::uint32_t cr32_;
  const CostFunc cost_func_;

  // Ping-pong buffers for the population and its costs. genes_[b] is a flat
  // population * dimension array: individual i occupies the contiguous block
  // genes_[b][i * d + j] for j = 0..dim-1, i.e., one parameter vector x_i per
  // individual. This keeps the dimension loop contiguous and SIMD-friendly.
  std::vector<Gene> genes_[2];

  // costs_[b][i] is the cost of individual i in buffer b.
  std::vector<double> costs_[2];
};

}  // namespace de
