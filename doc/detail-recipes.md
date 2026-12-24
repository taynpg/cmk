## 典型场景

### A. 全新 CMake 工程首次使用

```
cmk config auto
cmk check gitignore
cmk config -t Debug
cmk build -t Debug
```

### B. 改代码后的日常增量构建

```
cmk            # 等价于重放 cmk build -t Debug
```

### C. 切换 / 新增构建类型

在配置文件 `configuration` 下新增 `Release` 段后：

```
cmk config -t Release
cmk build -t Release
```

### D. 改了 CMakeLists.txt，想强制重新 configure

```
cmk config -t Debug     # config 子命令总是强制执行 configure
cmk build -t Debug
```

### E. 怀疑环境缓存损坏 / 换了 VS 版本

```
cmk clean cache
cmk build -t Debug      # 会重新生成环境快照
```

### F. 完全重来

```
cmk clean all
cmk config -t Debug && cmk build -t Debug
```

### G. 工程不在当前目录

```
cmk -r D:/path/to/project config auto
cmk -r D:/path/to/project build -t Debug
```

### H. 切换工具链（如 VS → MSYS2 UCRT64）

1. 改 `.cmk/cmk_config`（见 `cmk detail config`）
2. `cmk clean build -t <类型>`（旧 CMakeCache 记录了旧编译器）
3. `cmk config -t <类型> && cmk build -t <类型>`
