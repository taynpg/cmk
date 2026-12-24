#pragma once

#include "config/Config.hpp"
#include "env/Environment.hpp"
#include "util/Result.hpp"

#include <filesystem>
#include <string>
#include <vector>

namespace cmk {

/// 封装 cmake configure / build 子进程调用。
class CMakeAction {
public:
    CMakeAction(std::filesystem::path root, const Config& config, const ProcessEnv& env)
        : root_(std::move(root)), config_(config), env_(env) {}

    Result<void> configure(const BuildConfiguration& build_config, const std::filesystem::path& build_dir) const;
    Result<void> build(const BuildConfiguration& build_config, const std::filesystem::path& build_dir) const;

private:
    Result<void> invoke(const std::vector<std::string>& cmake_args, const std::filesystem::path& work_dir) const;

    std::filesystem::path root_;
    const Config& config_;
    const ProcessEnv& env_;
};

}   // namespace cmk
