/*
 * This file is free software: you can redistribute it and/or modify it
 * under the terms of the GNU General Public License as published by the
 * Free Software Foundation, either version 3 of the License, or
 * (at your option) any later version.
 *
 * This file is distributed in the hope that it will be useful, but
 * WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.
 * See the GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License along
 * with this program.  If not, see <http://www.gnu.org/licenses/>.
 */
#include "I2CDevice.h"

#include <AP_HAL/AP_HAL.h>
#include <AP_Math/AP_Math.h>
#include <AP_HAL_BVF/Semaphores.h>
#include "Scheduler.h"
#include "I2CDevice.h"

using namespace BVF;


namespace BVF {

I2CDevice::I2CDevice(mss_i2c_instance_t* i2c_instance, uint8_t address, uint32_t timeout_ms)
    : _i2c_instance(i2c_instance), _address(address), _retries(3), _timeout_ms(timeout_ms)
{
    _semaphore = new BVF::Semaphore();
}

I2CDevice::~I2CDevice() {
    if (_semaphore) {
        delete _semaphore;
        _semaphore = nullptr;
    }
}

void I2CDevice::set_address(uint8_t address) {
    _address = address;
}

void I2CDevice::set_retries(uint8_t retries) {
    _retries = retries;
}

bool I2CDevice::transfer(const uint8_t *send, uint32_t send_len,
                         uint8_t *recv, uint32_t recv_len)
{
    if (_semaphore == nullptr) {
        return false;
    }
    bool result = false;
    if (_semaphore->take(_timeout_ms)) {
        mss_i2c_status_t status = MSS_I2C_FAILED;
        for (uint8_t attempt = 0; attempt < _retries; attempt++) {
            if (send_len > 0 && recv_len == 0) {
                MSS_I2C_write(_i2c_instance, _address, send, send_len, MSS_I2C_RELEASE_BUS);
                status = MSS_I2C_wait_complete(_i2c_instance, _timeout_ms);
            } else if (send_len == 0 && recv_len > 0) {
                MSS_I2C_read(_i2c_instance, _address, recv, recv_len, MSS_I2C_RELEASE_BUS);
                status = MSS_I2C_wait_complete(_i2c_instance, _timeout_ms);
            } else if (send_len > 0 && recv_len > 0) {
                MSS_I2C_write_read(_i2c_instance, _address, send, send_len, recv, recv_len, MSS_I2C_RELEASE_BUS);
                status = MSS_I2C_wait_complete(_i2c_instance, _timeout_ms);
            }
            if (status == MSS_I2C_SUCCESS) {
                result = true;
                break;
            }
            // Optionally add a small delay between retries
            vTaskDelay(pdMS_TO_TICKS(1));
        }
        _semaphore->give();
    }
    return result;
}

bool I2CDevice::read_registers_multiple(uint8_t first_reg, uint8_t *recv,
                                        uint32_t recv_len, uint8_t times)
{
    bool result = true;
    for (uint8_t i = 0; i < times; i++) {
        if (!transfer(&first_reg, 1, recv + i * recv_len, recv_len)) {
            result = false;
            break;
        }
    }
    return result;
}

bool I2CDevice::set_speed(enum AP_HAL::Device::Speed speed) {
    // Map AP_HAL speed to MSS_I2C_PCLK_DIV_xxx if needed
    return true;
}

AP_HAL::Semaphore *I2CDevice::get_semaphore() {
    return _semaphore;
}

AP_HAL::Device::PeriodicHandle I2CDevice::register_periodic_callback(
    uint32_t period_usec, AP_HAL::Device::PeriodicCb)
{
    // You can use FreeRTOS timers or tasks for periodic callbacks.
    // Stub implementation:
    return nullptr;
}

bool I2CDevice::adjust_periodic_callback(
    AP_HAL::Device::PeriodicHandle h, uint32_t period_usec)
{
    // Stub implementation
    return true;
}

// I2CDeviceManager implementation

I2CDeviceManager::I2CDeviceManager() { }

AP_HAL::I2CDevice *I2CDeviceManager::get_device_ptr(uint8_t bus, uint8_t address,
                                                    uint32_t bus_clock,
                                                    bool use_smbus,
                                                    uint32_t timeout_ms)
{
    mss_i2c_instance_t* i2c_instance = nullptr;
    switch (bus) {
        case 0: i2c_instance = &g_mss_i2c0_lo; break;
        case 1: i2c_instance = &g_mss_i2c1_lo; break;
        default: return nullptr;
    }
    return new I2CDevice(i2c_instance, address, timeout_ms);
}

} // namespace PolarFire