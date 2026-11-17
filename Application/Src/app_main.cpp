#include "app.hpp"
#include "board.hpp"
#include "log.hpp"

#include "FreeRTOS.h"
#include "task.h"

#include <cstdint>

namespace {

const uint8_t kHello[] = "hello from F103\r\n";

class UartSink : public ILogSink {
public:
    UartSink(IUart& uart) : uart_(uart) {}

    void Write(const char* data, size_t len) override {
        (void)uart_.Write((const uint8_t*)data, len, 100);
    }

private:
    IUart& uart_;
};

void BlinkTask(void* arg) {
    (void)arg;
    Board& board = GetBoard();
    TickType_t last_wake = xTaskGetTickCount();

    for (;;) {
        (void)board.led.Toggle();
        vTaskDelayUntil(&last_wake, pdMS_TO_TICKS(500));
    }
}

void UartTask(void* arg) {
    (void)arg;
    Board& board = GetBoard();
    TickType_t last_wake = xTaskGetTickCount();

    for (;;) {
        Status s = board.uart.Write(kHello, sizeof(kHello) - 1, 100);
        if (!s.IsOk()) {
            LOG_ERROR(s.code, "uart write failed\r\n");
        }
        vTaskDelayUntil(&last_wake, pdMS_TO_TICKS(1000));
    }
}

}

extern "C" void AppMain(void) {
    Board& board = GetBoard();

    Status s = board.uart.Init(115200);
    if (!s.IsOk()) {
        for (;;) {
            board.led.Toggle();
            board.delay.Ms(200);
        }
    }

    static UartSink sink(board.uart);
    Log::SetSink(&sink);
    LOG_INFO(ErrCode::Ok, "app start\r\n");

    BaseType_t ok = xTaskCreate(BlinkTask, "blink", 128, nullptr, 2, nullptr);
    if (ok != pdPASS) {
        LOG_ERROR(ErrCode::HardwareFault, "create blink task failed\r\n");
        for (;;) {
        }
    }

    ok = xTaskCreate(UartTask, "uart", 256, nullptr, 1, nullptr);
    if (ok != pdPASS) {
        LOG_ERROR(ErrCode::HardwareFault, "create uart task failed\r\n");
        for (;;) {
        }
    }

    vTaskStartScheduler();

    for (;;) {
    }
}