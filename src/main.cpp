#include "Application.hpp"
#include "cli/CommandLine.hpp"

#include <spdlog/cfg/env.h>
#include <spdlog/spdlog.h>
#include <stdx/console.h>

int main(int argc, char** argv)
{
    // 支持通过 SPDLOG_LEVEL=debug 打开详细日志。
    spdlog::cfg::load_env_levels();
    stdx::console::init();            // Windows 控制台 UTF-8 适配（接管 cout/cerr/clog）
    stdx::console::use_utf8_locale(); // printf 系按 UTF-8 处理
    spdlog::set_pattern("[%H:%M:%S.%e] [%^%l%$] %v");

    const auto parsed = cmk::parse_cli(argc, argv);
    if (parsed.should_exit) {
        return parsed.exit_code;
    }
    cmk::Application app;
    return app.run(parsed.options);
}
