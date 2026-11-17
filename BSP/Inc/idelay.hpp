#pragma once
#include <cstdint>

class IDelay {
public:
    virtual ~IDelay() = default;
    virtual void Ms(uint32_t ms) = 0;
};