#include "config/Config.hpp"
#include "util/Filesystem.hpp"

#include <cassert>
#include <filesystem>
#include <iostream>

#undef NDEBUG

using namespace cmk;

namespace {

const std::filesystem::path test_dir()
{
    auto dir = std::filesystem::temp_directory_path() / "cmk_unit_test_config";
    std::error_code ec;
    std::filesystem::create_directories(dir, ec);
    return dir;
}

void write_config(const std::string& name, const std::string& content, std::filesystem::path& out)
{
    out = test_dir() / fsutil::path_from_utf8(name);
    auto r = fsutil::write_bytes(out, content);
    assert(r.ok());
}

}   // namespace

int main()
{
    const auto dir = test_dir();
    std::filesystem::path file;

    // 1) 历史格式：分组对象内重复完整点号键名
    write_config("legacy.json", R"({
        "version": 1,
        "cmake.bin": "cmake",
        "cmake.compiler.vs": {
            "cmake.compiler.vs.enabled": false,
            "cmake.compiler.vs.version": ""
        },
        "cmake.compiler.env": "C:/tools/bin; C:/other/bin;;",
        "cmake.compiler.envKeyValue": {"FOO": "bar"},
        "cmake.compiler.c": "clang",
        "cmake.compiler.cxx": "clang++",
        "configuration": {
            "Debug": {
                "build.directory": "build",
                "cmake.options": ["-Wno-dev", "-DCMAKE_BUILD_TYPE=Debug"]
            },
            "Release": {
                "build.directory": "build-rel",
                "cmake.prefix.append": "C:/prefix",
                "cmake.options": ["-DCMAKE_BUILD_TYPE=Release"]
            }
        }
    })", file);

    auto cfg = Config::load(file);
    assert(cfg.ok());
    assert(!cfg->compiler().vs.enabled);
    assert(cfg->compiler().cmake_bin == "cmake");
    assert(cfg->compiler().extra_path.size() == 2);
    assert(cfg->compiler().extra_path[0] == "C:/tools/bin");
    assert(cfg->compiler().extra_path[1] == "C:/other/bin");
    assert(cfg->compiler().env_key_value.at("FOO") == "bar");
    assert(cfg->compiler().c_compiler == "clang");
    assert(cfg->compiler().cxx_compiler == "clang++");
    assert(cfg->types().size() == 2);
    assert(cfg->find("Debug") != nullptr);
    assert(cfg->find("Debug")->build_directory == "build");
    assert(cfg->find("Debug")->cmake_options.size() == 2);
    assert(cfg->find("Release") != nullptr);
    assert(cfg->find("Release")->prefix_append == "C:/prefix");
    assert(cfg->find("Unknown") == nullptr);

    // 2) 标准嵌套格式
    write_config("nested.json", R"({
        "cmake": {
            "bin": "custom-cmake",
            "compiler": {
                "vs": {"enabled": true, "version": "17.0"},
                "env": "C:/ninja"
            }
        },
        "configuration": {
            "Debug": {
                "build": {"directory": "out/debug"},
                "cmake": {"options": ["-DFOO=1"]}
            }
        }
    })", file);

    cfg = Config::load(file);
    assert(cfg.ok());
    assert(cfg->compiler().cmake_bin == "custom-cmake");
    assert(cfg->compiler().vs.enabled);
    assert(cfg->compiler().vs.version == "17.0");
    assert(cfg->compiler().extra_path.size() == 1);
    assert(cfg->find("Debug")->build_directory == "out/debug");
    assert(cfg->find("Debug")->cmake_options.size() == 1);

    // 3) 非法 JSON
    write_config("invalid.json", "{ not json", file);
    assert(!Config::load(file).ok());

    // 4) 非法配置类型
    write_config("bad_type.json", R"({"cmake.compiler.vs.enabled": "yes"})", file);
    assert(!Config::load(file).ok());

    // 5) 非法 VS 版本号
    write_config("bad_version.json", R"({"cmake.compiler.vs.enabled": false, "cmake.compiler.vs.version": "abc"})", file);
    assert(!Config::load(file).ok());

    // 6) 文件不存在
    assert(!Config::load(test_dir() / "does_not_exist.json").ok());

    std::filesystem::remove_all(dir);
    std::cout << "test_config OK\n";
    return 0;
}
