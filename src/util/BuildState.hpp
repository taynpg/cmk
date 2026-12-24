#pragma once

#include "util/Result.hpp"

#include <filesystem>
#include <string>
#include <vector>

namespace cmk {

/// 保存于 <root>/.cmk/cmk_temp 的最近一次构建参数，供无参数执行 `cmk` 重放。
struct BuildState {
    std::string config;
    std::string root;
    std::string type;
    std::string action = "build";
    std::vector<std::string> clean_types;
    bool clean_build = false;
    bool clean_cache = false;
};

Result<BuildState> load_build_state(const std::filesystem::path& root);
Result<void> save_build_state(const std::filesystem::path& root, const BuildState& state);
Result<void> clear_build_state(const std::filesystem::path& root);

}   // namespace cmk
