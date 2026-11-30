#include "main.h"
#include "board.hpp"

extern "C" {
extern UART_HandleTypeDef huart1;
extern I2C_HandleTypeDef hi2c1;
extern CAN_HandleTypeDef hcan;
}

namespace {

class UartF103 final : public IUart {
public:
    explicit UartF103(UART_HandleTypeDef* h) : h_(h) {
        instance_ = this;
    }

    Status Init(uint32_t baudrate) override {
        (void)baudrate;

        if (HAL_UART_Receive_IT(h_, &byte_, 1) != HAL_OK) {
            return Status::Failure(ErrCode::HardwareFault);
        }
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
        if (data == nullptr || max_len == 0) {
            return Status::Failure(ErrCode::InvalidArgument);
        }

        out_len = 0;
        const uint32_t start = HAL_GetTick();

        while (out_len < max_len) {
            if (tail_ != head_) {
                data[out_len++] = rx_[tail_ & 0x7FU];
                ++tail_;
                continue;
            }

            if ((HAL_GetTick() - start) >= timeout_ms) {
                break;
            }
        }

        if (out_len == 0) {
            return Status::Failure(ErrCode::Timeout);
        }
        return Status::Success();
    }

    static UartF103* FromHandle(UART_HandleTypeDef* h) {
        return (instance_ != nullptr && instance_->h_ == h) ? instance_ : nullptr;
    }

    void OnRxCplt() {
        const uint16_t next = static_cast<uint16_t>(head_ + 1U);

        if (static_cast<uint16_t>(next - tail_) > 127U) {
            ++tail_;
        }

        rx_[head_ & 0x7FU] = byte_;
        head_ = next;

        (void)HAL_UART_Receive_IT(h_, &byte_, 1);
    }

private:
    UART_HandleTypeDef* h_;
    uint8_t rx_[128]{};
    volatile uint16_t head_{0};
    volatile uint16_t tail_{0};
    uint8_t byte_{0};

    static UartF103* instance_;
};

UartF103* UartF103::instance_ = nullptr;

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
    I2cF103(I2C_HandleTypeDef* h) : h_(h) {
        instance_ = this;
    }

    Status Init(uint32_t speed_hz) override {
        (void)speed_hz;

        // 先用阻塞 I2C 读 MPU6050，避免中断和阻塞读互相干扰。
        // I2C 中断读功能保留在 ReadAsync 里，等 MPU6050 数据正常后再单独打开。
        HAL_NVIC_DisableIRQ(I2C1_EV_IRQn);
        HAL_NVIC_DisableIRQ(I2C1_ER_IRQn);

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

    Status ReadAsync(uint8_t address, uint8_t* data, size_t len,
                     I2cCallback cb, void* ctx) override {
        if (data == nullptr || len == 0) {
            return Status::Failure(ErrCode::InvalidArgument);
        }

        cb_ = cb;
        ctx_ = ctx;

        if (HAL_I2C_Master_Receive_IT(
                h_, static_cast<uint16_t>(address << 1U),
                data, static_cast<uint16_t>(len)) != HAL_OK) {
            cb_ = nullptr;
            ctx_ = nullptr;
            return Status::Failure(ErrCode::Busy);
        }

        return Status::Success();
    }

    static I2cF103* FromHandle(I2C_HandleTypeDef* h) {
        return (instance_ != nullptr && instance_->h_ == h) ? instance_ : nullptr;
    }

    void OnRxCplt() {
        auto cb = cb_;
        auto ctx = ctx_;
        cb_ = nullptr;
        ctx_ = nullptr;

        if (cb != nullptr) {
            cb(ctx, Status::Success());
        }
    }

    void OnError() {
        auto cb = cb_;
        auto ctx = ctx_;
        cb_ = nullptr;
        ctx_ = nullptr;

        if (cb != nullptr) {
            cb(ctx, Status::Failure(ErrCode::I2cNack));
        }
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
    I2cCallback cb_{nullptr};
    void* ctx_{nullptr};

    static I2cF103* instance_;
};

I2cF103* I2cF103::instance_ = nullptr;

class CanF103 : public ICan {
public:
    CanF103(CAN_HandleTypeDef* h) : h_(h) {
        instance_ = this;
    }

    Status Init(uint32_t bitrate, bool loopback) override {
        (void)bitrate;

        (void)HAL_CAN_Stop(h_);
        h_->Init.Mode = loopback ? CAN_MODE_LOOPBACK : CAN_MODE_NORMAL;
        if (HAL_CAN_Init(h_) != HAL_OK) {
            return Status::Failure(ErrCode::HardwareFault);
        }
        return Start();
    }

    Status Send(const CanFrame& frame, uint32_t timeout_ms) override {
        if (frame.dlc > 8 || frame.id > 0x7FF) {
            return Status::Failure(ErrCode::InvalidArgument);
        }

        const uint32_t start = HAL_GetTick();
        uint32_t spins = 0;
        while (HAL_CAN_GetTxMailboxesFreeLevel(h_) == 0) {
            if ((HAL_GetTick() - start) >= timeout_ms ||
                ++spins > 1000000U) {
                return Status::Failure(ErrCode::Timeout);
            }
        }

        CAN_TxHeaderTypeDef tx{};
        tx.StdId = frame.id;
        tx.ExtId = 0;
        tx.IDE = CAN_ID_STD;
        tx.RTR = CAN_RTR_DATA;
        tx.DLC = frame.dlc;
        tx.TransmitGlobalTime = DISABLE;

        uint32_t mailbox = 0;
        if (HAL_CAN_AddTxMessage(h_, &tx,
                                 (uint8_t*)frame.data.data(),
                                 &mailbox) != HAL_OK) {
            return Status::Failure(ErrCode::HardwareFault);
        }
        return Status::Success();
    }

    bool HasFrame() override {
        OnRxPending();          // 即使没开中断，也主动把 FIFO 里的帧搬进环形缓冲
        return head_ != tail_;
    }

    Status Receive(CanFrame& frame) override {
        if (head_ == tail_) {
            return Status::Failure(ErrCode::Timeout);
        }
        frame = buf_[tail_];
        tail_ = (uint8_t)((tail_ + 1) % kBufSize);
        return Status::Success();
    }

    Status RecoverBusOff() override {
        (void)HAL_CAN_Stop(h_);
        if (HAL_CAN_Init(h_) != HAL_OK) {
            return Status::Failure(ErrCode::HardwareFault);
        }
        return Start();
    }

    static CanF103* FromHandle(CAN_HandleTypeDef* h) {
        return (instance_ != nullptr && instance_->h_ == h) ? instance_ : nullptr;
    }

    void OnRxPending() {
        while (HAL_CAN_GetRxFifoFillLevel(h_, CAN_RX_FIFO0) > 0) {
            CAN_RxHeaderTypeDef rx{};
            uint8_t data[8]{};

            if (HAL_CAN_GetRxMessage(h_, CAN_RX_FIFO0, &rx, data) != HAL_OK) {
                return;
            }

            CanFrame frame{};
            frame.id = rx.StdId;
            frame.dlc = (uint8_t)rx.DLC;
            for (uint8_t i = 0; i < frame.dlc && i < 8; ++i) {
                frame.data[i] = data[i];
            }

            uint8_t next = (uint8_t)((head_ + 1) % kBufSize);
            if (next != tail_) {          // 满了就丢新帧，别覆盖正在读的
                buf_[head_] = frame;
                head_ = next;
            }
        }
    }

private:
    Status Start() {
        CAN_FilterTypeDef filter{};
        filter.FilterBank = 0;
        filter.FilterMode = CAN_FILTERMODE_IDMASK;
        filter.FilterScale = CAN_FILTERSCALE_32BIT;
        filter.FilterIdHigh = 0;
        filter.FilterIdLow = 0;
        filter.FilterMaskIdHigh = 0;
        filter.FilterMaskIdLow = 0;
        filter.FilterFIFOAssignment = CAN_RX_FIFO0;
        filter.FilterActivation = ENABLE;

        if (HAL_CAN_ConfigFilter(h_, &filter) != HAL_OK) {
            return Status::Failure(ErrCode::HardwareFault);
        }
        if (HAL_CAN_Start(h_) != HAL_OK) {
            return Status::Failure(ErrCode::HardwareFault);
        }
        if (HAL_CAN_ActivateNotification(
                h_, CAN_IT_RX_FIFO0_MSG_PENDING) != HAL_OK) {
            return Status::Failure(ErrCode::HardwareFault);
        }
        return Status::Success();
    }

    static constexpr uint8_t kBufSize = 8;
    static CanF103* instance_;

    CAN_HandleTypeDef* h_;
    CanFrame buf_[kBufSize];
    volatile uint8_t head_{0};
    volatile uint8_t tail_{0};
};

CanF103* CanF103::instance_ = nullptr;

UartF103 g_uart(&huart1);
GpioF103 g_led(GPIOC, GPIO_PIN_13);
DelayF103 g_delay;
I2cF103 g_i2c(&hi2c1);
CanF103 g_can(&hcan);
Board g_board{g_uart, g_led, g_delay, g_i2c,g_can};
}

Board& GetBoard() {
    return g_board;
}

extern "C" void HAL_UART_RxCpltCallback(UART_HandleTypeDef* h) {
    if (auto* u = UartF103::FromHandle(h)) {
        u->OnRxCplt();
    }
}

extern "C" void I2C1_EV_IRQHandler(void) {
    HAL_I2C_EV_IRQHandler(&hi2c1);
}

extern "C" void I2C1_ER_IRQHandler(void) {
    HAL_I2C_ER_IRQHandler(&hi2c1);
}

extern "C" void HAL_I2C_MasterRxCpltCallback(I2C_HandleTypeDef* h) {
    if (auto* i = I2cF103::FromHandle(h)) {
        i->OnRxCplt();
    }
}

extern "C" void HAL_I2C_ErrorCallback(I2C_HandleTypeDef* h) {
    if (auto* i = I2cF103::FromHandle(h)) {
        i->OnError();
    }
}

extern "C" void HAL_CAN_RxFifo0MsgPendingCallback(CAN_HandleTypeDef* h) {
    if (auto* c = CanF103::FromHandle(h)) {
        c->OnRxPending();
    }
}
