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

#pragma once

#include "Semaphores.h" // Your FreeRTOS semaphore wrapper
#include "task.h"
#include "drivers/mss/mss_gpio/mss_gpio.h"
#include "AP_HAL_BVF.h"
#include <AP_HAL/AP_HAL.h>
#include <AP_HAL/GPIO.h>

class BVF::GPIO : public AP_HAL::GPIO {
public:
    GPIO();
    void    init() override;
    void    pinMode(uint8_t pin, uint8_t output) override;
    uint8_t read(uint8_t pin) override;
    void    write(uint8_t pin, uint8_t value) override;
    void    toggle(uint8_t pin) override;

    AP_HAL::DigitalSource* channel(uint16_t n) override;
    bool    usb_connected(void) override;
    bool map_pin(uint8_t ap_pin, GPIO_TypeDef*& bank, uint8_t& bank_pin) const;

    private:
    BVF::Semaphore _mutex;
    // Helper to map ArduPilot pin to MSS GPIO bank and pin
};

class BVF::DigitalSource : public AP_HAL::DigitalSource {
public:
    DigitalSource(uint8_t pin);
    void    mode(uint8_t output) override;
    uint8_t read() override;
    void    write(uint8_t value) override;
    void    toggle() override;
private:
    uint8_t _pin;
};
