#pragma once

#include "error.hpp"

class IGpio {
public:
    virtual ~IGpio() = default;

    virtual Status Toggle() = 0;
};