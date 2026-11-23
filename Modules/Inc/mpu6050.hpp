#pragma once

#include "error.hpp"
#include "ii2c.hpp"

#include <cstdint>

struct ImuSample {
    float ax{0};
    float ay{0};
    float az{0};
    float gx{0};
    float gy{0};
    float gz{0};
    bool valid{false};
};

class Mpu6050 {
public:
    Mpu6050(II2c& bus, uint8_t address = 0x68)
        : bus_(bus), address_(address) {}

    Status Init();
    Status Update();
    Status SelfTest();

    const ImuSample& Data() const { return data_; }
    bool IsValid() const { return data_.valid; }

private:
    Status WriteReg(uint8_t reg, uint8_t value);
    Status ReadReg(uint8_t reg, uint8_t& value);

    II2c& bus_;
    uint8_t address_;
    ImuSample data_{};
};