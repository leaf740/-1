#pragma once
#include "ican.hpp"
#include "igpio.hpp"
#include "ii2c.hpp"
#include "iuart.hpp"

struct Board {
    IUart& uart;
    II2c& i2c;
    ICan& can;
    IGpio& led;
};

Board& GetBoard();