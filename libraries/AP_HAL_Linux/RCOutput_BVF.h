

// #pragma once

// #include "AP_HAL_Linux.h"
// #include <cstdint>

// #define SERVO_CHAN_COUNT   16
// #define SERVO_CTRL_BASE    0x41000000
// #define SERVO_CTRL_STRIDE  0x8

// namespace Linux {

// class RCOutput_BVF : public AP_HAL::RCOutput {
// public:
//     void init() override;
//     void set_freq(uint32_t chmask, uint16_t freq_hz) override;
//     uint16_t get_freq(uint8_t ch) override;
//     void enable_ch(uint8_t ch) override;
//     void disable_ch(uint8_t ch) override;
//     void write(uint8_t ch, uint16_t period_us) override;
//     uint16_t read(uint8_t ch) override;
//     void read(uint16_t* period_us, uint8_t len) override;
//     void cork(void) override;
//     void push(void) override;

// private:
//     int uio_fd = -1;
//     void *mmio = nullptr;

//     // pointer to mapped servo registers
//     volatile uint32_t *servo_regs = nullptr;

//     uint16_t pending[SERVO_CHAN_COUNT];
//     uint32_t pending_mask = 0;
//     bool corked = false;
// };

// #define SERVO_CHAN_REG(ch) (&servo_regs[ch])

// } // namespace Linux


#pragma once

#include "AP_HAL_Linux.h"
#include <cstdint>

#define SERVO_CHAN_COUNT   4        // Only 4 servos for now
#define SERVO_CTRL_BASE    0x41000000
#define SERVO_CTRL_STRIDE  0x8
#define SERVO_MIN_US       900
#define SERVO_MAX_US       2100

namespace Linux {

class RCOutput_BVF : public AP_HAL::RCOutput {
public:
    void init() override;
    void set_freq(uint32_t chmask, uint16_t freq_hz) override;
    uint16_t get_freq(uint8_t ch) override;
    void enable_ch(uint8_t ch) override;
    void disable_ch(uint8_t ch) override;
    void write(uint8_t ch, uint16_t period_us) override;
    uint16_t read(uint8_t ch) override;
    void read(uint16_t* period_us, uint8_t len) override;
    void cork(void) override;
    void push(void) override;

private:
    void *mmio = nullptr;                     // base pointer to mapped memory
    volatile uint32_t *servo_regs = nullptr;  // pointer to servo registers

    uint16_t pending[SERVO_CHAN_COUNT];
    uint32_t pending_mask = 0;
    bool corked = false;
};

#define SERVO_CHAN_REG(ch) (&servo_regs[ch*2])
//#define SERVO_CHAN_REG(ch) ((volatile uint32_t *)((uint8_t*)servo_regs + (ch) * SERVO_CTRL_STRIDE))


} // namespace Linux
