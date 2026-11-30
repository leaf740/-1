#include "main.h"
#include "board.hpp"

extern "C" {
extern UART_HandleTypeDef huart1;
extern TIM_HandleTypeDef htim2;
}

namespace {

class UartF411 final : public IUart {
public:
    explicit UartF411(UART_HandleTypeDef* h) : h_(h) {}

    Status Init(uint32_t baudrate) override {
        (void)baudrate;
        return Status::Success();
    }

    Status Write(const uint8_t* data, size_t len, uint32_t timeout_ms) override {
        if (data == nullptr || len == 0) {
            return Status::Failure(ErrCode::InvalidArgument);
        }

        HAL_StatusTypeDef r = HAL_UART_Transmit(
            h_, const_cast<uint8_t*>(data),
            static_cast<uint16_t>(len), timeout_ms);

        if (r == HAL_TIMEOUT) {
            return Status::Failure(ErrCode::Timeout);
        }
        if (r != HAL_OK) {
            return Status::Failure(ErrCode::HardwareFault);
        }
        return Status::Success();
    }

    Status Read(uint8_t* data, size_t max_len,
                size_t& out_len, uint32_t timeout_ms) override {
        (void)data;
        (void)max_len;
        (void)timeout_ms;
        out_len = 0;
        return Status::Failure(ErrCode::NotSupported);
    }

private:
    UART_HandleTypeDef* h_;
};

class GpioF411 final : public IGpio {
public:
    GpioF411(GPIO_TypeDef* port, uint16_t pin) : port_(port), pin_(pin) {}

    Status Toggle() override {
        HAL_GPIO_TogglePin(port_, pin_);
        return Status::Success();
    }

private:
    GPIO_TypeDef* port_;
    uint16_t pin_;
};

class DelayF411 final : public IDelay {
public:
    void Ms(uint32_t ms) override {
        HAL_Delay(ms);
    }
};

class StubI2c final : public II2c {
public:
    Status Init(uint32_t) override { return Status::Failure(ErrCode::NotSupported); }
    Status Write(uint8_t, const uint8_t*, size_t, uint32_t) override {
        return Status::Failure(ErrCode::NotSupported);
    }
    Status Read(uint8_t, uint8_t*, size_t, uint32_t) override {
        return Status::Failure(ErrCode::NotSupported);
    }
    Status WriteRead(uint8_t, const uint8_t*, size_t,
                     uint8_t*, size_t, uint32_t) override {
        return Status::Failure(ErrCode::NotSupported);
    }
    Status ReadAsync(uint8_t, uint8_t*, size_t, I2cCallback, void*) override {
        return Status::Failure(ErrCode::NotSupported);
    }
};

class StubCan final : public ICan {
public:
    Status Init(uint32_t, bool) override {
        return Status::Failure(ErrCode::NotSupported);
    }
    Status Send(const CanFrame&, uint32_t) override {
        return Status::Failure(ErrCode::NotSupported);
    }
    bool HasFrame() override { return false; }
    Status Receive(CanFrame&) override {
        return Status::Failure(ErrCode::NotSupported);
    }
    Status RecoverBusOff() override {
        return Status::Failure(ErrCode::NotSupported);
    }
};

UartF411 g_uart(&huart1);
GpioF411 g_led(GPIOC, GPIO_PIN_13);
DelayF411 g_delay;
StubI2c g_i2c;
StubCan g_can;

Board g_board{g_uart, g_led, g_delay, g_i2c, g_can};

} // namespace

Board& GetBoard() {
    return g_board;
}

extern "C" volatile uint32_t g_timer_count = 0;

extern "C" void HAL_TIM_PeriodElapsedCallback(TIM_HandleTypeDef* htim) {
    if (htim->Instance == TIM2) {
        ++g_timer_count;
        (void)GetBoard().led.Toggle();
    }
}
