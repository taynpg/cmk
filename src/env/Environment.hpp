#pragma once

#include "config/Config.hpp"
#include "util/Result.hpp"

#include <stdx/process.h>

#include <filesystem>
#include <string>
#include <vector>

namespace cmk {

/// 管理 vcvars64 环境快照：优先读取 <root>/.cmk/cmk_cache，缺失时通过 vswhere 定位
/// vcvars64.bat 并采集完整环境变量写入缓存。
class VsEnvironment {
public:
    Result<void> ensure_loaded(const std::filesystem::path& root, const VsConfig& config,
                               bool force_refresh = false);

    bool is_loaded() const noexcept { return loaded_; }
    const stdx::process::EnvMap& variables() const noexcept { return variables_; }

private:
    Result<std::string> locate_vcvars(const VsConfig& config) const;
    Result<stdx::process::EnvMap> capture_env(const std::string& vcvars_bat) const;
    Result<void> load_cache(const std::filesystem::path& cache_file);
    Result<void> save_cache(const std::filesystem::path& cache_file) const;

    stdx::process::EnvMap variables_;
    bool loaded_ = false;
};

/// 传给 stdx::process 的最终环境：overrides 覆盖同名变量，append_path 追加到 PATH。
struct ProcessEnv {
    stdx::process::EnvMap overrides;
    std::vector<std::string> append_path;
};

ProcessEnv prepare_process_env(const CompilerConfig& config, const VsEnvironment& vs, bool vs_active);

/// 缓存文件路径 <root>/.cmk/cmk_cache。
std::filesystem::path vs_cache_path(const std::filesystem::path& root);

}   // namespace cmk
