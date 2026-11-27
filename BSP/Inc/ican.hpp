#pragma once

#include "error.hpp"

#include <array>
#include <cstdint>

struct CanFrame {
    uint32_t id{0};
    uint8_t dlc{0};
    std::array<uint8_t, 8> data{};
};

class ICan {
public:
    virtual ~ICan() = default;

    virtual Status Init(uint32_t bitrate, bool loopback) = 0;
    virtual Status Send(const CanFrame& frame, uint32_t timeout_ms) = 0;

    virtual bool HasFrame() = 0;
    virtual Status Receive(CanFrame& frame) = 0;

    virtual Status RecoverBusOff() = 0;
};