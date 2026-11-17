#include "app.hpp"
#include "board.hpp"

#include <cstdint>

namespace {
const uint8_t kHello[] = "hello from F103\r\n";
}

extern "C" void AppMain(void) {
    Board& board = GetBoard();

    Status s = board.uart.Init(115200);
    if (!s.IsOk()) {
        for (;;) {
            board.led.Toggle();
            board.delay.Ms(100);
        }
    }

    for (;;) {
        s = board.uart.Write(kHello, sizeof(kHello) - 1, 100);
        if (s.IsOk()) {
            board.led.Toggle();
        }
        board.delay.Ms(1000);
    }
}