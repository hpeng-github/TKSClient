/**
 *  Result.h — lightweight Result<T> (std::expected polyfill for C++20)
 *
 *  @since  2026-11-16
 */
#ifndef __TKN_NET_RESULT_H__
#define __TKN_NET_RESULT_H__

#include <optional>
#include <system_error>
#include <utility>

namespace tkn {

template<typename T>
class Result {
public:
    // Success constructor
    Result(T val) : m_value(std::move(val)) {}

    // Error constructor (implicit from error_code)
    Result(std::error_code ec) : m_error(ec) {}

    // Query
    bool has_value() const noexcept { return !m_error && m_value.has_value(); }
    explicit operator bool() const noexcept { return has_value(); }

    // Access
    T& value() { return *m_value; }
    const T& value() const { return *m_value; }
    T& operator*() { return *m_value; }
    const T& operator*() const { return *m_value; }
    T* operator->() { return &*m_value; }
    const T* operator->() const { return &*m_value; }

    std::error_code error() const noexcept { return m_error; }

    // Convenience
    T value_or(T fallback) const {
        return has_value() ? std::move(*m_value) : std::move(fallback);
    }

private:
    std::optional<T>    m_value;
    std::error_code     m_error;
};

// void specialization
template<>
class Result<void> {
public:
    Result() = default;
    Result(std::error_code ec) : m_error(ec) {}

    bool has_value() const noexcept { return !m_error; }
    explicit operator bool() const noexcept { return has_value(); }
    std::error_code error() const noexcept { return m_error; }

private:
    std::error_code m_error;
};

} // namespace tkn

#endif // __TKN_NET_RESULT_H__
