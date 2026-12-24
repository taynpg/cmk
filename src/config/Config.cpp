#include "config/Config.hpp"

#include "util/Filesystem.hpp"
#include "util/Strings.hpp"

#include <nlohmann/json.hpp>
#include <spdlog/spdlog.h>
#include <stdx/encoding.h>

#include <optional>
#include <string_view>

namespace cmk {

using json = nlohmann::json;

namespace {

/// 按点号逻辑键名查找 JSON 值。
/// 同时支持：
///   - 扁平键：{"cmake.bin": "..."}
///   - 历史分组键：{"cmake.compiler.vs": {"cmake.compiler.vs.enabled": true}}
///   - 标准嵌套键：{"cmake": {"compiler": {"vs": {"enabled": true}}}}
const json* find_value(const json& node, std::string_view key)
{
    if (!node.is_object() || key.empty()) {
        return nullptr;
    }
    const std::string full_key(key);
    if (auto it = node.find(full_key); it != node.end()) {
        return &(*it);
    }
    for (auto it = node.begin(); it != node.end(); ++it) {
        const auto& prefix = it.key();
        if (!it.value().is_object() || key.size() <= prefix.size() + 1 ||
            key.substr(0, prefix.size()) != prefix || key[prefix.size()] != '.') {
            continue;
        }
        // 历史格式在分组对象内重复完整键名；标准嵌套则使用剩余后缀。
        if (const json* found = find_value(it.value(), key)) {
            return found;
        }
        if (const json* found = find_value(it.value(), key.substr(prefix.size() + 1))) {
            return found;
        }
    }
    return nullptr;
}

std::optional<std::string> read_string(const json& node, std::string_view key, std::string* error)
{
    const json* value = find_value(node, key);
    if (value == nullptr) {
        return std::nullopt;
    }
    if (!value->is_string()) {
        *error = "配置项 '" + std::string(key) + "' 必须是字符串";
        return std::nullopt;
    }
    return value->get<std::string>();
}

std::optional<bool> read_bool(const json& node, std::string_view key, std::string* error)
{
    const json* value = find_value(node, key);
    if (value == nullptr) {
        return std::nullopt;
    }
    if (!value->is_boolean()) {
        *error = "配置项 '" + std::string(key) + "' 必须是布尔值";
        return std::nullopt;
    }
    return value->get<bool>();
}

}   // namespace

Result<Config> Config::load(const std::filesystem::path& file)
{
    auto bytes = fsutil::read_bytes(file);
    if (!bytes) {
        return Result<Config>::fail(bytes.error());
    }

    json root;
    try {
        root = json::parse(bytes.value());
    } catch (const std::exception& e) {
        return Result<Config>::fail("解析配置文件失败 '" + fsutil::to_utf8(file) + "': " +
                                    stdx::encoding::auto_to_utf8(e.what()));
    }
    if (!root.is_object()) {
        return Result<Config>::fail("配置文件根节点必须是 JSON 对象: " + fsutil::to_utf8(file));
    }

    Config cfg;
    std::string error;

    // --- cmake.bin ---
    if (auto v = read_string(root, "cmake.bin", &error)) {
        cfg.compiler_.cmake_bin = v.value();
    } else if (!error.empty()) {
        return Result<Config>::fail(error);
    }

    // --- VS 工具链配置 ---
    if (auto v = read_bool(root, "cmake.compiler.vs.enabled", &error)) {
        cfg.compiler_.vs.enabled = v.value();
    } else if (!error.empty()) {
        return Result<Config>::fail(error);
    } else {
        SPDLOG_WARN("配置缺少 cmake.compiler.vs.enabled，按 false 处理");
    }

    if (auto v = read_string(root, "cmake.compiler.vswhere.path", &error)) {
        if (!v->empty()) {
            cfg.compiler_.vs.vswhere = *v;
        }
    } else if (!error.empty()) {
        return Result<Config>::fail(error);
    }

    if (auto v = read_string(root, "cmake.compiler.vs.version", &error)) {
        cfg.compiler_.vs.version = str::trim(*v);
        if (!cfg.compiler_.vs.version.empty()) {
            try {
                (void)std::stod(cfg.compiler_.vs.version);
            } catch (const std::exception&) {
                return Result<Config>::fail("cmake.compiler.vs.version 不是合法版本号: " +
                                            cfg.compiler_.vs.version);
            }
        }
    } else if (!error.empty()) {
        return Result<Config>::fail(error);
    }

    // --- PATH 与自定义环境变量 ---
    if (auto v = read_string(root, "cmake.compiler.env", &error)) {
        cfg.compiler_.extra_path = str::split(*v, ';', /*keep_empty=*/false);
        for (auto& p : cfg.compiler_.extra_path) {
            p = str::trim(p);
        }
        cfg.compiler_.extra_path.erase(
            std::remove_if(cfg.compiler_.extra_path.begin(), cfg.compiler_.extra_path.end(),
                           [](const std::string& s) { return s.empty(); }),
            cfg.compiler_.extra_path.end());
    } else if (!error.empty()) {
        return Result<Config>::fail(error);
    }

    if (const json* kv = find_value(root, "cmake.compiler.envKeyValue")) {
        if (!kv->is_object()) {
            return Result<Config>::fail("配置项 'cmake.compiler.envKeyValue' 必须是 JSON 对象");
        }
        for (auto it = kv->begin(); it != kv->end(); ++it) {
            if (it.value().is_string()) {
                cfg.compiler_.env_key_value[it.key()] = it.value().get<std::string>();
            } else {
                SPDLOG_WARN("cmake.compiler.envKeyValue 中 [{}] 的值不是字符串，已忽略", it.key());
            }
        }
    }

    if (auto v = read_string(root, "cmake.compiler.c", &error)) {
        cfg.compiler_.c_compiler = *v;
    } else if (!error.empty()) {
        return Result<Config>::fail(error);
    }
    if (auto v = read_string(root, "cmake.compiler.cxx", &error)) {
        cfg.compiler_.cxx_compiler = *v;
    } else if (!error.empty()) {
        return Result<Config>::fail(error);
    }

    // --- configuration.<类型> ---
    const json* configurations = find_value(root, "configuration");
    if (configurations != nullptr) {
        if (!configurations->is_object()) {
            return Result<Config>::fail("配置项 'configuration' 必须是 JSON 对象");
        }
        for (auto it = configurations->begin(); it != configurations->end(); ++it) {
            if (!it.value().is_object()) {
                return Result<Config>::fail("配置类型 '" + it.key() + "' 必须是 JSON 对象");
            }
            BuildConfiguration build;
            build.name = it.key();

            if (auto v = read_string(it.value(), "build.directory", &error)) {
                if (!v->empty()) {
                    build.build_directory = *v;
                }
            } else if (!error.empty()) {
                return Result<Config>::fail(error);
            }
            if (auto v = read_string(it.value(), "cmake.prefix.append", &error)) {
                build.prefix_append = *v;
            } else if (!error.empty()) {
                return Result<Config>::fail(error);
            }
            if (const json* opts = find_value(it.value(), "cmake.options")) {
                if (!opts->is_array()) {
                    return Result<Config>::fail(
                        "配置类型 '" + build.name + "' 的 cmake.options 必须是数组");
                }
                for (const auto& opt : *opts) {
                    if (!opt.is_string()) {
                        return Result<Config>::fail(
                            "配置类型 '" + build.name + "' 的 cmake.options 只能包含字符串");
                    }
                    build.cmake_options.push_back(opt.get<std::string>());
                }
            }
            cfg.configurations_.emplace(build.name, std::move(build));
        }
    }

    return cfg;
}

const BuildConfiguration* Config::find(const std::string& type) const noexcept
{
    auto it = configurations_.find(type);
    return it == configurations_.end() ? nullptr : &it->second;
}

std::vector<std::string> Config::types() const
{
    std::vector<std::string> result;
    result.reserve(configurations_.size());
    for (const auto& kv : configurations_) {
        result.push_back(kv.first);
    }
    return result;
}

}   // namespace cmk
