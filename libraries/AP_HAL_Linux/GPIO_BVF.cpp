#include <AP_HAL/AP_HAL.h>
#include "GPIO.h"

#if HAL_LINUX_GPIO_BVF_ENABLED

#include "GPIO_BVF.h"

#include <gpiod.h>
#include <stdio.h>
#include <stdlib.h>
#include <unordered_map>

#define LOW  0
#define HIGH 1

using namespace Linux;

GPIO_BVF::GPIO_BVF() {}

void GPIO_BVF::init() {
    for (int i = 0; i < LINUX_GPIO_NUM_BANKS; ++i) {
        char path[32];
        snprintf(path, sizeof(path), "/dev/gpiochip%d", i);
        chips[i] = gpiod_chip_open(path);
        if (!chips[i]) {
            fprintf(stderr, "Failed to open %s\n", path);
            exit(1);
        }
    }
}

void GPIO_BVF::pinMode(uint8_t pin, uint8_t direction) {
    uint8_t chip_index = pin / 32;
    uint8_t line_offset = pin % 32;

    if (chip_index >= LINUX_GPIO_NUM_BANKS) return;

    struct gpiod_line* line = gpiod_chip_get_line(chips[chip_index], line_offset);
    if (!line) {
        fprintf(stderr, "Failed to get line %u on chip %u\n", line_offset, chip_index);
        return;
    }

    int ret;
    if (direction == HAL_GPIO_INPUT) {
        ret = gpiod_line_request_input(line, "gpio_input");
    } else {
        ret = gpiod_line_request_output(line, "gpio_output", 0);
    }

    if (ret < 0) {
        fprintf(stderr, "Failed to request line %u direction %s\n",
                line_offset, direction == HAL_GPIO_INPUT ? "input" : "output");
        return;
    }

    line_map[pin] = line;
}

uint8_t GPIO_BVF::read(uint8_t pin) {
    auto it = line_map.find(pin);
    if (it == line_map.end()) return LOW;

    int val = gpiod_line_get_value(it->second);
    return (val > 0) ? HIGH : LOW;
}

void GPIO_BVF::write(uint8_t pin, uint8_t value) {
    auto it = line_map.find(pin);
    if (it == line_map.end()) return;

    gpiod_line_set_value(it->second, value ? 1 : 0);
}

void GPIO_BVF::toggle(uint8_t pin) {
    auto it = line_map.find(pin);
    if (it == line_map.end()) return;

    int val = gpiod_line_get_value(it->second);
    gpiod_line_set_value(it->second, val ? 0 : 1);
}

AP_HAL::DigitalSource* GPIO_BVF::channel(uint16_t n) {
    return NEW_NOTHROW DigitalSource(n);
}

bool GPIO_BVF::usb_connected(void) {
    // Replace with actual detection logic if possible
    return false;
}

#endif // HAL_LINUX_GPIO_BVF_ENABLED
