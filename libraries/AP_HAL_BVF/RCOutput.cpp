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
 *
 * Code by Charles "Silvanosky" Villard, David "Buzz" Bussenschutt,
 * Andrey "ARg" Romanov, and Thomas "tpw_rules" Watson
 *
 */

#include "RCOutput.h"

#include <AP_Common/AP_Common.h>
#include <AP_HAL/AP_HAL.h>
#include <AP_Math/AP_Math.h>
#include <AP_BoardConfig/AP_BoardConfig.h>

// #include "driver/rtc_io.h"


#include <stdio.h>

// #include "esp_log.h"

#define TAG "RCOut"

extern const AP_HAL::HAL& hal;

using namespace BVF;

// //look at this here
// #ifdef HAL_BVF_RCOUT

// gpio_num_t outputs_pins[] = HAL_BVF_RCOUT;

// //If the RTC source is not required, then GPIO32/Pin12/32K_XP and GPIO33/Pin13/32K_XN can be used as digital GPIOs.

// #else
// gpio_num_t outputs_pins[] = {};

// #endif

#define SERVO_DEFAULT_FREQ_HZ 50 // the rest of ArduPilot assumes this!


void RCOutput::init()
{
    // NOTE: On baremetal you must ensure the peripheral / bus is enabled
    // and the address range SERVO_CTRL_BASE is visible
    // (enable clock, de-assert reset, configure AXI/MMU as needed).
    // This driver assumes that has already been done before calling init().

    // Map direct pointer to peripheral base
    servo_regs = reinterpret_cast<volatile uint32_t *>(SERVO_CTRL_BASE);

    // Initialize internal state
    memset(pending, 0, sizeof(pending));
    pending_mask = 0;
    corked = false;

    // Initialize hardware registers to mid-position (convert to delta if hw expects)
    // The original Linux driver stored delta = period - SERVO_MIN_US in register.
    // Keep same behaviour here (so the FPGA logic can remain identical).
    for (uint8_t ch = 0; ch < SERVO_CHAN_COUNT; ++ch) {
        // store delta (1500 - SERVO_MIN_US)
        uint16_t delta = static_cast<uint16_t>(1500u - SERVO_MIN_US);
        // mmio_write32(SERVO_CHAN_REG(ch), static_cast<uint32_t>(delta));
        SERVO_CHAN_REG(ch) = static_cast<uint32_t>(delta);
    }
}


void RCOutput::set_freq(uint32_t chmask, uint16_t freq_hz)
{
    // hardware fixed at 50Hz in original design -> do nothing
}

void RCOutput::set_default_rate(uint16_t freq_hz)
{
    if (!_initialized) {
        return;
    }
}

uint16_t RCOutput::get_freq(uint8_t chan)
{
    return 50;
}

void RCOutput::enable_ch(uint8_t chan)
{
    // assume always enabled in this design
}

void RCOutput::disable_ch(uint8_t chan)
{
    // not supported/required
}

void RCOutput::write(uint8_t ch, uint16_t period_us)
{
    if (ch >= SERVO_CHAN_COUNT) return;

    // clamp to allowed limits
    if (period_us < SERVO_MIN_US) period_us = SERVO_MIN_US;
    if (period_us > SERVO_MAX_US) period_us = SERVO_MAX_US;

    uint16_t delta = static_cast<uint16_t>(period_us - SERVO_MIN_US);

    if (corked) {
        pending[ch] = delta;
        pending_mask |= (1u << ch);
    } else {
        // mmio_write32(SERVO_CHAN_REG(ch), static_cast<uint32_t>(delta));
        SERVO_CHAN_REG(ch) = static_cast<uint32_t>(delta);
    }
}

uint16_t RCOutput::read(uint8_t ch)
{
    if (ch >= SERVO_CHAN_COUNT) return 0;
    uint32_t reg = SERVO_CHAN_REG(ch);
    // returned register is delta; convert back to absolute microseconds
    return static_cast<uint16_t>(SERVO_MIN_US + (reg & 0xffffu));
}

void RCOutput::read(uint16_t *period_us, uint8_t len)
{
    if (len > SERVO_CHAN_COUNT) len = SERVO_CHAN_COUNT;
    for (uint8_t i = 0; i < len; ++i) {
        uint32_t reg = SERVO_CHAN_REG(i);
        period_us[i] = static_cast<uint16_t>(SERVO_MIN_US + (reg & 0xffffu));
    }
}

void RCOutput::cork()
{
    corked = true;
}

void RCOutput::push()
{
    if (!corked) return;
    corked = false;

    for (uint8_t ch = 0; ch < SERVO_CHAN_COUNT; ++ch) {
        if (pending_mask & (1u << ch)) {
            // mmio_write32(SERVO_CHAN_REG(ch), static_cast<uint32_t>(pending[ch]));
            SERVO_CHAN_REG(ch) = static_cast<uint32_t>(pending[ch]);
        }
    }
    pending_mask = 0;
}

void RCOutput::timer_tick(void)
{
    //safety_update();
}

/*
  get safety switch state for Util.cpp
 */
AP_HAL::Util::safety_state RCOutput::_safety_switch_state(void)
{
    if (!hal.util->was_watchdog_reset()) {
        hal.util->persistent_data.safety_state = safety_state;
    }
    return safety_state;
}

/*
  force the safety switch on, disabling PWM output from the IO board
*/
bool RCOutput::force_safety_on(void)
{
    safety_state = AP_HAL::Util::SAFETY_DISARMED;
    return true;
}

/*
  force the safety switch off, enabling PWM output from the IO board
*/
void RCOutput::force_safety_off(void)
{
    safety_state = AP_HAL::Util::SAFETY_ARMED;
}

/*
  set PWM to send to a set of channels when the safety switch is
  in the safe state
*/
void RCOutput::set_safety_pwm(uint32_t chmask, uint16_t period_us)
{
    for (uint8_t i=0; i<ARRAY_SIZE(safe_pwm); i++) {
        if (chmask & (1U<<i)) {
            safe_pwm[i] = period_us;
        }
    }
}

/*
  update safety state
 */
// void RCOutput::safety_update(void)
// {
//     uint32_t now = AP_HAL::millis();
//     if (now - safety_update_ms < 100) {
//         // update safety at 10Hz
//         return;
//     }
//     safety_update_ms = now;

//     AP_BoardConfig *boardconfig = AP_BoardConfig::get_singleton();

//     if (boardconfig) {
//         // remember mask of channels to allow with safety on
//         safety_mask = boardconfig->get_safety_mask();
//     }

// #ifdef HAL_GPIO_PIN_SAFETY_IN
//     gpio_set_direction((gpio_num_t)HAL_GPIO_PIN_SAFETY_IN, GPIO_MODE_INPUT);
//     gpio_set_pull_mode((gpio_num_t)HAL_GPIO_PIN_SAFETY_IN, GPIO_PULLDOWN_ONLY);
//     bool safety_pressed = gpio_get_level((gpio_num_t)HAL_GPIO_PIN_SAFETY_IN);
//     if (safety_pressed) {
//         AP_BoardConfig *brdconfig = AP_BoardConfig::get_singleton();
//         if (safety_press_count < UINT8_MAX) {
//             safety_press_count++;
//         }
//         if (brdconfig && brdconfig->safety_button_handle_pressed(safety_press_count)) {
//             if (safety_state ==AP_HAL::Util::SAFETY_ARMED) {
//                 safety_state = AP_HAL::Util::SAFETY_DISARMED;
//             } else {
//                 safety_state = AP_HAL::Util::SAFETY_ARMED;
//             }
//         }
//     } else {
//         safety_press_count = 0;
//     }
// #endif

// #ifdef HAL_GPIO_PIN_LED_SAFETY
//     led_counter = (led_counter+1) % 16;
//     const uint16_t led_pattern = safety_state==AP_HAL::Util::SAFETY_DISARMED?0x5500:0xFFFF;
//     gpio_set_level((gpio_num_t)HAL_GPIO_PIN_LED_SAFETY, (led_pattern & (1U << led_counter))?0:1);
// #endif
// }

/*
  set PWM to send to a set of channels if the FMU firmware dies
*/
void RCOutput::set_failsafe_pwm(uint32_t chmask, uint16_t period_us)
{
    //RIP (not the pointer)
}
