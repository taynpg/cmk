#include "actions/CMakeAction.hpp"

#include "util/Filesystem.hpp"

#include <fmt/format.h>
#include <fmt/ranges.h>
#include <spdlog/spdlog.h>
#include <stdx/process.h>

namespace cmk {

Result<void> CMakeAction::configure(const BuildConfiguration& build_config,
                                    const std::filesystem::path& build_dir) const
{
    // 子进程工作目录为 build_dir，-S 必须使用绝对路径。
    std::vector<std::string> args{
        "-S", fsutil::to_utf8(root_),
        "-B", fsutil::to_utf8(build_dir),
        "-G", "Ninja",
        "-DCMAKE_EXPORT_COMPILE_COMMANDS=ON",
    };

    const auto& compiler = config_.compiler();
    if (!compiler.c_compiler.empty()) {
        args.push_back(fmt::format("-DCMAKE_C_COMPILER={}", compiler.c_compiler));
    }
    if (!compiler.cxx_compiler.empty()) {
        args.push_back(fmt::format("-DCMAKE_CXX_COMPILER={}", compiler.cxx_compiler));
    }
    if (!build_config.prefix_append.empty()) {
        args.push_back(fmt::format("-DCMAKE_PREFIX_PATH={}", build_config.prefix_append));
    }
    args.insert(args.end(), build_config.cmake_options.begin(), build_config.cmake_options.end());

    return invoke(args, build_dir);
}

Result<void> CMakeAction::build(const BuildConfiguration& build_config,
                                const std::filesystem::path& build_dir) const
{
    return invoke({"--build", fsutil::to_utf8(build_dir), "--config", build_config.name}, build_dir);
}

Result<void> CMakeAction::invoke(const std::vector<std::string>& cmake_args,
                                 const std::filesystem::path& work_dir) const
{
    std::string cmake_bin = config_.compiler().cmake_bin;
    if (cmake_bin.empty()) {
        cmake_bin = "cmake";
    }

    SPDLOG_INFO("执行: {} {}", cmake_bin, fmt::join(cmake_args, " "));
    SPDLOG_INFO("工作目录: {}", fsutil::to_utf8(work_dir));

    if (auto r = fsutil::create_directories(work_dir); !r) {
        return r;
    }

    const int code = stdx::process::run_streaming(
        cmake_bin, cmake_args, fsutil::to_utf8(work_dir), env_.overrides, env_.append_path);
    if (code == -1) {
        return Result<void>::fail("无法启动 cmake: " + stdx::process::get_error());
    }
    if (code != 0) {
        return Result<void>::fail(fmt::format("cmake 执行失败, 退出码: {}", code));
    }
    return Result<void>::success();
}

}   // namespace cmk
