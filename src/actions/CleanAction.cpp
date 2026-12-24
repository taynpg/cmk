#include "actions/CleanAction.hpp"

#include "env/Environment.hpp"
#include "util/Filesystem.hpp"

#include <spdlog/spdlog.h>

#include <algorithm>

namespace cmk {

Result<void> clean_build_dirs(const std::filesystem::path& root, const Config& config,
                              const std::vector<std::string>& types, bool all_types)
{
    std::vector<std::string> targets = types;
    if (all_types) {
        const auto all = config.types();
        targets.insert(targets.end(), all.begin(), all.end());
    }
    std::sort(targets.begin(), targets.end());
    targets.erase(std::unique(targets.begin(), targets.end()), targets.end());

    for (const auto& type : targets) {
        const BuildConfiguration* build = config.find(type);
        if (build == nullptr) {
            return Result<void>::fail("配置类型 [" + type + "] 在配置文件中不存在");
        }
        const auto dir = fsutil::resolve_under(root, fsutil::path_from_utf8(build->build_directory));
        if (auto r = fsutil::remove(dir, /*recursive=*/true); !r) {
            return r;
        }
        SPDLOG_INFO("已删除构建目录: {}", fsutil::to_utf8(dir));
    }
    return Result<void>::success();
}

Result<void> clean_vs_cache(const std::filesystem::path& root)
{
    const auto cache = vs_cache_path(root);
    if (auto r = fsutil::remove(cache); !r) {
        return r;
    }
    SPDLOG_INFO("已删除环境缓存: {}", fsutil::to_utf8(cache));
    return Result<void>::success();
}

}   // namespace cmk
