#include "env/Environment.hpp"
#include "util/BuildState.hpp"
#include "util/Filesystem.hpp"
#include "util/Result.hpp"
#include "util/Strings.hpp"

#include <cassert>
#include <iostream>

#undef NDEBUG

using namespace cmk;

int main()
{
    // 字符串工具
    assert(str::trim("  hello \t\r\n") == "hello");
    assert(str::split("a;b;;c", ';').size() == 3);
    assert(str::join({"a", "b", "c"}, "::") == "a::b::c");
    assert(str::iequals("Path", "PATH"));
    assert(str::replace_all("a-b-c", "-", "+") == "a+b+c");
    assert(str::normalize_line_endings("a\r\nb\rc\n") == "a\nb\nc\n");

    // Result
    auto ok = Result<int>::fail("err");
    assert(!ok.ok() && ok.error() == "err");
    auto good = Result<int>(42);
    assert(good.ok() && good.value() == 42);
    assert(Result<void>::success().ok());
    assert(!Result<void>::fail("bad").ok());

    // UTF-8 路径读写（中文路径）
    const auto dir = std::filesystem::temp_directory_path() /
                     fsutil::path_from_utf8("cmk_单元测试_目录");
    const auto file = dir / fsutil::path_from_utf8("配置文件_中文.txt");
    const std::string content = "你好，cmk\n";
    assert(fsutil::write_bytes(file, content).ok());
    auto read = fsutil::read_bytes(file);
    assert(read.ok() && read.value() == content);
    assert(fsutil::to_utf8(fsutil::path_from_utf8(fsutil::to_utf8(file))) == fsutil::to_utf8(file));

    // BuildState 保存 / 加载 / 清理
    BuildState state;
    state.config = "C:/proj/.cmk/cmk_config";
    state.root = "C:/proj";
    state.type = "Debug";
    assert(save_build_state(dir, state).ok());
    auto loaded = load_build_state(dir);
    assert(loaded.ok());
    assert(loaded->type == "Debug" && loaded->action == "build");
    assert(loaded->config == state.config);
    assert(clear_build_state(dir).ok());
    assert(!load_build_state(dir).ok());

    // 环境准备：非 VS 模式
    CompilerConfig compiler;
    compiler.extra_path = {"C:/ninja", "C:/clang/bin"};
    compiler.env_key_value = {{"FOO", "bar"}};
    ProcessEnv env = prepare_process_env(compiler, VsEnvironment{}, /*vs_active=*/false);
    assert(env.append_path.size() == 2);
    assert(env.overrides.size() == 1);
    assert(env.overrides.at("FOO") == "bar");

    // 环境准备：VS 模式，合并 PATH 并规范化键名
    VsEnvironment vs;
    // 通过缓存文件加载模拟 VS 环境
    auto cache = vs_cache_path(dir);
    assert(fsutil::write_bytes(cache, R"({"Path":"C:/VS/bin","INCLUDE":"C:/VS/include"})").ok());
    assert(vs.ensure_loaded(dir, compiler.vs).ok());
    env = prepare_process_env(compiler, vs, /*vs_active=*/true);
    assert(env.append_path.empty());
    assert(env.overrides.at("Path") == "C:/VS/bin;C:/ninja;C:/clang/bin");
    assert(env.overrides.at("INCLUDE") == "C:/VS/include");
    assert(env.overrides.at("FOO") == "bar");

    // envKeyValue 中的 path 覆盖同名变量（大小写不敏感，统一为 "Path"）
    compiler.env_key_value["path"] = "C:/custom/bin";
    env = prepare_process_env(compiler, vs, /*vs_active=*/true);
    assert(env.overrides.at("Path") == "C:/custom/bin");
    assert(env.overrides.count("path") == 0);

    assert(fsutil::remove(dir, /*recursive=*/true).ok());
    std::cout << "test_util OK\n";
    return 0;
}
