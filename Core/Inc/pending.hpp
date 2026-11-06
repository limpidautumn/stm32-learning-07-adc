#pragma once

#include <etl/delegate.h>
#include <etl/vector.h>

#include <cstddef>

#include "cyc_cnt.hpp"
#include "interrupt_guard.hpp"
#include "stm32f1xx.h"

namespace app {

class Pending {
 public:
  using Callback = etl::delegate<void()>;
  static void Push(const Callback& callback, const uint32_t delay_us = 0) {
    const InterruptGuard guard;  // Multiple interrupts may be producers.
    tasks_.push_back({callback, CycCnt::Get() + CycCnt::Cyc(delay_us)});
  }

  static void Run() {
    for (std::size_t i = 0;;) {  // [0,i) was not due.
      Callback callback;
      {
        const InterruptGuard guard;
        const std::size_t size = tasks_.size();
        while (i < size && !CycCnt::HasReached(tasks_[i].deadline)) ++i;
        if (i == size) return;
        callback = tasks_[i].callback;
        RemoveAt(i);
      }
      callback.call_if();
    }
  }

  static void Remove(const Callback& callback) {
    const InterruptGuard guard;
    for (std::size_t i = 0; i < tasks_.size();) {
      if (tasks_[i].callback == callback)
        RemoveAt(i);
      else
        ++i;
    }
  }

 private:
  struct Task {
    Callback callback;
    uint32_t deadline;
  };

  static constexpr std::size_t kMaxPending = 64;
  using PendingTasks = etl::vector<Task, kMaxPending>;
  inline static PendingTasks tasks_;

  static void RemoveAt(const std::size_t i) {
    tasks_[i] = tasks_.back();
    tasks_.pop_back();
  }
};

}  // namespace app
