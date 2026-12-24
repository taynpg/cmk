#pragma once

#include <string>
#include <utility>
#include <vector>

namespace cmk::embedded {

/// `cmk config auto` 使用的默认配置模板（__VS_ENABLED__ 已按平台替换）。
const std::string& default_config();

/// `cmk check format` 使用的默认 .clang-format 内容。
const std::string& default_clang_format();

/// `cmk check gitignore` 需要保证存在的忽略项。
const std::vector<std::string>& gitignore_entries();

/// `cmk detail` 主题列表（展示与 all 拼接顺序）。
const std::vector<std::string>& detail_topics();

/// 按主题名读取内嵌说明；主题不存在时返回空串。
const std::string& detail_text(const std::string& topic);

/// `cmk new` 内置模板文件列表：(相对路径, 内容)，相对路径形如 "demo/CMakeLists.txt"。
const std::vector<std::pair<std::string, std::string>>& project_template();

}   // namespace cmk::embedded
