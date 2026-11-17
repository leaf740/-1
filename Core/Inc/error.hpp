#pragma once

#include <cstdint>

enum class ErrCode {
    Ok = 0,
    InvalidArgument,
    Timeout,
    HardwareFault,
    NotInitialized,
};

struct Status {
    ErrCode code{ErrCode::Ok};

    bool IsOk() const {
        return code == ErrCode::Ok;
    }

    static Status Success() {
        return Status{};
    }

    static Status Failure(ErrCode e) {
        return Status{e};
    }
};
inline const char* ToString(ErrCode e) {
    switch (e) {
    case ErrCode::Ok: return "Ok";
    case ErrCode::InvalidArgument: return "InvalidArgument";
    case ErrCode::Timeout: return "Timeout";
    case ErrCode::HardwareFault: return "HardwareFault";
    case ErrCode::NotInitialized: return "NotInitialized";
    default: return "Unknown";
    }
}