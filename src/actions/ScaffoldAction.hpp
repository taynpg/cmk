#pragma once

#include "util/Result.hpp"

#include <filesystem>
#include <string>

namespace cmk {

/// `cmk config auto`：生成默认 .cmk/cmk_config。
Result<void> config_auto(const std::filesystem::path& root, bool force);

/// `cmk check gitignore`：补齐 cmk 缓存相关忽略项（幂等）。
Result<void> check_gitignore(const std::filesystem::path& root);

/// `cmk check format`：生成默认 .clang-format。
Result<void> check_clang_format(const std::filesystem::path& root, bool force);

/// `cmk new <name>`：用内置模板在当前工作目录下创建工程。
Result<void> new_project(const std::filesystem::path& cwd, const std::string& name);

}   // namespace cmk
