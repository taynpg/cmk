#include "Application.hpp"

#include "actions/CleanAction.hpp"
#include "actions/CMakeAction.hpp"
#include "actions/ScaffoldAction.hpp"
#include "config/Config.hpp"
#include "env/Environment.hpp"
#include "util/BuildState.hpp"
#include "util/Filesystem.hpp"

#include <spdlog/spdlog.h>

namespace cmk {

namespace {

int report_error(const char* action, const Result<void>& result)
{
    SPDLOG_ERROR("{}失败: {}", action, result.error());
    return 1;
}

BuildState make_build_state(const CliOptions& options)
{
    BuildState state;
    state.config = fsutil::to_utf8(options.config_file);
    state.root = fsutil::to_utf8(options.root);
    state.type = options.type;
    state.action = "build";
    state.clean_build = options.clean_build;
    state.clean_cache = options.clean_cache;
    state.clean_types = options.clean_types;
    return state;
}

}   // namespace

int Application::run(const CliOptions& options)
{
    switch (options.command) {
    case Command::New:
    case Command::ConfigAuto:
    case Command::CheckGitignore:
    case Command::CheckFormat:
        return run_early_commands(options);
    case Command::Configure:
    case Command::Build:
    case Command::Clean:
        return run_with_config(options);
    case Command::Help:
    case Command::Detail:
        break;
    }
    return 1;
}

int Application::run_early_commands(const CliOptions& options)
{
    switch (options.command) {
    case Command::New: {
        const auto cwd = std::filesystem::current_path();
        auto r = new_project(cwd, options.new_project_name);
        return r ? 0 : report_error("新建工程", r);
    }
    case Command::ConfigAuto: {
        auto r = config_auto(options.root, options.force);
        return r ? 0 : report_error("生成默认配置", r);
    }
    case Command::CheckGitignore: {
        auto r = check_gitignore(options.root);
        return r ? 0 : report_error("检查 .gitignore", r);
    }
    case Command::CheckFormat: {
        auto r = check_clang_format(options.root, options.force);
        return r ? 0 : report_error("生成 .clang-format", r);
    }
    default:
        return 1;
    }
}

int Application::run_with_config(const CliOptions& options)
{
    auto cfg = Config::load(options.config_file);
    if (!cfg) {
        SPDLOG_ERROR("{}", cfg.error());
        return 1;
    }

    // 清理缓存与参数不依赖编译环境，任何动作下都先执行。
    if (options.clean_cache) {
        if (auto r = clean_vs_cache(options.root); !r) {
            return report_error("清理环境缓存", r);
        }
    }
    if (options.clean_temp) {
        if (auto r = clear_build_state(options.root); !r) {
            return report_error("清理构建参数缓存", r);
        }
    }

    if (options.command == Command::Clean) {
        auto r = clean_build_dirs(options.root, cfg.value(), options.clean_types, options.clean_all_types);
        return r ? 0 : report_error("清理构建目录", r);
    }

    VsEnvironment vs;
    if (cfg->compiler().vs.enabled) {
        if (auto r = vs.ensure_loaded(options.root, cfg->compiler().vs); !r) {
            return report_error("加载 VS 环境", r);
        }
    }
    const ProcessEnv env = prepare_process_env(cfg->compiler(), vs, vs.is_loaded());
    const CMakeAction cmake(options.root, cfg.value(), env);

    const BuildConfiguration* build_cfg = cfg->find(options.type);
    if (build_cfg == nullptr) {
        SPDLOG_ERROR("配置类型 [{}] 在配置文件中不存在", options.type);
        return 1;
    }
    const auto build_dir = fsutil::resolve_under(options.root, fsutil::path_from_utf8(build_cfg->build_directory));

    // configure 总是强制执行；build 仅在尚未 configure 时自动补一次 configure。
    const bool need_configure =
        options.command == Command::Configure || !fsutil::exists(build_dir / "CMakeCache.txt");
    if (need_configure) {
        if (auto r = cmake.configure(*build_cfg, build_dir); !r) {
            SPDLOG_ERROR("{}", r.error());
            clear_build_state(options.root);
            return 1;
        }
    }

    if (options.command == Command::Build) {
        const auto r = cmake.build(*build_cfg, build_dir);
        // 无论构建成败都保存参数，便于无参数直接执行 cmk 时重放/重试。
        if (auto state_result = save_build_state(options.root, make_build_state(options)); !state_result) {
            SPDLOG_WARN("{}", state_result.error());
        }
        return r ? 0 : report_error("构建", r);
    }

    // configure 成功：保存构建参数，action 改写为 build。
    if (auto state_result = save_build_state(options.root, make_build_state(options)); !state_result) {
        SPDLOG_WARN("{}", state_result.error());
    }
    return 0;
}

}   // namespace cmk
