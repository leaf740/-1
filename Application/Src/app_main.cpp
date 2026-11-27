#include "app.hpp"
#include "board.hpp"
#include "log.hpp"

#include "FreeRTOS.h"
#include "task.h"

#include <cstdint>
#include "mpu6050.hpp"
 
extern "C" {
volatile uint32_t g_can_rx_count = 0;
}

namespace {

const uint8_t kHello[] = "hello from F103\r\n";

Mpu6050* g_imu = nullptr;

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
void SensorTask(void* arg) {
    (void)arg;

    TickType_t last_wake = xTaskGetTickCount();
    TickType_t last_log = last_wake;

    for (;;) {
        if (g_imu != nullptr) {
            Status s = g_imu->Update();
            TickType_t now = xTaskGetTickCount();

            if ((now - last_log) >= pdMS_TO_TICKS(500)) {
                last_log = now;

                if (s.IsOk()) {
                    const ImuSample& d = g_imu->Data();
                    LOG_INFO(ErrCode::Ok,
                             "ax=%d ay=%d az=%d\r\n",
                             (int)(d.ax * 1000.0f),
                             (int)(d.ay * 1000.0f),
                             (int)(d.az * 1000.0f));
                } else {
                    LOG_WARN(s.code, "imu update failed\r\n");
                }
            }
        }

        vTaskDelayUntil(&last_wake, pdMS_TO_TICKS(10));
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

        Status i2c_status = board.i2c.Init(400000);
    if (!i2c_status.IsOk()) {
        LOG_ERROR(i2c_status.code, "i2c init failed\r\n");
    }

    static Mpu6050 imu(board.i2c, 0x68);
    Status imu_status = imu.Init();
    if (!imu_status.IsOk()) {
        LOG_WARN(imu_status.code, "mpu6050 init failed\r\n");
    } else {
        LOG_INFO(ErrCode::Ok, "mpu6050 ok\r\n");
    }
    g_imu = &imu;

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
    ok = xTaskCreate(SensorTask, "sensor", 256, nullptr, 3, nullptr);
    if (ok != pdPASS) {
        LOG_ERROR(ErrCode::HardwareFault, "create sensor task failed\r\n");
        for (;;) {
        }
    }
}