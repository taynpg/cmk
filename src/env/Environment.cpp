#include "env/Environment.hpp"

#include "util/Filesystem.hpp"
#include "util/Strings.hpp"

#include <nlohmann/json.hpp>
#include <spdlog/spdlog.h>
#include <stdx/encoding.h>

#include <cstdlib>
#include <iomanip>
#include <sstream>

#ifdef _WIN32
#include <process.h>
#define CMK_CURRENT_PID _getpid()
#else
#include <unistd.h>
#define CMK_CURRENT_PID getpid()
#endif

namespace cmk {

namespace {

bool is_path_key(const std::string& key)
{
    return str::iequals(key, "Path");
}

/// 从 `set` 命令输出解析 KEY=VALUE 行。
stdx::process::EnvMap parse_env_dump(const std::string& output)
{
    stdx::process::EnvMap env;
    std::istringstream iss(output);
    std::string line;
    while (std::getline(iss, line)) {
        if (!line.empty() && line.back() == '\r') {
            line.pop_back();
        }
        const auto pos = line.find('=');
        if (pos == std::string::npos || pos == 0) {
            continue;
        }
        env[line.substr(0, pos)] = line.substr(pos + 1);
    }
    return env;
}

}   // namespace

std::filesystem::path vs_cache_path(const std::filesystem::path& root)
{
    return root / ".cmk" / "cmk_cache";
}

Result<void> VsEnvironment::ensure_loaded(const std::filesystem::path& root, const VsConfig& config,
                                          bool force_refresh)
{
    const auto cache = vs_cache_path(root);
    if (!force_refresh && fsutil::exists(cache) && load_cache(cache)) {
        SPDLOG_DEBUG("从缓存加载 VS 环境成功，共 {} 个变量", variables_.size());
        return Result<void>::success();
    }

    auto vcvars = locate_vcvars(config);
    if (!vcvars) {
        return Result<void>::fail(vcvars.error());
    }

    auto env = capture_env(vcvars.value());
    if (!env) {
        return Result<void>::fail(env.error());
    }
    variables_ = std::move(env.value());
    loaded_ = true;

    if (auto r = save_cache(cache); !r) {
        return r;
    }
    SPDLOG_INFO("VS 环境已保存到缓存，共 {} 个变量", variables_.size());
    return Result<void>::success();
}

Result<std::string> VsEnvironment::locate_vcvars(const VsConfig& config) const
{
    const std::string vswhere = config.vswhere.empty() ? std::string(kDefaultVswherePath) : config.vswhere;

    std::vector<std::string> args;
    if (!config.version.empty()) {
        const double major = std::stod(config.version);
        std::ostringstream range;
        range << '[' << std::fixed << std::setprecision(1) << major << ','
              << std::fixed << std::setprecision(1) << (major + 1.0) << ')';
        args.push_back("-version");
        args.push_back(range.str());
    } else {
        args.push_back("-latest");
    }
    args.push_back("-products");
    args.push_back("*");
    args.push_back("-requires");
    args.push_back("Microsoft.VisualStudio.Component.VC.Tools.x86.x64");
    args.push_back("-find");
    args.push_back(R"(VC\Auxiliary\Build\vcvars64.bat)");

    auto result = stdx::process::capture(vswhere, args, ".", {}, {});
    if (result.exit_code != 0) {
        return Result<std::string>::fail("vswhere.exe 执行失败, 输出: " + result.output);
    }
    const std::string bat = str::trim(result.output);
    if (bat.empty()) {
        return Result<std::string>::fail("vswhere.exe 未找到匹配的 VS 版本");
    }
    return bat;
}

Result<stdx::process::EnvMap> VsEnvironment::capture_env(const std::string& vcvars_bat) const
{
    const auto temp_bat = std::filesystem::temp_directory_path() /
                          ("cmk_vs_env_" + std::to_string(CMK_CURRENT_PID) + ".bat");
    {
        std::ostringstream script;
        script << "@echo off\r\n"
               << "call \"" << vcvars_bat << "\" >nul\r\n"
               << "if errorlevel 1 exit /b 1\r\n"
               << "set\r\n";
        if (auto r = fsutil::write_bytes(temp_bat, script.str()); !r) {
            return Result<stdx::process::EnvMap>::fail(r.error());
        }
    }

    auto result = stdx::process::capture("cmd.exe", {"/c", fsutil::to_utf8(temp_bat)}, ".", {}, {});
    fsutil::remove(temp_bat);   // 临时文件清理失败不影响主流程

    if (result.exit_code != 0) {
        return Result<stdx::process::EnvMap>::fail("执行 vcvars64.bat 失败, 输出: " + result.output);
    }
    auto env = parse_env_dump(result.output);
    if (env.empty()) {
        return Result<stdx::process::EnvMap>::fail("未能从 vcvars64.bat 输出中解析到环境变量");
    }
    return env;
}

Result<void> VsEnvironment::load_cache(const std::filesystem::path& cache_file)
{
    auto bytes = fsutil::read_bytes(cache_file);
    if (!bytes) {
        return Result<void>::fail(bytes.error());
    }
    try {
        const auto j = nlohmann::json::parse(bytes.value());
        if (!j.is_object()) {
            return Result<void>::fail("缓存文件根节点必须是 JSON 对象");
        }
        stdx::process::EnvMap parsed;
        for (auto it = j.begin(); it != j.end(); ++it) {
            if (!it.value().is_string()) {
                return Result<void>::fail("缓存文件中变量 '" + it.key() + "' 的值不是字符串");
            }
            parsed[it.key()] = it.value().get<std::string>();
        }
        variables_ = std::move(parsed);
        loaded_ = true;
        return Result<void>::success();
    } catch (const std::exception& e) {
        return Result<void>::fail("解析缓存文件失败: " + stdx::encoding::auto_to_utf8(e.what()));
    }
}

Result<void> VsEnvironment::save_cache(const std::filesystem::path& cache_file) const
{
    nlohmann::json j(variables_);
    return fsutil::write_bytes(cache_file, j.dump(2));
}

ProcessEnv prepare_process_env(const CompilerConfig& config, const VsEnvironment& vs, bool vs_active)
{
    ProcessEnv result;
    if (vs_active) {
        result.overrides = vs.variables();
    }

    // VS 环境快照中的 Path 统一键名为 "Path"，避免产生大小写不同的重复键。
    std::string path_value;
    if (vs_active) {
        for (auto it = result.overrides.begin(); it != result.overrides.end();) {
            if (is_path_key(it->first)) {
                path_value = it->second;
                it = result.overrides.erase(it);
            } else {
                ++it;
            }
        }
    }

    if (vs_active && !path_value.empty()) {
        for (const auto& p : config.extra_path) {
            path_value += ';';
            path_value += p;
        }
        result.overrides["Path"] = std::move(path_value);
    } else {
        // 非 VS 模式（或缓存中无 PATH）：extra_path 交由 stdx::process 追加到当前 PATH。
        result.append_path = config.extra_path;
    }

    for (const auto& kv : config.env_key_value) {
        const std::string key = (vs_active && is_path_key(kv.first)) ? "Path" : kv.first;
        result.overrides[key] = kv.second;
    }
    return result;
}

}   // namespace cmk
