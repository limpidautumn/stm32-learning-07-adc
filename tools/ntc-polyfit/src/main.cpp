#include <filesystem>
#include <string>

#include "args.hpp"
#include "fit.hpp"
#include "isv_calc.hpp"
#include "output.hpp"
#include "spdlog/sinks/basic_file_sink.h"
#include "spdlog/sinks/stdout_color_sinks.h"
#include "spdlog/spdlog.h"

namespace fs = std::filesystem;

namespace {

void InitLogger(const std::string& log_path) {
  if (const auto dir = fs::path{log_path}.parent_path(); !dir.empty())
    fs::create_directory(dir);

  auto logger = log_path.empty()
                    ? spdlog::stderr_color_st("ntc-polyfit")
                    : spdlog::basic_logger_st("ntc-polyfit", log_path);
  logger->set_pattern("[%Y-%m-%dT%H:%M:%S.%e%z] [%l] %v");
  logger->flush_on(spdlog::level::info);
  spdlog::set_default_logger(std::move(logger));
}

}  // namespace

signed main(int argc, char* argv[]) {
  const auto options = args::ParseArgs(argc, argv);
  InitLogger(options.log_path);
  isv_calc::IsvLookup::Load(options.tr_table_path);
  const auto coeffs = fit::Fit();
  output::CreateNtcCoeffHeaderFile(options.output_header_path, coeffs);
  return 0;
}
