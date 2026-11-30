#include "mpu6050.hpp"

extern "C" {
volatile int g_imu_raw_ax = 0;
volatile int g_imu_raw_ay = 0;
volatile int g_imu_raw_az = 0;
volatile int g_imu_pwr = -1;
}

namespace {

constexpr uint8_t kWhoAmI     = 0x75;
constexpr uint8_t kPwrMgmt1   = 0x6B;
constexpr uint8_t kAccelCfg   = 0x1C;
constexpr uint8_t kGyroCfg    = 0x1B;
constexpr uint8_t kAccelXoutH = 0x3B;

int16_t ToInt16(uint8_t high, uint8_t low) {
    return (int16_t)(((uint16_t)high << 8) | low);
}

}

Status Mpu6050::WriteReg(uint8_t reg, uint8_t value) {
    uint8_t buf[2] = {reg, value};
    return bus_.Write(address_, buf, 2, 100);
}

Status Mpu6050::ReadReg(uint8_t reg, uint8_t& value) {
    Status s = bus_.Write(address_, &reg, 1, 100);
    if (!s.IsOk()) {
        return s;
    }
    return bus_.Read(address_, &value, 1, 100);
}

Status Mpu6050::Init() {
    uint8_t id = 0;

    Status s = ReadReg(kWhoAmI, id);
    if (!s.IsOk()) {
        return s;
    }
    if (id != 0x68) {
        return Status::Failure(ErrCode::DeviceNotFound);
    }

    s = WriteReg(kPwrMgmt1, 0x00);
    if (!s.IsOk()) {
        return s;
    }

    s = WriteReg(kAccelCfg, 0x00);
    if (!s.IsOk()) {
        return s;
    }

    s = WriteReg(kGyroCfg, 0x00);
    if (!s.IsOk()) {
        return s;
    }

    uint8_t pwr = 0;
    if (ReadReg(kPwrMgmt1, pwr).IsOk()) {
        g_imu_pwr = pwr;
    }

    data_.valid = false;
    return Status::Success();
}

Status Mpu6050::Update() {
    uint8_t reg = kAccelXoutH;
    uint8_t raw[14]{};

    Status s = bus_.Write(address_, &reg, 1, 100);
    if (!s.IsOk()) {
        data_.valid = false;
        return s;
    }

    s = bus_.Read(address_, raw, sizeof(raw), 100);
    if (!s.IsOk()) {
        data_.valid = false;
        return s;
    }

    g_imu_raw_ax = ToInt16(raw[0], raw[1]);
    g_imu_raw_ay = ToInt16(raw[2], raw[3]);
    g_imu_raw_az = ToInt16(raw[4], raw[5]);

    data_.ax = g_imu_raw_ax / 16384.0f * 9.80665f;
    data_.ay = g_imu_raw_ay / 16384.0f * 9.80665f;
    data_.az = g_imu_raw_az / 16384.0f * 9.80665f;

    data_.gx = ToInt16(raw[8],  raw[9])  / 131.0f * 0.0174532925f;
    data_.gy = ToInt16(raw[10], raw[11]) / 131.0f * 0.0174532925f;
    data_.gz = ToInt16(raw[12], raw[13]) / 131.0f * 0.0174532925f;

    data_.valid = true;
    return Status::Success();
}

Status Mpu6050::SelfTest() {
    uint8_t id = 0;

    Status s = ReadReg(kWhoAmI, id);
    if (!s.IsOk()) {
        return s;
    }
    if (id != 0x68) {
        return Status::Failure(ErrCode::DeviceNotFound);
    }
    return Status::Success();
}