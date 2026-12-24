## 配置文件 `.cmk/cmk_config`

`cmk config auto` 生成的默认模板（Windows）：

```json
{
    "version": 1,
    "cmake.bin": "cmake",
    "cmake.compiler.vs": {
        "cmake.compiler.vs.enabled": true,
        "cmake.compiler.vswhere.path": "C:/Program Files (x86)/Microsoft Visual Studio/Installer/vswhere.exe",
        "cmake.compiler.vs.version": ""
    },
    "cmake.compiler.env": "",
    "cmake.compiler.envKeyValue": {},
    "cmake.compiler.c": "",
    "cmake.compiler.cxx": "",
    "configuration": {
        "Debug": {
            "build.directory": "build",
            "cmake.prefix.append": "",
            "cmake.options": ["-Wno-dev", "-DCMAKE_BUILD_TYPE=Debug"]
        }
    }
}
```

字段语义：

| 字段 | 说明 |
| --- | --- |
| `cmake.bin` | cmake 可执行文件名/路径，留空用默认 `cmake` |
| `cmake.compiler.vs.enabled` | true 时 configure/build 前自动注入 vcvars64 环境 |
| `cmake.compiler.vswhere.path` | vswhere.exe 路径 |
| `cmake.compiler.vs.version` | 限定 VS 版本：`15.0`/`16.0`/`17.0`/`18.0`，留空取最新 |
| `cmake.compiler.env` | 追加到 PATH 的目录，**分号**分隔（仅追加，不覆盖） |
| `cmake.compiler.envKeyValue` | 自定义环境变量 JSON 对象，同名覆盖；示例 `{"FOO":"bar"}` |
| `cmake.compiler.c` / `cmake.compiler.cxx` | 指定 C/C++ 编译器（透传 `-DCMAKE_C_COMPILER` / `-DCMAKE_CXX_COMPILER`） |
| `configuration.<类型>.build.directory` | 该类型构建目录（相对 root） |
| `configuration.<类型>.cmake.prefix.append` | 追加 `CMAKE_PREFIX_PATH`，分号分隔 |
| `configuration.<类型>.cmake.options` | 额外透传的 cmake 选项数组 |

固定行为（配置里无需写）：生成器 `Ninja`；始终追加 `-DCMAKE_EXPORT_COMPILE_COMMANDS=ON`。

配置文件同时兼容两种写法：历史扁平/分组点号键（如上），以及标准嵌套 JSON，例如
`{"cmake": {"compiler": {"vs": {"enabled": false}}}}`。

### 示例：改用 MSYS2 clang64 工具链（不使用 Visual Studio）

```json
{
    "cmake.bin": "C:/msys64/clang64/bin/cmake.exe",
    "cmake.compiler.vs": { "cmake.compiler.vs.enabled": false },
    "cmake.compiler.env": "C:/msys64/clang64/bin",
    "cmake.compiler.c": "C:/msys64/clang64/bin/clang.exe",
    "cmake.compiler.cxx": "C:/msys64/clang64/bin/clang++.exe",
    "configuration": {
        "Release": {
            "build.directory": "build-Release",
            "cmake.prefix.append": "C:/msys64/clang64",
            "cmake.options": [
                "-DCMAKE_BUILD_TYPE=Release",
                "-DCMAKE_MAKE_PROGRAM=C:/msys64/clang64/bin/ninja.exe"
            ]
        }
    }
}
```

注意 `cmake.prefix.append` **不要带结尾分号**：`-DCMAKE_PREFIX_PATH` 的分号是列表分隔符，
结尾分号会让紧随其后的参数被当成第二个路径。

切换工具链后必须清掉旧构建目录，否则 `CMakeCache.txt` 里仍是旧编译器：
`cmk clean build -t <类型>` 再 `cmk config -t <类型>`。

### 增加 Release 构建

在 `configuration` 下照 Debug 复制一段，键名改 `Release`，`build.directory` 建议 `build-Release`，
options 用 `-DCMAKE_BUILD_TYPE=Release`。之后即可 `cmk build -t Release`。
