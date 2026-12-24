#pragma once

#include <optional>
#include <string>
#include <utility>

namespace cmk {

/// 轻量结果类型：成功携带 T，失败携带 UTF-8 错误描述。
/// 用于让核心逻辑把错误返回给调用方，而不是在深层函数里直接决定退出码。
template <typename T>
class Result {
public:
    Result(T value) : value_(std::move(value)) {}

    static Result success(T value) { return Result(std::move(value)); }

    static Result fail(std::string message)
    {
        Result r;
        r.error_ = std::move(message);
        return r;
    }

    bool ok() const noexcept { return value_.has_value(); }
    explicit operator bool() const noexcept { return ok(); }

    T& value() & noexcept { return *value_; }
    const T& value() const& noexcept { return *value_; }
    T&& value() && noexcept { return std::move(*value_); }
    T* operator->() noexcept { return &(*value_); }
    const T* operator->() const noexcept { return &(*value_); }

    T value_or(T fallback) const& { return value_ ? *value_ : std::move(fallback); }

    const std::string& error() const noexcept { return error_; }

private:
    Result() = default;

    std::optional<T> value_;
    std::string error_;
};

template <>
class Result<void> {
public:
    static Result success() noexcept { return Result{}; }

    static Result fail(std::string message) { return Result{std::move(message)}; }

    bool ok() const noexcept { return error_.empty(); }
    explicit operator bool() const noexcept { return ok(); }

    const std::string& error() const noexcept { return error_; }

private:
    explicit Result(std::string message = {}) : error_(std::move(message)) {}

    std::string error_;
};

}   // namespace cmk
