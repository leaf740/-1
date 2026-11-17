#pragma once
#include "idelay.hpp"
#include "igpio.hpp"
#include "iuart.hpp"

struct Board {
    IUart& uart;
    IGpio& led;
    IDelay& delay;
};

Board& GetBoard();