#pragma once

#include "util/Result.hpp"

#include <filesystem>
#include <map>
#include <string>
#include <unordered_map>
#include <vector>

namespace cmk {

inline constexpr const char* kDefaultVswherePath =
    R"(C:\Program Files (x86)\Microsoft Visual Studio\Installer\vswhere.exe)";

struct VsConfig {
    bool enabled = false;
    std::string vswhere = kDefaultVswherePath;
    std::string version;   // 留空表示使用最新版本
};

struct CompilerConfig {
    std::string cmake_bin;   // 留空使用 PATH 中的 cmake
    VsConfig vs;
    std::vector<std::string> extra_path;   // 追加到 PATH 的目录
    std::unordered_map<std::string, std::string> env_key_value;   // 覆盖同名环境变量
    std::string c_compiler;
    std::string cxx_compiler;
};

struct BuildConfiguration {
    std::string name;
    std::string build_directory = "build";
    std::string prefix_append;
    std::vector<std::string> cmake_options;
};

/// .cmk/cmk_config 的强类型表示。
/// 兼容历史格式（点号键名 + 同名分组对象）与标准嵌套 JSON 两种写法。
class Config {
public:
    static Result<Config> load(const std::filesystem::path& file);

    const CompilerConfig& compiler() const noexcept { return compiler_; }
    const std::map<std::string, BuildConfiguration>& configurations() const noexcept { return configurations_; }

    const BuildConfiguration* find(const std::string& type) const noexcept;
    std::vector<std::string> types() const;

private:
    CompilerConfig compiler_;
    std::map<std::string, BuildConfiguration> configurations_;
};

}   // namespace cmk
