#include "main.h"
#include "board.hpp"

extern "C" {
extern UART_HandleTypeDef huart1;
extern I2C_HandleTypeDef hi2c1;
}

namespace {

class UartF103 : public IUart {
public:
    UartF103(UART_HandleTypeDef* h) : h_(h) {}

    Status Init(uint32_t baudrate) override {
        (void)baudrate;
        return Status::Success();
    }

    Status Write(const uint8_t* data, size_t len, uint32_t timeout_ms) override {
        if (data == nullptr || len == 0) {
            return Status::Failure(ErrCode::InvalidArgument);
        }

        HAL_StatusTypeDef r = HAL_UART_Transmit(h_, (uint8_t*)data,
                                                (uint16_t)len, timeout_ms);
        if (r == HAL_TIMEOUT) {
            return Status::Failure(ErrCode::Timeout);
        }
        if (r != HAL_OK) {
            return Status::Failure(ErrCode::HardwareFault);
        }
        return Status::Success();
    }

private:
    UART_HandleTypeDef* h_;
};

class GpioF103 : public IGpio {
public:
    GpioF103(GPIO_TypeDef* port, uint16_t pin) : port_(port), pin_(pin) {}

    Status Toggle() override {
        HAL_GPIO_TogglePin(port_, pin_);
        return Status::Success();
    }

private:
    GPIO_TypeDef* port_;
    uint16_t pin_;
};

class DelayF103 : public IDelay {
public:
    void Ms(uint32_t ms) override {
        HAL_Delay(ms);
    }
};


class I2cF103 : public II2c {
public:
    I2cF103(I2C_HandleTypeDef* h) : h_(h) {}

    Status Init(uint32_t speed_hz) override {
        (void)speed_hz;
        return Status::Success();
    }

    Status Write(uint8_t address, const uint8_t* data, size_t len,
                 uint32_t timeout_ms) override {
        if (data == nullptr || len == 0) {
            return Status::Failure(ErrCode::InvalidArgument);
        }

        HAL_StatusTypeDef r = HAL_I2C_Master_Transmit(
            h_, (uint16_t)(address << 1), (uint8_t*)data,
            (uint16_t)len, timeout_ms);

        return Map(r);
    }

    Status Read(uint8_t address, uint8_t* data, size_t len,
                uint32_t timeout_ms) override {
        if (data == nullptr || len == 0) {
            return Status::Failure(ErrCode::InvalidArgument);
        }

        HAL_StatusTypeDef r = HAL_I2C_Master_Receive(
            h_, (uint16_t)(address << 1), data,
            (uint16_t)len, timeout_ms);

        return Map(r);
    }

    Status WriteRead(uint8_t address, const uint8_t* tx, size_t tx_len,
                     uint8_t* rx, size_t rx_len, uint32_t timeout_ms) override {
        Status s = Write(address, tx, tx_len, timeout_ms);
        if (!s.IsOk()) {
            return s;
        }
        return Read(address, rx, rx_len, timeout_ms);
    }

private:
    static Status Map(HAL_StatusTypeDef r) {
        if (r == HAL_OK) {
            return Status::Success();
        }
        if (r == HAL_TIMEOUT) {
            return Status::Failure(ErrCode::Timeout);
        }
        if (r == HAL_BUSY) {
            return Status::Failure(ErrCode::Busy);
        }
        return Status::Failure(ErrCode::I2cNack);
    }

    I2C_HandleTypeDef* h_;
};

UartF103 g_uart(&huart1);
GpioF103 g_led(GPIOC, GPIO_PIN_13);
DelayF103 g_delay;
I2cF103 g_i2c(&hi2c1);
Board g_board{g_uart, g_led, g_delay, g_i2c};
}

Board& GetBoard() {
    return g_board;
}
