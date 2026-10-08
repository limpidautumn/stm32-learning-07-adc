#include "app_main.hpp"

#include "adc.hpp"
#include "cyc_cnt.hpp"
#include "iwdg.hpp"
#include "pending.hpp"

namespace app {

void Setup() {
  Iwdg::Setup();

  CycCnt::Enable();
}

void Loop() {
  Pending::Run();
  Iwdg::Refresh();
}

}  // namespace app

void AppSetup() { app::Setup(); }
void AppLoop() { app::Loop(); }
