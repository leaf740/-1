#pragma once

#include "error.hpp"
#include <cstdint>

class IUart {
public:
    virtual ~IUart() = default;

    virtual Status Init(uint32_t baudrate) = 0;

    virtual Status Write(const uint8_t* data, uint16_t len,
                         uint32_t timeout_ms) = 0;
};