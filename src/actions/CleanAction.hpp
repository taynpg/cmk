#pragma once

#include "config/Config.hpp"
#include "util/Result.hpp"

#include <filesystem>
#include <string>
#include <vector>

namespace cmk {

Result<void> clean_build_dirs(const std::filesystem::path& root, const Config& config,
                              const std::vector<std::string>& types, bool all_types);

/// 清理 <root>/.cmk/cmk_cache。
Result<void> clean_vs_cache(const std::filesystem::path& root);

}   // namespace cmk
