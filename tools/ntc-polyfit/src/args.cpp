#include "args.hpp"

#include <optional>
#include <stdexcept>
#include <string>
#include <string_view>

namespace args {

namespace {

constexpr char kUsage[] =
    "usage: ntc-polyfit --tr-table=<path> --out-header=<path> [--log=<path>]";

std::optional<std::string> GetArg(int argc, const char* const argv[],
                                  std::string_view name) {
  for (int i = 1; i < argc; ++i) {
    std::string_view arg = argv[i];
    if (arg.size() < 2 + name.size() || arg.substr(0, 2) != "--" ||
        arg.substr(2, name.size()) != name)
      continue;
    arg.remove_prefix(2 + name.size());
    if (arg.empty()) {  // --name value
      if (i + 1 < argc) return std::string(argv[i + 1]);
    } else if (arg.front() == '=') {  // --name=value
      return std::string(arg.substr(1));
    }
  }
  return std::nullopt;
}

}  // namespace

Options ParseArgs(int argc, char* argv[]) {
  auto table = args::GetArg(argc, argv, "tr-table");
  auto header = args::GetArg(argc, argv, "out-header");
  if (!table || !header) throw std::invalid_argument(kUsage);
  auto log = args::GetArg(argc, argv, "log");
  return {*table, *header, log.value_or("")};
}

}  // namespace args
