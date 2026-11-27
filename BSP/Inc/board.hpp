#pragma once
#include "idelay.hpp"
#include "igpio.hpp"
#include "iuart.hpp"
#include "ii2c.hpp"
#include "ican.hpp"

struct Board {
    IUart& uart;
    IGpio& led;
    IDelay& delay;
    II2c& i2c;
    ICan& can;
};

Board& GetBoard();