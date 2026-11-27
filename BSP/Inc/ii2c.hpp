#pragma once

#include "error.hpp"

#include <cstddef>
#include <cstdint>

using I2cCallback = void (*)(void* ctx, Status status);

class II2c {
public:
    virtual ~II2c() = default;

    virtual Status Init(uint32_t speed_hz) = 0;

    virtual Status Write(uint8_t address,
                         const uint8_t* data, size_t len,
                         uint32_t timeout_ms) = 0;

    virtual Status Read(uint8_t address,
                        uint8_t* data, size_t len,
                        uint32_t timeout_ms) = 0;

    virtual Status WriteRead(uint8_t address,
                             const uint8_t* tx, size_t tx_len,
                             uint8_t* rx, size_t rx_len,
                             uint32_t timeout_ms) = 0;

    virtual Status ReadAsync(uint8_t address,
                             uint8_t* data, size_t len,
                             I2cCallback cb, void* ctx) = 0;
};