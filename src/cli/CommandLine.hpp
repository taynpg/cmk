#pragma once

#include <filesystem>
#include <string>
#include <vector>

namespace cmk {

enum class Command {
    Help,
    New,
    ConfigAuto,
    Configure,
    Build,
    Clean,
    CheckGitignore,
    CheckFormat,
    Detail,
};

struct CliOptions {
    Command command = Command::Help;
    std::filesystem::path root;
    std::filesystem::path config_file;
    std::string type = "Debug";
    std::string new_project_name;
    std::string detail_topic;
    bool force = false;

    // clean 目标
    bool clean_build = false;
    bool clean_cache = false;
    bool clean_temp = false;
    bool clean_all_types = false;
    std::vector<std::string> clean_types;
};

struct ParseResult {
    bool should_exit = false;
    int exit_code = 0;
    CliOptions options;
};

/// 解析命令行（含无参数重放与 detail 主题截获）。
ParseResult parse_cli(int argc, char** argv);

/// 输出内置详细使用说明并返回退出码。
int print_detail(const std::string& topic);

}   // namespace cmk
