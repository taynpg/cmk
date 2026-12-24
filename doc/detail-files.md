## 工程内产生的文件 / 目录

```
<工程根>/
├── .cmk/
│   ├── cmk_config     # 用户配置（受版本控制，建议提交）
│   ├── cmk_cache      # 环境变量快照缓存（应忽略）
│   └── cmk_temp       # 上次 build 参数，用于无参数重放（应忽略）
├── build/             # Debug 构建目录（按 build.directory，应忽略）
└── build-Release/     # 多类型时的其他构建目录（应忽略）
```

`cmk check gitignore` 会自动把 `cmk_cache`、`cmk_temp` 追加进 `.gitignore`。
构建目录请自行忽略（如 `build/`、`build-*/`）。

## 编译进二进制的默认资源

以下内容通过 `stdx::iner` 在构建期嵌入 cmk.exe，运行时无需外部文件：

| 资源 | 用途 |
| --- | --- |
| `.cmk/cmk_config.template` | `cmk config auto` 的模板（`__VS_ENABLED__` 按平台替换） |
| `.clang-format` | `cmk check format` 的默认版本 |
| `template/demo/*` | `cmk new <工程名>` 的 5 个模板文件（虚拟路径 `template/demo/...`） |
| `doc/detail-*.md` | `cmk detail` 输出的使用说明 |

因此修改这些源文件后需要重新编译，才能反映到 `cmk detail` / `config auto` / `cmk new` 的输出。

## cmk new 生成的文件

`cmk new <工程名>` 在**当前工作目录**生成同名目录，不读取 `-r`。以 `cmk new someTest` 为例：

```
someTest/
├── CMakeLists.txt        # C++17 最小工程，project(someTest) / add_executable(someTest main.cpp)
├── main.cpp
├── .cmk/cmk_config       # 可直接被 cmk 读取：Debug/Release 两套配置
├── .zed/settings.json    # Zed: clice 优先、禁用 clangd（含 "..." 语法）
└── .gitignore            # 含 cmk_cache / cmk_temp / 构建目录等忽略项
```

模板中的 `__PROJECT_NAME__` 写出时替换为传入的工程名；`demo` 仅为内置模板代号。目标目录已存在时整条命令直接失败退出，不做覆盖或合并。
