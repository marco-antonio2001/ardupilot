#pragma once

#if HAL_LINUX_GPIO_BVF_ENABLED

#include "GPIO.h"

#include <gpiod.h>
#include <unordered_map>

#define LINUX_GPIO_NUM_BANKS 5

// GPIO Chip base indexes
#define GPIOCHIP0 0
#define GPIOCHIP1 1
#define GPIOCHIP2 2
#define GPIOCHIP3 3
#define GPIOCHIP4 4

// Named pins from gpiochip2 (user LEDs & buttons)
#define BVF_P8_3     64 + 0   // GPIO2_0
#define BVF_P8_4     64 + 1
#define BVF_P8_5     64 + 2
#define BVF_P8_6     64 + 3
#define BVF_P8_7     64 + 4
#define BVF_P8_8     64 + 5
#define BVF_PAUSE    64 + 6
#define BVF_MODE     64 + 7
#define BVF_P8_11    64 + 8
#define BVF_P8_12    64 + 9
#define BVF_P8_15    64 + 12
#define BVF_P8_16    64 + 13
#define BVF_P8_20    64 + 17
#define BVF_P8_21    64 + 18
#define BVF_P8_22    64 + 19
#define BVF_P8_23    64 + 20
#define BVF_P8_24    64 + 21
#define BVF_P8_25    64 + 22
#define BVF_P8_27    64 + 24
#define BVF_P8_28    64 + 25
#define BVF_P8_29    64 + 26
#define BVF_P8_30    64 + 27

// M.2 and power control lines on gpiochip2
#define BVF_M2_DISABLE1 64 + 28
#define BVF_M2_DISABLE2 64 + 29
#define BVF_VIO_ENABLE  64 + 30
#define BVF_SD_DET      64 + 31

// gpiochip3 (P9 header pins)
#define BVF_P9_12    96 + 0
#define BVF_P9_15    96 + 1
#define BVF_P9_23    96 + 2
#define BVF_P9_25    96 + 3
#define BVF_P9_30    96 + 5
#define BVF_P9_41    96 + 6
#define BVF_P9_13    96 + 7

// gpiochip4 (more P8 pins and SERVO_EN)
#define BVF_P8_31    128 + 0
#define BVF_P8_32    128 + 1
#define BVF_P8_34    128 + 3
#define BVF_SERVO_EN 128 + 5
#define BVF_P8_37    128 + 6
#define BVF_P8_38    128 + 7
#define BVF_P8_39    128 + 8
#define BVF_P8_40    128 + 9
#define BVF_P8_41    128 + 10
#define BVF_P8_42    128 + 11
#define BVF_P8_43    128 + 12
#define BVF_P8_44    128 + 13
#define BVF_P8_45    128 + 14
#define BVF_P8_46    128 + 15

// Common device names
#define BVF_USER_BUTTON (0 + 13)
#define BVF_SD_CARD_CS  (0 + 12)
#define BVF_ADC_IRQ     (32 + 20)
#define BVF_USB_OCN     (32 + 23)

// GPIO access macros
#define GPIO_CHIP_OFFSET(chip, line) ((chip * 32) + line)

namespace Linux {

class GPIO_BVF : public AP_HAL::GPIO {
private:
    struct GPIO {
        volatile uint32_t *base;
        volatile uint32_t *oe;
        volatile uint32_t *in;
        volatile uint32_t *out;
    } gpio_bank[LINUX_GPIO_NUM_BANKS];

    struct gpiod_chip* chips[LINUX_GPIO_NUM_BANKS];
    std::unordered_map<uint8_t, struct gpiod_line*> line_map;

public:
    GPIO_BVF();
    void    init() override;
    void    pinMode(uint8_t pin, uint8_t output) override;
    uint8_t read(uint8_t pin) override;
    void    write(uint8_t pin, uint8_t value) override;
    void    toggle(uint8_t pin) override;

    /* Alternative interface: */
    AP_HAL::DigitalSource* channel(uint16_t n) override;

    /* return true if USB cable is connected */
    bool    usb_connected(void) override;
};

} // namespace Linux


#endif  // HAL_LINUX_GPIO_BVF_ENABLED