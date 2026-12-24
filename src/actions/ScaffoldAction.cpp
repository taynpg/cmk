#include "actions/ScaffoldAction.hpp"

#include "embedded/Resources.hpp"
#include "util/Filesystem.hpp"
#include "util/Strings.hpp"

#include <spdlog/spdlog.h>

#include <sstream>

namespace cmk {

namespace fs = std::filesystem;

Result<void> config_auto(const fs::path& root, bool force)
{
    const fs::path config_file = root / ".cmk" / "cmk_config";
    if (!force && fsutil::exists(config_file)) {
        return Result<void>::fail("配置文件已存在: " + fsutil::to_utf8(config_file) +
                                  "，如需覆盖请加 -f / --force");
    }
    if (auto r = fsutil::write_bytes(config_file, embedded::default_config()); !r) {
        return r;
    }
    SPDLOG_INFO("已生成默认配置: {}", fsutil::to_utf8(config_file));
    return Result<void>::success();
}

Result<void> check_gitignore(const fs::path& root)
{
    const fs::path gitignore = root / ".gitignore";
    auto content = fsutil::read_bytes(gitignore);
    std::string text;
    if (content) {
        text = content.value();
    } else if (!fsutil::exists(gitignore)) {
        text.clear();
    } else {
        return Result<void>::fail(content.error());
    }

    const auto& required = embedded::gitignore_entries();
    std::vector<std::string> missing;
    for (const auto& entry : required) {
        if (text.find(entry) == std::string::npos) {
            missing.push_back(entry);
        }
    }
    if (missing.empty()) {
        SPDLOG_INFO(".gitignore 已包含全部 cmk 相关忽略项 ({})", str::join(required, ", "));
        return Result<void>::success();
    }

    std::ostringstream out;
    out << text;
    if (!text.empty() && text.back() != '\n' && text.back() != '\r') {
        out << '\n';
    }
    out << "# ---> cmk\n";
    for (const auto& entry : missing) {
        out << entry << '\n';
    }
    if (auto r = fsutil::write_bytes(gitignore, out.str()); !r) {
        return r;
    }
    SPDLOG_INFO("已在 .gitignore 追加忽略项: {} → {}", str::join(missing, ", "),
                fsutil::to_utf8(gitignore));
    return Result<void>::success();
}

Result<void> check_clang_format(const fs::path& root, bool force)
{
    const fs::path fmt_file = root / ".clang-format";
    const bool existed = fsutil::exists(fmt_file);
    if (existed && !force) {
        return Result<void>::fail(".clang-format 已存在: " + fsutil::to_utf8(fmt_file) +
                                  "，如需覆盖请加 -f / --force");
    }
    if (auto r = fsutil::write_bytes(fmt_file, embedded::default_clang_format()); !r) {
        return r;
    }
    SPDLOG_INFO("{} .clang-format: {}", existed ? "已覆盖" : "已生成", fsutil::to_utf8(fmt_file));
    return Result<void>::success();
}

Result<void> new_project(const fs::path& cwd, const std::string& name)
{
    if (name.empty() || name == "." || name == ".." ||
        name.find_first_of("/\\<>:\"|?*") != std::string::npos) {
        return Result<void>::fail("非法工程名: '" + name +
                                  "'（不能是 . / ..，也不能包含路径分隔符或系统保留字符）");
    }

    constexpr std::string_view kTemplatePrefix = "demo/";
    const auto& files = embedded::project_template();
    std::size_t expected = 0;
    for (const auto& f : files) {
        if (f.first.compare(0, kTemplatePrefix.size(), kTemplatePrefix) == 0) {
            ++expected;
        }
    }
    if (expected == 0) {
        return Result<void>::fail("内置模板缺失（demo），请重新编译 cmk");
    }

    const fs::path target = cwd / fsutil::path_from_utf8(name);
    if (fsutil::exists(target)) {
        return Result<void>::fail("目标已存在，已退出（不覆盖任何文件）: " + fsutil::to_utf8(target));
    }
    if (auto r = fsutil::create_directories(target); !r) {
        return r;
    }

    std::size_t written = 0;
    for (const auto& f : files) {
        if (f.first.compare(0, kTemplatePrefix.size(), kTemplatePrefix) != 0) {
            continue;
        }
        const fs::path dest = target / fsutil::path_from_utf8(f.first.substr(kTemplatePrefix.size()));
        const std::string content = str::replace_all(f.second, "__PROJECT_NAME__", name);
        if (auto r = fsutil::write_bytes(dest, content); !r) {
            fsutil::remove(target, /*recursive=*/true);
            return Result<void>::fail("新建工程失败，已清理: " + r.error());
        }
        ++written;
    }
    if (written != expected) {
        fsutil::remove(target, /*recursive=*/true);
        return Result<void>::fail("新建工程失败（模板文件不完整），已清理: " + fsutil::to_utf8(target));
    }

    SPDLOG_INFO("已新建工程: {}（{} 个文件）", fsutil::to_utf8(target), written);
    return Result<void>::success();
}

}   // namespace cmk
