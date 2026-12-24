#pragma once

#include "util/Result.hpp"

#include <filesystem>
#include <string>
#include <string_view>

namespace cmk::fsutil {

namespace fs = std::filesystem;

/// 由 UTF-8 字符串构造原生 path（Windows 下通过 u8path 直接转为 UTF-16，不依赖 locale）。
fs::path path_from_utf8(std::string_view utf8);
std::string to_utf8(const fs::path& path);

/// 转成绝对路径并规范化（消除 . / ..）。失败时返回错误。
Result<fs::path> absolute_normalized(const fs::path& path);

/// 若 base 为相对路径则基于 root 解析，否则直接使用。
fs::path resolve_under(const fs::path& root, const fs::path& path);

bool exists(const fs::path& path) noexcept;

Result<void> create_directories(const fs::path& dir);

/// 以二进制方式读取整个文件，不做换行转换。
Result<std::string> read_bytes(const fs::path& file);

/// 以二进制方式写整个文件（截断或新建）。
Result<void> write_bytes(const fs::path& file, std::string_view content);

/// 删除文件或目录；目标不存在时视为成功。
Result<void> remove(const fs::path& path, bool recursive = false);

}   // namespace cmk::fsutil
