#pragma once

#include <inttypes.h>
#include <AP_HAL/HAL.h>
#include <AP_HAL/I2CDevice.h>
#include "Semaphores.h"
#include "Scheduler.h"
#include "task.h"
#include "mpfs_hal/mss_hal.h"
#include "drivers/mss/mss_i2c/mss_i2c.h"

namespace BVF {

class I2CDevice : public AP_HAL::I2CDevice {
public:
    I2CDevice(mss_i2c_instance_t* i2c_instance, uint8_t address, uint32_t timeout_ms = 3000);
    virtual ~I2CDevice();

    void set_address(uint8_t address) override;
    void set_retries(uint8_t retries) override;

    bool transfer(const uint8_t *send, uint32_t send_len,
                  uint8_t *recv, uint32_t recv_len) override;

    bool read_registers_multiple(uint8_t first_reg, uint8_t *recv,
                                 uint32_t recv_len, uint8_t times) override;

    bool set_speed(enum AP_HAL::Device::Speed speed) override;
    AP_HAL::Semaphore *get_semaphore() override;
    AP_HAL::Device::PeriodicHandle register_periodic_callback(
        uint32_t period_usec, AP_HAL::Device::PeriodicCb) override;
    bool adjust_periodic_callback(
        AP_HAL::Device::PeriodicHandle h, uint32_t period_usec) override;

private:
    mss_i2c_instance_t* _i2c_instance;
    uint8_t _address;
    uint8_t _retries;
    uint32_t _timeout_ms;
    BVF::Semaphore* _semaphore; // Use your wrapper
};

class I2CDeviceManager : public AP_HAL::I2CDeviceManager {
public:
    I2CDeviceManager();
    AP_HAL::I2CDevice *get_device_ptr(uint8_t bus, uint8_t address,
                                      uint32_t bus_clock=400000,
                                      bool use_smbus = false,
                                      uint32_t timeout_ms=4) override;
};

} // namespace BVF