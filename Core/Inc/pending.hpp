#pragma once

#include <etl/callback_timer_deferred_locked.h>
#include <etl/delegate.h>
#include <etl/optional.h>
#include <etl/timer.h>
#include <etl/vector.h>

#include <cstdint>

#include "cyc_cnt.hpp"
#include "interrupt_guard.hpp"

namespace app {

using Callback = etl::delegate<void()>;

// Defers callbacks to the main loop, optionally by a microsecond delay.
//
// Push() and Cancel() are safe to call from interrupt context. Run() executes
// the callbacks, so it must only be called from the main loop.
class Pending {
 public:
  // Schedules |callback| to run in the main loop, |delay_us| microseconds
  // from now. Returns the id to pass to Cancel(), or
  // etl::timer::id::NO_TIMER if no more timers are available.
  static etl::timer::id::type Push(const Callback& callback,
                                   uint32_t delay_us = 0) {
    const etl::timer::id::type id = timer_.register_timer(
        callback, CycCnt::Cyc(delay_us), etl::timer::mode::SINGLE_SHOT);
    if (id != etl::timer::id::NO_TIMER) {
      timer_.start(id);
    }
    return id;
  }

  // Cancels the pending callback registered under |id|.
  static void Cancel(etl::timer::id::type id) { timer_.unregister_timer(id); }

  // Runs every callback that is now due. Returns immediately if none are.
  static void Run() {
    timer_.tick(CycCnt::Elapsed());  // Collects due callbacks, interrupts off.
    Reclaim();                       // Frees the timers that just fired.
    timer_.handle_deferred();        // Runs the callbacks, interrupts on.
  }

 private:
  static constexpr uint_least8_t kMaxPending = 64;

  // A one-shot timer stays registered after it fires, so its slot has to be
  // unregistered before another Push() can reuse it.
  static void Reclaim() {
    const InterruptGuard guard;
    while (!expired_.empty()) {
      const etl::timer::id::type id = expired_.back();
      expired_.pop_back();
      if (!timer_.is_active(id)) {
        timer_.unregister_timer(id);
      }
    }
  }

  static void OnTimerRemoved(etl::timer::id::type id) {
    expired_.push_back(id);
  }

  // The timer's lock is a critical section, held while it walks its list.
  // The lock/unlock calls never nest, so one guard slot is enough.
  static bool TryLock() {
    Lock();
    return true;
  }
  static void Lock() { guard_.emplace(); }
  static void Unlock() { guard_.reset(); }

  class Timer
      : public etl::callback_timer_deferred_locked<kMaxPending, kMaxPending> {
   public:
    Timer()
        : callback_timer_deferred_locked(
              etl::delegate<bool(void)>::create<&TryLock>(),
              etl::delegate<void(void)>::create<&Lock>(),
              etl::delegate<void(void)>::create<&Unlock>()) {
      set_remove_callback(
          etl::delegate<void(etl::timer::id::type)>::create<&OnTimerRemoved>());
      enable(true);
    }
  };

  inline static Timer timer_{};
  inline static etl::optional<InterruptGuard> guard_{};
  inline static etl::vector<etl::timer::id::type, kMaxPending> expired_{};
};

}  // namespace app
