## 给 AI / 自动化工具的操作约束

- 不要手写长串 `cmake -G Ninja …`，优先用 `cmk config/build -t …`。
- 不要删除或手改 `.cmk/cmk_cache`、`.cmk/cmk_temp`；需要重置用 `cmk clean cache|temp|all`。
- 修改 `.cmk/cmk_config` 后若涉及编译器/生成器变化，先 `cmk clean build -t <类型>` 再 configure。
- 一个命令失败（退出码 1）时不要重复原命令"碰运气"，先读 `[error]` 行，按 `cmk detail trouble` 处理。
- 判定成功以**退出码**为准（0 成功），而不是仅看输出中有无 warning。
- 需要了解全部行为时读 `cmk detail all` 即可，无需依赖仓库内的说明文档。

## 命令速查（机器友好）

```
cmk config auto [-f]
cmk config -t <TYPE>
cmk build -t <TYPE>
cmk
cmk clean build -t <TYPE>... | --all
cmk clean cache | temp | all
cmk check gitignore [-f]
cmk check format [-f]
cmk detail [overview|commands|config|files|recipes|trouble|ai|all]
```
