#include "embedded/Resources.hpp"

#include "util/Strings.hpp"

#include <stdx/iner.h>

// 生成的资源 translation unit；确保静态注册随可执行文件链接。
#include "cmk_embedded_config.h"
#include "cmk_embedded_doc.h"
#include "cmk_embedded_format.h"
#include "cmk_embedded_template.h"

#include <unordered_map>

namespace cmk::embedded {

namespace {

std::string read_resource(const std::string& virtual_path)
{
    auto resource = stdx::iner::read(virtual_path);
    if (!resource) {
        return {};
    }
    return str::normalize_line_endings(resource->as_string_view());
}

}   // namespace

const std::string& default_config()
{
    static const std::string s = [] {
        std::string content = read_resource("cmk_config.template");
#ifdef _WIN32
        return str::replace_all(content, "__VS_ENABLED__", "true");
#else
        return str::replace_all(content, "__VS_ENABLED__", "false");
#endif
    }();
    return s;
}

const std::string& default_clang_format()
{
    static const std::string s = read_resource(".clang-format");
    return s;
}

const std::vector<std::string>& gitignore_entries()
{
    static const std::vector<std::string> s{"cmk_cache", "cmk_temp"};
    return s;
}

const std::vector<std::string>& detail_topics()
{
    static const std::vector<std::string> s{
        "overview", "commands", "config", "files", "recipes", "trouble", "ai"};
    return s;
}

const std::string& detail_text(const std::string& topic)
{
    static const std::string empty;
    // 主题名限定为小写字母，杜绝拼接出非法虚拟路径。
    for (char c : topic) {
        if (c < 'a' || c > 'z') {
            return empty;
        }
    }
    static std::unordered_map<std::string, std::string> cache;
    if (auto it = cache.find(topic); it != cache.end()) {
        return it->second;
    }
    return cache.emplace(topic, read_resource("detail-" + topic + ".md")).first->second;
}

const std::vector<std::pair<std::string, std::string>>& project_template()
{
    static const std::vector<std::pair<std::string, std::string>> s = [] {
        std::vector<std::pair<std::string, std::string>> files;
        constexpr std::string_view prefix = "template/";
        for (const auto& virtual_path : stdx::iner::list()) {
            if (virtual_path.compare(0, prefix.size(), prefix) != 0) {
                continue;
            }
            files.emplace_back(virtual_path.substr(prefix.size()), read_resource(virtual_path));
        }
        return files;
    }();
    return s;
}

}   // namespace cmk::embedded
