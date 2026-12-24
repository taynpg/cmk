#pragma once

#include "cli/CommandLine.hpp"

namespace cmk {

/// 顶层调度器：把解析后的命令分派到配置、环境、CMake 执行与脚手架动作。
class Application {
public:
    int run(const CliOptions& options);

private:
    int run_early_commands(const CliOptions& options);
    int run_with_config(const CliOptions& options);
};

}   // namespace cmk
