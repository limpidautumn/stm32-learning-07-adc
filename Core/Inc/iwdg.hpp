#pragma once

#include "iwdg.h"

namespace app {

class Iwdg {
 public:
  static void Setup() {
#if defined(DEBUG)
    __HAL_DBGMCU_FREEZE_IWDG();
#endif
  }
  static void Refresh() { HAL_IWDG_Refresh(&hiwdg); }
};

}  // namespace app
