## 命令参考（精确语法）

通用形式：

```
cmk [全局选项] <子命令> [子命令选项]
```

全局选项可放在子命令前或后（子命令均为 fallthrough）：

| 选项 | 说明 | 默认 |
| --- | --- | --- |
| `-r, --root <dir>` | 工程根目录 | 当前工作目录 |
| `-c, --config <file>` | 配置文件路径（相对 root） | `.cmk/cmk_config` |
| `-h, --help` | 打印帮助并退出（首行为版本号） | — |
| `-V, --version` | 版本与构建信息：`cmk v1.1.0 (main@2c2a64d6)` | — |

### new <工程名>

在当前工作目录下用内置模板新建 cmake 工程（`-r` 对这条命令不生效）。`<工程名>` 可以是任意合法名称，`demo` 只是内置模板的代号。

```
cmk new someTest       # 生成 someTest/（内部 project(someTest)）
cmk new demo           # 生成 demo/
```

生成结构（以 `cmk new someTest` 为例）：

```
someTest/
├── CMakeLists.txt        # project(someTest)，C++17，add_executable(someTest main.cpp)
├── main.cpp              # Hello, someTest!
├── .cmk/cmk_config       # 含 Debug / Release 两套配置（MSYS2 clang64）
├── .zed/settings.json    # Zed: C/C++ 使用 clice，禁用 clangd
└── .gitignore            # C++ 编译产物 / 构建目录 / cmk 缓存忽略项
```

- 模板内容编译进二进制，不依赖外部文件。
- 目标目录（如 `./someTest`）**已存在则报错并以退出码 1 退出**，不覆盖任何文件。
- 模板里的 `__PROJECT_NAME__` 会替换成传入的工程名（用于 `project()` 与 `add_executable()`）。
- 工程名含路径分隔符或为 `.`/`..` 时会被拒绝，避免写到工作目录之外。

新建后可直接接着：

```
cd someTest && cmk config -t Debug && cmk build -t Debug
```

### config auto [-f]

在 `<root>/.cmk/cmk_config` 生成默认配置模板。`-f/--force` 强制覆盖已有文件。
模板中 `cmake.compiler.vs.enabled` 按平台自动取值：Windows=true，其他=false。

### config -t <类型>

执行 cmake configure（等价 `cmake -S <root> -B <build目录> -G Ninja …`）。
类型必须存在于配置文件的 `configuration` 段。`config` 每次都强制执行 configure。

### build -t <类型>

执行 `cmake --build <build目录> --config <类型>`。
若构建目录缺少 `CMakeCache.txt`，会**自动先 configure**。构建成功后参数存入 `.cmk/cmk_temp`。

### 无参数 cmk

当前目录存在 `.cmk/cmk_temp` 时按上次 build 参数重放（一键增量构建）；
不存在则打印帮助并以退出码 1 结束。

### clean <目标>

| 命令 | 作用 |
| --- | --- |
| `clean build -t <类型>` | 删除该类型的构建目录（`-t` 可重复） |
| `clean build --all` | 删除配置文件中**所有**类型的构建目录 |
| `clean cache` | 删除环境缓存 `.cmk/cmk_cache` |
| `clean temp` | 删除参数缓存 `.cmk/cmk_temp` |
| `clean all` | 以上全部 |

`clean build` 必须给 `-t <类型>` 或 `--all`，否则报错退出。

### check <gitignore|format> [-f]

| 命令 | 作用 |
| --- | --- |
| `check gitignore` | 检查 `.gitignore` 是否含 `cmk_cache`、`cmk_temp`，缺失则幂等追加（不重复行） |
| `check format` | 不存在 `.clang-format` 时生成内置默认版本；`-f` 强制覆盖 |

### detail [主题]

```
cmk detail              # 总览（等同 cmk detail overview）
cmk detail all          # 全部主题
```

主题：`overview` / `commands` / `config` / `files` / `recipes` / `trouble` / `ai`。
未知主题会报错并列出可用主题，退出码 1。
