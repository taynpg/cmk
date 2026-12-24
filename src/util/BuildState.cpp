#include "util/BuildState.hpp"

#include "util/Filesystem.hpp"

#include <nlohmann/json.hpp>
#include <spdlog/spdlog.h>

namespace cmk {

namespace {

std::filesystem::path state_path(const std::filesystem::path& root)
{
    return root / ".cmk" / "cmk_temp";
}

}   // namespace

Result<BuildState> load_build_state(const std::filesystem::path& root)
{
    const auto path = state_path(root);
    auto bytes = fsutil::read_bytes(path);
    if (!bytes) {
        return Result<BuildState>::fail(bytes.error());
    }

    nlohmann::json j;
    try {
        j = nlohmann::json::parse(bytes.value());
    } catch (const std::exception& e) {
        return Result<BuildState>::fail("cmk_temp 解析失败 (可用 `cmk clean temp` 删除后重试): " +
                                        std::string(e.what()));
    }
    if (!j.is_object()) {
        return Result<BuildState>::fail("cmk_temp 根节点必须是 JSON 对象");
    }

    BuildState state;
    state.config = j.value("config", std::string(".cmk/cmk_config"));
    state.root = j.value("root", std::string());
    state.type = j.value("type", std::string());
    state.action = j.value("action", std::string());
    state.clean_build = j.value("cleanBuild", false);
    state.clean_cache = j.value("cleanCache", false);
    state.clean_types = j.value("cleanTypes", std::vector<std::string>{});

    if (state.action != "build") {
        return Result<BuildState>::fail("cmk_temp 内容无效 (action 不是 build)，可用 `cmk clean temp` 删除");
    }
    return state;
}

Result<void> save_build_state(const std::filesystem::path& root, const BuildState& state)
{
    nlohmann::json j;
    j["config"] = state.config;
    j["root"] = state.root;
    j["type"] = state.type;
    j["action"] = state.action;
    j["cleanBuild"] = state.clean_build;
    j["cleanCache"] = state.clean_cache;
    j["cleanTypes"] = state.clean_types;

    const auto path = state_path(root);
    if (auto r = fsutil::write_bytes(path, j.dump(2)); !r) {
        return r;
    }
    SPDLOG_DEBUG("已保存本次构建参数: {}", fsutil::to_utf8(path));
    return Result<void>::success();
}

Result<void> clear_build_state(const std::filesystem::path& root)
{
    const auto path = state_path(root);
    if (auto r = fsutil::remove(path); !r) {
        return r;
    }
    SPDLOG_INFO("已删除构建参数缓存: {}", fsutil::to_utf8(path));
    return Result<void>::success();
}

}   // namespace cmk
