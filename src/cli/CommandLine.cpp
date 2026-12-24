#include "cli/CommandLine.hpp"

#include "cmkVersion.gen.h"
#include "embedded/Resources.hpp"
#include "util/BuildState.hpp"
#include "util/Filesystem.hpp"

#include <spdlog/spdlog.h>

#if __has_include(<CLI/CLI.hpp>)
#include <CLI/CLI.hpp>
#else
#include <CLI11.hpp>
#endif

#include <iostream>
#include <string>

namespace cmk {

namespace {

/// 截获 `cmk [-r dir] [-c file] detail [topic]`。
/// detail 的主题名与部分顶层子命令同名，在 CLI11 之前处理可避免被抢占。
bool try_intercept_detail(int argc, char** argv, std::string& topic)
{
    for (int i = 1; i < argc; ++i) {
        const std::string arg = argv[i];
        if (arg == "-r" || arg == "--root" || arg == "-c" || arg == "--config") {
            ++i;   // 跳过全局选项的值，避免路径中恰好含 detail 时误判
            continue;
        }
        if (arg != "detail") {
            return false;   // 只截获以全局选项开头的 detail 命令
        }
        for (int k = i + 1; k < argc; ++k) {
            const std::string next = argv[k];
            if (!next.empty() && next[0] == '-') {
                continue;
            }
            topic = next;
            break;
        }
        return true;
    }
    return false;
}

/// 无参数执行 cmk 时，从当前目录的 .cmk/cmk_temp 重放上次构建参数。
bool try_replay_last_build(CliOptions& options)
{
    const auto cwd = std::filesystem::current_path();
    auto state = load_build_state(cwd);
    if (!state) {
        SPDLOG_DEBUG("当前目录无有效 cmk_temp: {}", state.error());
        return false;
    }
    if (state->type.empty()) {
        SPDLOG_ERROR("cmk_temp 内容无效 (type 为空)，可用 `cmk clean temp` 删除");
        return false;
    }
    options.command = Command::Build;
    options.root = cwd;
    options.config_file = fsutil::resolve_under(cwd, fsutil::path_from_utf8(state->config));
    options.type = state->type;
    SPDLOG_DEBUG("检测到 cmk_temp，自动执行上次构建参数");
    return true;
}

}   // namespace

int print_detail(const std::string& topic)
{
    const auto& topics = embedded::detail_topics();
    auto write_topic = [](const std::string& name) {
        const std::string& text = embedded::detail_text(name);
        if (!text.empty()) {
            std::cout << text;
            if (text.back() != '\n') {
                std::cout << '\n';
            }
        }
    };

    if (topic.empty() || topic == "overview") {
        write_topic("overview");
        return 0;
    }
    if (topic == "all") {
        for (const auto& name : topics) {
            if (name == "overview") {
                continue;
            }
            const std::string& text = embedded::detail_text(name);
            std::cout << "\n---\n\n# " << name << "\n\n" << text;
            if (!text.empty() && text.back() != '\n') {
                std::cout << '\n';
            }
        }
        return 0;
    }

    const std::string& text = embedded::detail_text(topic);
    if (text.empty()) {
        SPDLOG_ERROR("未知说明主题: {}", topic);
        std::cout << "可用主题: overview";
        for (const auto& t : topics) {
            if (t != "overview") {
                std::cout << " | " << t;
            }
        }
        std::cout << " | all\n";
        return 1;
    }
    write_topic(topic);
    return 0;
}

ParseResult parse_cli(int argc, char** argv)
{
    CLI::App app{CMK_VERSION_STRING, "通过配置的形式封装 cmake 指令，简化命令行调用。"};
    app.set_version_flag("--version,-V", CMK_VERSION_STRING,
                         "显示版本与构建信息 (版本号 + branch + commit)");

    argv = app.ensure_utf8(argv);

    CliOptions options;
    std::string root_input;
    std::string config_input = ".cmk/cmk_config";

    app.add_option("-r,--root", root_input, "项目根目录 (默认当前目录)");
    app.add_option("-c,--config", config_input, "配置文件路径 (默认 .cmk/cmk_config)");

    auto* config_sub = app.add_subcommand("config", "配置 cmake 工程 / 生成默认配置文件")->fallthrough();
    auto* build_sub = app.add_subcommand("build", "构建工程")->fallthrough();
    auto* clean_sub = app.add_subcommand("clean", "清理构建产物/缓存")->fallthrough();
    auto* check_sub = app.add_subcommand("check", "检查&补齐工程辅助文件 (.gitignore / .clang-format)")
                          ->fallthrough();
    auto* new_sub = app.add_subcommand("new", "用内置模板在当前工作目录新建 cmake 工程 (如 cmk new demo)")
                        ->fallthrough();
    app.add_subcommand("detail", "查看详细使用说明 (无需外部文档)")
        ->add_option("topic", "说明主题: overview/commands/config/files/recipes/trouble/ai/all (默认 overview)");

    std::string new_name;
    new_sub->add_option("name", new_name, "新建的工程名（任意合法名称，如 demo / someTest）")->required();

    auto* check_gitignore = check_sub->add_subcommand("gitignore", "检查 .gitignore 是否包含 cmk 的忽略项，缺失则自动追加")
                                ->fallthrough();
    auto* check_format = check_sub->add_subcommand("format", "检查是否存在 .clang-format，不存在则生成默认版本")
                             ->fallthrough();
    check_gitignore->add_flag("-f,--force", options.force,
                              "gitignore 追加模式始终写入末尾（不会重复行）；format 模式下强制覆盖已有 .clang-format");
    check_format->add_flag("-f,--force", options.force,
                           "gitignore 追加模式始终写入末尾（不会重复行）；format 模式下强制覆盖已有 .clang-format");

    auto* config_auto = config_sub->add_subcommand("auto", "在工程根目录生成默认的 .cmk/cmk_config 模板")
                            ->fallthrough();
    config_auto->add_flag("-f,--force", options.force, "若配置文件已存在则强制覆盖");

    config_sub->add_option("-t,--type", options.type, "配置类型 (Debug/Release...)");
    build_sub->add_option("-t,--type", options.type, "配置类型 (Debug/Release...)");

    auto* clean_build = clean_sub->add_subcommand("build", "清理构建目录")->fallthrough();
    auto* clean_cache = clean_sub->add_subcommand("cache", "清理环境缓存 (.cmk/cmk_cache)")->fallthrough();
    auto* clean_temp = clean_sub->add_subcommand("temp", "清理构建参数缓存 (.cmk/cmk_temp)")->fallthrough();
    auto* clean_all = clean_sub->add_subcommand("all", "清理所有配置类型的构建目录 + 环境缓存 + 参数缓存")
                          ->fallthrough();
    clean_build->add_option("-t,--type", options.clean_types, "要清理的配置类型 (可多次指定)");
    clean_build->add_flag("--all", options.clean_all_types, "清理配置文件中所有配置类型的构建目录");

    // 1) 无参数：回放上次构建参数
    const bool replay = (argc <= 1) && try_replay_last_build(options);
    if (!replay) {
        // 2) detail 主题截获
        std::string topic;
        if (try_intercept_detail(argc, argv, topic)) {
            return ParseResult{true, print_detail(topic), {}};
        }

        // 3) CLI11 解析
        try {
            app.parse(argc, argv);
        } catch (const CLI::ParseError& e) {
            return ParseResult{true, app.exit(e), {}};
        }

        if (new_sub->parsed()) {
            options.command = Command::New;
            options.new_project_name = new_name;
        } else if (config_auto->parsed()) {
            options.command = Command::ConfigAuto;
        } else if (check_gitignore->parsed()) {
            options.command = Command::CheckGitignore;
        } else if (check_format->parsed()) {
            options.command = Command::CheckFormat;
        } else if (check_sub->parsed()) {
            SPDLOG_ERROR("check 需要指定子命令: gitignore / format");
            return ParseResult{true, 1, {}};
        } else if (config_sub->parsed()) {
            options.command = Command::Configure;
        } else if (build_sub->parsed()) {
            options.command = Command::Build;
        } else if (clean_sub->parsed()) {
            options.command = Command::Clean;
            options.clean_build = clean_build->parsed() || clean_all->parsed();
            options.clean_cache = clean_cache->parsed() || clean_all->parsed();
            options.clean_temp = clean_temp->parsed() || clean_all->parsed();
            options.clean_all_types = clean_all->parsed();
            if (!options.clean_build && !options.clean_cache && !options.clean_temp) {
                SPDLOG_ERROR("clean 需要指定目标: build / cache / temp / all");
                return ParseResult{true, 1, {}};
            }
            if (options.clean_build && options.clean_types.empty() && !options.clean_all_types) {
                SPDLOG_ERROR("clean build 需要 -t <配置类型> 或 --all");
                return ParseResult{true, 1, {}};
            }
        } else {
            std::cout << app.help();
            std::cout << "\n快速上手: cmk new demo && cd demo && cmk config -t Debug && cmk build -t Debug\n"
                      << "完整说明: cmk detail   (全部主题: cmk detail all)\n";
            return ParseResult{true, 1, {}};
        }
    }

    // 规范化项目根目录与配置文件路径
    const fsutil::fs::path raw_root =
        root_input.empty() ? std::filesystem::current_path() : fsutil::path_from_utf8(root_input);
    auto root = fsutil::absolute_normalized(raw_root);
    if (!root) {
        SPDLOG_ERROR("{}", root.error());
        return ParseResult{true, 1, {}};
    }
    options.root = root.value();
    options.config_file = fsutil::resolve_under(options.root, fsutil::path_from_utf8(config_input));
    return ParseResult{false, 0, std::move(options)};
}

}   // namespace cmk
