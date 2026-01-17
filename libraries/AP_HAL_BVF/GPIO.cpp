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
 * Code by Bayu Laksono
 */

#include "AP_HAL_BVF.h"
#include "GPIO.h"

using namespace BVF;

// Example mapping: you should adapt this to your board's pinout
// For simplicity, assume ArduPilot pin numbers 0-31 map to GPIO2_LO, 0-31
bool GPIO::map_pin(uint8_t ap_pin, GPIO_TypeDef*& bank, uint8_t& bank_pin) const
{
    if (ap_pin < 32) {
        bank = GPIO2_LO;
        bank_pin = ap_pin;
        return true;
    }
    // Add more mappings for GPIO0_LO, GPIO1_LO if needed
    return false;
}

GPIO::GPIO() : _mutex() {}

void GPIO::init()
{
    
    // Initialize all banks you plan to use

    (void)mss_config_clk_rst(MSS_PERIPH_GPIO0, (uint8_t) MPFS_HAL_FIRST_HART, PERIPHERAL_ON);
    (void)mss_config_clk_rst(MSS_PERIPH_GPIO1, (uint8_t) MPFS_HAL_FIRST_HART, PERIPHERAL_ON);
    (void)mss_config_clk_rst(MSS_PERIPH_GPIO2, (uint8_t) MPFS_HAL_FIRST_HART, PERIPHERAL_ON);
    (void)mss_config_clk_rst(MSS_PERIPH_CFM, (uint8_t) MPFS_HAL_FIRST_HART, PERIPHERAL_ON);

    SYSREG->GPIO_INTERRUPT_FAB_CR = 0xFFFFFFFFUL;

    PLIC_SetPriority_Threshold(0);

    // for (uint32_t int_num = 0u; int_num <= GPIO2_NON_DIRECT_PLIC; int_num++)
    // {
    //     PLIC_SetPriority(GPIO0_BIT0_or_GPIO2_BIT0_PLIC_0 + int_num, 2u);
    // }

    MSS_GPIO_init(GPIO2_LO);
    for (uint16_t cnt = 16u; cnt< 20u; cnt++)
    {
        MSS_GPIO_config(GPIO2_LO,
                        (mss_gpio_id_t) cnt,
                        MSS_GPIO_OUTPUT_MODE);
    }

    MSS_GPIO_config(GPIO2_LO, MSS_GPIO_26, MSS_GPIO_OUTPUT_MODE);
    MSS_GPIO_config(GPIO2_LO, MSS_GPIO_27, MSS_GPIO_OUTPUT_MODE);
    MSS_GPIO_config(GPIO2_LO, MSS_GPIO_28, MSS_GPIO_OUTPUT_MODE);

    MSS_GPIO_config(GPIO2_LO,
                    MSS_GPIO_30,
                    MSS_GPIO_INPUT_MODE | MSS_GPIO_IRQ_LEVEL_HIGH);

    MSS_GPIO_config(GPIO2_LO,
                    MSS_GPIO_31,
                    MSS_GPIO_INPUT_MODE | MSS_GPIO_IRQ_LEVEL_HIGH);

    MSS_GPIO_set_outputs(GPIO2_LO, 0u);

    MSS_GPIO_enable_irq(GPIO2_LO, MSS_GPIO_30);
    MSS_GPIO_enable_irq(GPIO2_LO, MSS_GPIO_31);
    PLIC_SetPriority(FABRIC_F2H_0_PLIC, 2);
    PLIC_EnableIRQ(FABRIC_F2H_0_PLIC);
    // Optionally: MSS_GPIO_init(GPIO0_LO); MSS_GPIO_init(GPIO1_LO);
}

void GPIO::pinMode(uint8_t pin, uint8_t output)
{
    GPIO_TypeDef* bank;
    uint8_t bank_pin;
    if (!map_pin(pin, bank, bank_pin)) return;

    _mutex.take_blocking();
    if (output) {
        MSS_GPIO_config(bank, (mss_gpio_id_t) bank_pin, MSS_GPIO_OUTPUT_MODE);
    } else {
        MSS_GPIO_config(bank, (mss_gpio_id_t) bank_pin, MSS_GPIO_INPUT_MODE);
    }
    _mutex.give();
}

uint8_t GPIO::read(uint8_t pin)
{
    GPIO_TypeDef* bank;
    uint8_t bank_pin;
    if (!map_pin(pin, bank, bank_pin)) return 0;

    _mutex.take_blocking();
    uint8_t val = MSS_GPIO_get_inputs(bank);
    val = (val >> pin) & 0x1;
    _mutex.give();
    return val;
}

void GPIO::write(uint8_t pin, uint8_t value)
{
    GPIO_TypeDef* bank;
    uint8_t bank_pin;
    if (!map_pin(pin, bank, bank_pin)) return;

    _mutex.take_blocking();
    MSS_GPIO_set_output(bank, (mss_gpio_id_t)bank_pin, value ? 1 : 0);
    _mutex.give();
}

void GPIO::toggle(uint8_t pin)
{
    GPIO_TypeDef* bank;
    uint8_t bank_pin;
    if (!map_pin(pin, bank, bank_pin)) return;

    _mutex.take_blocking();
    uint8_t val = MSS_GPIO_get_inputs(bank);
    val = (val >> bank_pin) & 0x1;
    MSS_GPIO_set_output(bank, (mss_gpio_id_t)bank_pin, val ? 0 : 1);
    _mutex.give();
}

AP_HAL::DigitalSource* GPIO::channel(uint16_t n)
{
    // Only allow valid pins
    GPIO_TypeDef* bank;
    uint8_t bank_pin;
    if (!map_pin(n, bank, bank_pin)) return nullptr;
    return NEW_NOTHROW DigitalSource(n);
}

bool GPIO::usb_connected(void)
{
    // Not supported on PolarFire
    return false;
}

// --- DigitalSource Implementation ---

DigitalSource::DigitalSource(uint8_t pin) : _pin(pin) {}

void DigitalSource::mode(uint8_t output)
{
    GPIO_TypeDef* bank;
    uint8_t bank_pin;
    GPIO gpio;
    if (!gpio.map_pin(_pin, bank, bank_pin)) return;

    if (output) {
        MSS_GPIO_config(bank, (mss_gpio_id_t)bank_pin, MSS_GPIO_OUTPUT_MODE);
    } else {
        MSS_GPIO_config(bank, (mss_gpio_id_t)bank_pin, MSS_GPIO_INPUT_MODE);
    }
}

uint8_t DigitalSource::read()
{
    GPIO_TypeDef* bank;
    uint8_t bank_pin;
    GPIO gpio;
    if (!gpio.map_pin(_pin, bank, bank_pin)) return 0;
    return MSS_GPIO_get_inputs(bank);
}

void DigitalSource::write(uint8_t value)
{
    GPIO_TypeDef* bank;
    uint8_t bank_pin;
    GPIO gpio;
    if (!gpio.map_pin(_pin, bank, bank_pin)) return;
    MSS_GPIO_set_output(bank, (mss_gpio_id_t)bank_pin, value ? 1 : 0);
}

void DigitalSource::toggle()
{
    GPIO_TypeDef* bank;
    uint8_t bank_pin;
    GPIO gpio;
    if (!gpio.map_pin(_pin, bank, bank_pin)) return;
    uint32_t val = MSS_GPIO_get_inputs(bank);
    MSS_GPIO_set_outputs(bank, !val);
}