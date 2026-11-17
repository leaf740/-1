#pragma once

#include "error.hpp"

#include <cstdarg>
#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <cstring>

enum class LogLevel : uint8_t {
    Debug,
    Info,
    Warn,
    Error,
};

inline const char* ToString(LogLevel level) {
    switch (level) {
    case LogLevel::Debug: return "D";
    case LogLevel::Info:  return "I";
    case LogLevel::Warn:  return "W";
    case LogLevel::Error: return "E";
    default:              return "?";
    }
}

class ILogSink {
public:
    virtual ~ILogSink() = default;
    virtual void Write(const char* data, size_t len) = 0;
};

class Log {
public:
    static void SetSink(ILogSink* sink) {
        sink_ = sink;
    }

    static void Printf(LogLevel level, ErrCode code, const char* fmt, ...) {
        if (sink_ == nullptr || fmt == nullptr) {
            return;
        }

        char buf[96];
        int n = std::snprintf(buf, sizeof(buf), "[%s] %s: ",
                              ToString(level), ToString(code));
        if (n < 0 || n >= (int)sizeof(buf)) {
            return;
        }

        va_list ap;
        va_start(ap, fmt);
        std::vsnprintf(buf + n, sizeof(buf) - (size_t)n, fmt, ap);
        va_end(ap);

        sink_->Write(buf, std::strlen(buf));
    }

private:
    inline static ILogSink* sink_ = nullptr;
};

#define LOG_DEBUG(code, fmt, ...) Log::Printf(LogLevel::Debug, code, fmt, ##__VA_ARGS__)
#define LOG_INFO(code, fmt, ...)  Log::Printf(LogLevel::Info,  code, fmt, ##__VA_ARGS__)
#define LOG_WARN(code, fmt, ...)  Log::Printf(LogLevel::Warn,  code, fmt, ##__VA_ARGS__)
#define LOG_ERROR(code, fmt, ...) Log::Printf(LogLevel::Error, code, fmt, ##__VA_ARGS__)