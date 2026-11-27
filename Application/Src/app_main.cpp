#include "app.hpp"
#include "board.hpp"
#include "log.hpp"

#include "FreeRTOS.h"
#include "queue.h"
#include "task.h"

#include <cstdint>
#include "mpu6050.hpp"
 
extern "C" {
volatile uint32_t g_can_rx_count = 0;
volatile uint32_t g_can_tx_count = 0;
volatile uint32_t g_can_task_loops = 0;
volatile int g_can_init_err = 0;
volatile int g_can_tx_err = 0;
volatile int g_can_task_created = 0;

volatile int g_imu_ax = 0;
volatile int g_imu_ay = 0;
volatile int g_imu_az = 0;
volatile int g_imu_err = 0;
volatile int g_imu_init_err = 0;

volatile uint32_t g_uart_rx_count = 0;

volatile int g_i2c_async_status = -1;
volatile int g_i2c_async_who = 0;
}

namespace {

const uint8_t kHello[] = "hello from F103\r\n";

Mpu6050* g_imu = nullptr;
QueueHandle_t g_imu_queue = nullptr;

class UartSink : public ILogSink {
public:
    UartSink(IUart& uart) : uart_(uart) {}

    void Write(const char* data, size_t len) override {
        (void)uart_.Write((const uint8_t*)data, len, 100);
    }

private:
    IUart& uart_;
};

void OnI2cAsync(void*, Status s) {
    g_i2c_async_status = static_cast<int>(s.code);
}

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

    uint8_t rx[16];

    for (;;) {
        Status s = board.uart.Write(kHello, sizeof(kHello) - 1, 100);
        if (!s.IsOk()) {
            LOG_ERROR(s.code, "uart write failed\r\n");
        }

        size_t n = 0;
        s = board.uart.Read(rx, sizeof(rx), n, 10);
        if (s.IsOk()) {
            g_uart_rx_count += static_cast<uint32_t>(n);
        }

        ImuSample sample{};
        if (g_imu_queue != nullptr &&
            xQueueReceive(g_imu_queue, &sample, 0) == pdPASS) {
            LOG_INFO(ErrCode::Ok,
                     "imu ax=%d ay=%d az=%d\r\n",
                     static_cast<int>(sample.ax * 1000.0f),
                     static_cast<int>(sample.ay * 1000.0f),
                     static_cast<int>(sample.az * 1000.0f));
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

            if (s.IsOk()) {
                const ImuSample& d = g_imu->Data();

                g_imu_ax = static_cast<int>(d.ax * 1000.0f);
                g_imu_ay = static_cast<int>(d.ay * 1000.0f);
                g_imu_az = static_cast<int>(d.az * 1000.0f);
                g_imu_err = 0;

                if (g_imu_queue != nullptr) {
                    ImuSample sample = d;
                    (void)xQueueOverwrite(g_imu_queue, &sample);
                }
            } else {
                g_imu_err = static_cast<int>(s.code);
            }

            if ((now - last_log) >= pdMS_TO_TICKS(500)) {
                last_log = now;

                if (s.IsOk()) {
                    LOG_INFO(ErrCode::Ok,
                             "ax=%d ay=%d az=%d\r\n",
                             g_imu_ax, g_imu_ay, g_imu_az);
                } else {
                    LOG_WARN(s.code, "imu update failed\r\n");
                }
            }
        }

        vTaskDelayUntil(&last_wake, pdMS_TO_TICKS(10));
    }
}

void CanTask(void* arg) {
    (void)arg;
    Board& board = GetBoard();

    uint8_t counter = 0;

    for (;;) {
        ++g_can_task_loops;

        CanFrame tx{};
        tx.id = 0x123;
        tx.dlc = 1;
        tx.data[0] = counter++;

        Status s = board.can.Send(tx, 10);
        if (!s.IsOk()) {
            g_can_tx_err = static_cast<int>(s.code);
            LOG_ERROR(s.code, "can send failed\r\n");
        } else {
            g_can_tx_err = 0;
            ++g_can_tx_count;
        }

        if (board.can.HasFrame()) {
            CanFrame rx{};
            if (board.can.Receive(rx).IsOk()) {
                ++g_can_rx_count;

                LOG_INFO(ErrCode::Ok,
                         "can rx id=0x%X data=%u\r\n",
                         static_cast<unsigned>(rx.id),
                         static_cast<unsigned>(rx.data[0]));
            }
        }

        vTaskDelay(pdMS_TO_TICKS(100));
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
    g_imu_init_err = static_cast<int>(imu_status.code);
    if (!imu_status.IsOk()) {
        LOG_WARN(imu_status.code, "mpu6050 init failed\r\n");
    } else {
        LOG_INFO(ErrCode::Ok, "mpu6050 ok\r\n");
    }
    g_imu = &imu;

    g_imu_queue = xQueueCreate(1, sizeof(ImuSample));
    if (g_imu_queue == nullptr) {
        LOG_ERROR(ErrCode::HardwareFault, "create imu queue failed\r\n");
    }

    static uint8_t who_am_i = 0;
    uint8_t who_reg = 0x75;
    Status who_write = board.i2c.Write(0x68, &who_reg, 1, 100);

    if (who_write.IsOk()) {
        g_i2c_async_status = -1;

        Status who_read = board.i2c.ReadAsync(
            0x68, &who_am_i, 1, OnI2cAsync, nullptr);

        if (who_read.IsOk()) {
            for (int i = 0; i < 10 && g_i2c_async_status == -1; ++i) {
                board.delay.Ms(10);
            }

            g_i2c_async_who = static_cast<int>(who_am_i);

            if (g_i2c_async_status == -1) {
                g_i2c_async_status = static_cast<int>(ErrCode::Timeout);
            }
        } else {
            g_i2c_async_status = static_cast<int>(who_read.code);
        }
    } else {
        g_i2c_async_status = static_cast<int>(who_write.code);
    }

    Status can_status = board.can.Init(500000, true);  // true = Loopback
    g_can_init_err = static_cast<int>(can_status.code);
    if (!can_status.IsOk()) {
        LOG_ERROR(can_status.code, "can init failed\r\n");
    }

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

    ok = xTaskCreate(CanTask, "can", 256, nullptr, 2, nullptr);
    if (ok != pdPASS) {
        LOG_ERROR(ErrCode::HardwareFault, "create can task failed\r\n");
        for (;;) {
        }
    }
    g_can_task_created = 1;
}