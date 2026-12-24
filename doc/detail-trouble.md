## 排错（按现象处理）

| 现象 | 原因 / 处理 |
| --- | --- |
| `配置类型 [X] 在配置文件中不存在` | 漏了 `-t`，或该类型未在 `configuration` 中定义 |
| `clean build 需要 -t <配置类型> 或 --all` | 按提示补参数 |
| 找不到 `ninja` | 安装 Ninja，或在 `cmake.compiler.env` 中加入 ninja 所在目录（分号分隔） |
| 找不到 `cl.exe` / 编译器异常 | 确认 `vs.enabled=true`；必要时 `cmk clean cache` 重建环境缓存 |
| vswhere 执行失败 / 系统找不到指定的路径 | `cmake.compiler.vswhere.path` 指向了不存在的 VS 安装；改用其他工具链时把 `vs.enabled` 设为 false |
| 配置改了但像没生效 | 旧 `CMakeCache.txt` 残留：`cmk clean build -t <类型>` 后重新 configure |
| `cmk_temp 解析失败` | `cmk clean temp` 后带完整参数重新执行 |
| 想看到更详细日志 | 设置环境变量 `SPDLOG_LEVEL=debug`（Windows：`set SPDLOG_LEVEL=debug`） |
| `-V` 显示的 commit 不是最新的 | Git 信息只在 CMake **Configure** 阶段读取，切换分支/拉取后需重新 `cmk config -t <类型>` |
| 想知道版本号从哪来 | 语义化版本号在 `CMakeLists.txt` 的 `CMK_VERSION_MAJOR/MINOR/PATCH` 维护；`git tag` 仅作发布标记，不参与版本号推导 |
| 控制台中文乱码 | 程序输出的是正确 UTF-8，乱码发生在「字节 → 控制台」这一步。确认 `stdx::console::init()` 已在 `main()` 开头调用；可用 `objdump -p cmk.exe \| grep WriteConsoleW` 复核，缺失即说明 Windows UTF-8 适配未编入 |

每步 cmk 都会以 `[info] 执行: <实际 cmake 命令>` 打印它真正运行的命令行。排查问题时先核对该行。
