#pragma once
#include "error.hpp"
#include <cstddef>
#include <cstdint>

class IUart {
public:
    virtual ~IUart() = default;

    virtual Status Init(uint32_t baudrate) = 0;

    virtual Status Write(const uint8_t* data, size_t len,
                         uint32_t timeout_ms) = 0;

    virtual Status Read(uint8_t* data, size_t max_len,
                        size_t& out_len, uint32_t timeout_ms) = 0;
};