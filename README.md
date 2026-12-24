# cmk

给 IDE / AI / 自动化工具封装的 CMake 命令行工具：读取工程内的 JSON 配置，统一管理
`configure` / `build` / `clean`，并内置工程模板、`.gitignore` / `.clang-format` 检查与详细使用说明。

> **完整使用说明已编译进二进制**：`cmk detail` 查看总览，`cmk detail all` 输出全部主题，
> 或按主题查看：`cmk detail commands|config|files|recipes|trouble|ai`。
> 本 README 只保留概览与构建说明。

## 特性

- 配置驱动：一份 `.cmk/cmk_config` 管理多个构建类型（Debug / Release / 自定义），支持 VS 环境自动注入或 MSYS2 等任意工具链
- 无参数重放：`cmk` 直接复用上次 build 参数做增量构建
- 内置资源：默认配置、`.clang-format`、`cmk new` 工程模板、`cmk detail` 说明均在构建期嵌入二进制，单文件分发
- UTF-8 优先：控制台输出、中文路径、子进程输出统一 UTF-8，无 Boost 依赖
- 环境缓存：VS `vcvars64.bat` 环境快照缓存到 `.cmk/cmk_cache`，避免每次启动 `cmd.exe`

## 依赖

| 依赖 | 来源 | 用途 |
| --- | --- | --- |
| [stdx](https://github.com/taynpg/stdx) | git submodule (`stdx/`) | console / encoding / process / string / iner |
| CLI11 | 系统安装（`CLI/CLI.hpp` 或 `CLI11.hpp`） | 命令行解析 |
| nlohmann/json | 系统安装 | 配置文件与缓存解析 |
| spdlog + fmt | 系统安装 | 日志 |

在 MSYS2 clang64 中以上三方库均可通过 pacman 安装：

```shell
pacman -S mingw-w64-clang-x86_64-cli11 mingw-w64-clang-x86_64-nlohmann-json \
          mingw-w64-clang-x86_64-spdlog mingw-w64-clang-x86_64-fmt \
          mingw-w64-clang-x86_64-cmake mingw-w64-clang-x86_64-ninja
```

## 构建

```shell
git clone --recurse-submodules https://github.com/taynpg/cmk.git
cd cmk
cmake -B build -G Ninja -DCMAKE_BUILD_TYPE=Release
cmake --build build
# 产物：build/bin/Release/cmk.exe
```

Windows 下默认开启 `CMK_STATIC_RUNTIME`，静态链接 C/C++ 运行时，产物不依赖 MSYS2 DLL，可单文件分发。
使用本工具自身构建时，仓库已附带 `.cmk/cmk_config`（clang64 配置）。

运行测试：

```shell
ctest --test-dir build --output-on-failure
```

## 调用说明

形式：`cmk [全局选项] <子命令> [子命令选项]`

| 全局选项 | 说明 |
| --- | --- |
| `-r, --root <dir>` | 项目根目录（默认当前目录，可放在子命令前后） |
| `-c, --config <file>` | 配置文件路径（默认 `.cmk/cmk_config`，相对 root） |

| 子命令 | 功能 |
| --- | --- |
| `new <工程名>` | 在当前工作目录新建内置模板工程（已存在则报错，不覆盖） |
| `config auto [-f]` | 生成默认 `.cmk/cmk_config` |
| `config -t <类型>` | 执行 cmake configure（Ninja，自动导出 `compile_commands.json`） |
| `build -t <类型>` | 执行 cmake build（未配置过则自动先 configure） |
| `clean build -t <类型> [--all]` | 删除指定/全部配置类型的构建目录 |
| `clean cache` | 删除环境缓存 `.cmk/cmk_cache` |
| `clean temp` | 删除构建参数缓存 `.cmk/cmk_temp` |
| `clean all` | 删除全部构建目录 + 环境缓存 + 参数缓存 |
| `check gitignore` | 幂等补齐 `.gitignore` 中的 `cmk_cache` / `cmk_temp` |
| `check format [-f]` | 生成/覆盖默认 `.clang-format` |
| `detail [主题]` | 查看内置详细使用说明 |

示例：

```shell
cmk new demo && cd demo
cmk config -t Debug
cmk build -t Debug
cmk                                  # 无参数：重放上次 build 参数
cmk clean build -t Debug -t Release   # 清理多个类型
```

排查问题可打开 debug 日志：`SPDLOG_LEVEL=debug`（Windows PowerShell：`$env:SPDLOG_LEVEL = "debug"`）。

## 配置文件

`cmk config auto` 生成默认配置；支持历史扁平/分组点号键与标准嵌套 JSON 两种写法。
详见 `cmk detail config`。

## 项目结构

```
src/
  main.cpp                  入口：UTF-8 终端、日志、命令行调度
  Application.*             顶层动作编排
  cli/                      CLI11 定义、detail 截获、无参数重放
  config/                   配置解析（强类型）
  env/                      vswhere / vcvars64 环境快照与子进程环境构造
  actions/                  CMake 调用、清理、脚手架动作
  embedded/                 stdx::iner 内嵌资源访问层
  util/                     UTF-8 文件/路径、字符串、Result、构建参数缓存
doc/detail-*.md             内嵌使用说明
template/demo/              内嵌工程模板
```

## License

MIT，见 [LICENSE](LICENSE)。
