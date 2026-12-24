#pragma once

#include <string>
#include <string_view>
#include <vector>

namespace cmk::str {

/// 去除两端 ASCII 空白。
std::string trim(std::string_view s);

/// 按分隔符拆分，可选择是否保留空字段。
std::vector<std::string> split(std::string_view s, char delim, bool keep_empty = false);

/// 用分隔符拼接字符串列表。
std::string join(const std::vector<std::string>& parts, std::string_view delim);

/// ASCII 大小写不敏感比较（不破坏 UTF-8 多字节序列）。
bool iequals(std::string_view a, std::string_view b);

/// 替换全部出现（from 为空时原样返回）。
std::string replace_all(std::string_view s, std::string_view from, std::string_view to);

/// CRLF / CR 统一归一化为 LF，避免 Windows 文本模式写出时产生 \r\r\n。
std::string normalize_line_endings(std::string_view s);

}   // namespace cmk::str
