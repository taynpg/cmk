# cmk — 使用说明总览

cmk 是 **cmake 命令行封装工具**：读取工程内的 JSON 配置，统一管理 configure / build / clean，
并把常用辅助动作（新建模板工程、补 .gitignore、生成 .clang-format）一并收进来。

## 30 秒上手

从零开始（在当前工作目录新建 demo 工程）：

```
cmk new demo           # 内置模板：CMakeLists + main.cpp + .cmk + .zed + .gitignore
cd demo
cmk config -t Debug    # 配置（cmake configure）
cmk build -t Debug     # 构建（未配置过会自动先 configure）
cmk                    # 无参数 = 重放上次 build 的参数（日常增量构建）
```

已在含 `CMakeLists.txt` 的工程根目录下时，从 `cmk config auto` 开始即可。

## 铁律

1. `config` / `build` 必须带 `-t <类型>`（如 `-t Debug`），除非使用无参数重放。
2. 命令在**工程根目录**执行，或用 `-r <工程根目录>` 指定别处。
3. 退出码 `0` 成功、`1` 失败。失败时先看 `[error]` 行和 cmk 打印的实际 cmake 命令。

## 命令地图

| 命令 | 作用 |
| --- | --- |
| `cmk new demo` | 在当前目录新建内置模板工程（已存在则报错退出） |
| `cmk config -t <类型>` | 执行 cmake configure |
| `cmk config auto [-f]` | 生成/覆盖默认配置文件 |
| `cmk build -t <类型>` | 执行 cmake build |
| `cmk`（无参数） | 重放上次 build 参数 |
| `cmk clean build -t <类型>` | 删除该类型的构建目录 |
| `cmk clean build --all` | 删除所有类型的构建目录 |
| `cmk clean cache` | 删除环境缓存 `.cmk/cmk_cache` |
| `cmk clean temp` | 删除参数缓存 `.cmk/cmk_temp` |
| `cmk clean all` | 以上全部 |
| `cmk check gitignore` | 检查并补齐 `.gitignore` 忽略项 |
| `cmk check format [-f]` | 生成默认 `.clang-format` |
| `cmk detail [主题]` | 查看这份详细说明 |

## 深入阅读

```
cmk detail commands    # 每个子命令的精确语法与行为
cmk detail config      # .cmk/cmk_config 所有字段语义
cmk detail files       # 工程内产生的文件/目录
cmk detail recipes     # 典型场景配方（首次、增量、新增类型、完全重来…）
cmk detail trouble     # 排错：按现象处理
cmk detail ai          # 给 AI / 自动化工具的操作约束
cmk detail all         # 一次输出全部主题
```
