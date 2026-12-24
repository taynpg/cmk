#include "util/Filesystem.hpp"

#include <cstdio>
#include <system_error>

namespace cmk::fsutil {

namespace {

/// 以 UTF-8 路径打开二进制文件。Windows 下走 _wfopen，避免 ANSI 代码页乱码。
std::FILE* open_binary(const fs::path& path, const char* mode)
{
#ifdef _WIN32
    wchar_t wmode[8] = {};
    for (std::size_t i = 0; mode[i] != '\0' && i + 1 < 8; ++i) {
        wmode[i] = static_cast<wchar_t>(mode[i]);
    }
    return _wfopen(path.wstring().c_str(), wmode);
#else
    return std::fopen(path.c_str(), mode);
#endif
}

}   // namespace

fs::path path_from_utf8(std::string_view utf8)
{
    // u8path 直接按 UTF-8 构造原生路径（Windows 下为 UTF-16），不依赖当前 locale。
    return fs::u8path(std::string(utf8));
}

std::string to_utf8(const fs::path& path)
{
    return path.u8string();
}

Result<fs::path> absolute_normalized(const fs::path& path)
{
    std::error_code ec;
    fs::path abs = fs::absolute(path, ec);
    if (ec) {
        return Result<fs::path>::fail("无法解析绝对路径 '" + to_utf8(path) + "': " + ec.message());
    }
    return abs.lexically_normal();
}

fs::path resolve_under(const fs::path& root, const fs::path& path)
{
    return path.is_absolute() ? path : (root / path);
}

bool exists(const fs::path& path) noexcept
{
    std::error_code ec;
    return fs::exists(path, ec);
}

Result<void> create_directories(const fs::path& dir)
{
    if (dir.empty()) {
        return Result<void>::success();
    }
    std::error_code ec;
    fs::create_directories(dir, ec);
    if (ec) {
        return Result<void>::fail("创建目录失败 '" + to_utf8(dir) + "': " + ec.message());
    }
    return Result<void>::success();
}

Result<std::string> read_bytes(const fs::path& file)
{
    std::FILE* fp = open_binary(file, "rb");
    if (fp == nullptr) {
        return Result<std::string>::fail("无法打开文件: " + to_utf8(file));
    }
    std::string content;
    char buffer[8192];
    for (;;) {
        std::size_t n = std::fread(buffer, 1, sizeof(buffer), fp);
        content.append(buffer, n);
        if (n < sizeof(buffer)) {
            if (std::ferror(fp)) {
                std::fclose(fp);
                return Result<std::string>::fail("读取文件失败: " + to_utf8(file));
            }
            break;
        }
    }
    std::fclose(fp);
    return content;
}

Result<void> write_bytes(const fs::path& file, std::string_view content)
{
    if (auto r = fsutil::create_directories(file.parent_path()); !r) {
        return r;
    }
    std::FILE* fp = open_binary(file, "wb");
    if (fp == nullptr) {
        return Result<void>::fail("无法创建文件: " + to_utf8(file));
    }
    const bool ok = content.empty() || std::fwrite(content.data(), 1, content.size(), fp) == content.size();
    const bool closed = std::fclose(fp) == 0;
    if (!ok || !closed) {
        return Result<void>::fail("写入文件失败: " + to_utf8(file));
    }
    return Result<void>::success();
}

Result<void> remove(const fs::path& path, bool recursive)
{
    std::error_code ec;
    if (!fs::exists(path, ec)) {
        return Result<void>::success();
    }
    if (recursive) {
        fs::remove_all(path, ec);
    } else {
        fs::remove(path, ec);
    }
    if (ec) {
        return Result<void>::fail("删除失败 '" + to_utf8(path) + "': " + ec.message());
    }
    return Result<void>::success();
}

}   // namespace cmk::fsutil
