#include "board.hpp"

#include <cstdint>

extern "C" void PortTestMain(void) {
    Board& board = GetBoard();

    Status s = board.uart.Init(115200);
    if (!s.IsOk()) {
        for (;;) {
            board.led.Toggle();
            board.delay.Ms(200);
        }
    }

    static const uint8_t kMsg[] = "f411 uart ok\r\n";

    for (;;) {
        (void)board.uart.Write(kMsg, sizeof(kMsg) - 1U, 100);
        board.delay.Ms(1000);
    }
}
