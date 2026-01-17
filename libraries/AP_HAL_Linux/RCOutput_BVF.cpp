
// #include "RCOutput_BVF.h"
// #include <fcntl.h>
// #include <sys/mman.h>
// #include <unistd.h>
// #include <cstring>
// #include <cstdio>
// #include <cstdlib>
// #include <signal.h>

// using namespace Linux;

// static void catch_sigbus(int sig) {
//     AP_HAL::panic("RCOutput_BVF.cpp: SIGBUS error generated");
// }

// void RCOutput_BVF::init() {
//     signal(SIGBUS, catch_sigbus);

//     memset(pending, 0, sizeof(pending));
//     pending_mask = 0;
//     corked = false;

//     // open /dev/mem or /dev/uio0
//     uio_fd = open("/dev/mem", O_RDWR | O_SYNC);
//     if (uio_fd < 0) {
//         perror("open /dev/mem");
//         AP_HAL::panic("Failed to open /dev/mem");
//     }

//     // map 64KB of memory (adjust size if needed)
//     mmio = mmap(nullptr, 0x10000, PROT_READ | PROT_WRITE, MAP_SHARED, uio_fd, SERVO_CTRL_BASE & ~0xFFF);
//     if (mmio == MAP_FAILED) {
//         perror("mmap");
//         AP_HAL::panic("Failed to mmap servo registers");
//     }

//     close(uio_fd);

//     // calculate pointer to registers within the page
//     servo_regs = (volatile uint32_t *)((uintptr_t)mmio + (SERVO_CTRL_BASE & 0xFFF));

//     // optionally initialize servos to mid position
//     for (uint8_t ch = 0; ch < SERVO_CHAN_COUNT; ch++) {
//         *SERVO_CHAN_REG(ch) = 1500; // 1.5ms default
//     }
// }

// void RCOutput_BVF::set_freq(uint32_t chmask, uint16_t freq_hz) {
//     // Not implemented for FPGA; could be done if FPGA supports
// }

// uint16_t RCOutput_BVF::get_freq(uint8_t ch) {
//     return 50; // fixed 50Hz
// }

// void RCOutput_BVF::enable_ch(uint8_t ch) {
//     // Not required; channels always enabled
// }

// void RCOutput_BVF::disable_ch(uint8_t ch) {
//     // Not required; channels always enabled
// }

// void RCOutput_BVF::write(uint8_t ch, uint16_t period_us) {
//     if (ch >= SERVO_CHAN_COUNT) return;

//     if (corked) {
//         pending[ch] = period_us;
//         pending_mask |= (1U << ch);
//     } else {
//         *SERVO_CHAN_REG(ch) = period_us;
//     }
// }

// uint16_t RCOutput_BVF::read(uint8_t ch) {
//     if (ch >= SERVO_CHAN_COUNT) return 0;
//     return *SERVO_CHAN_REG(ch);
// }

// void RCOutput_BVF::read(uint16_t* period_us, uint8_t len) {
//     if (len > SERVO_CHAN_COUNT) len = SERVO_CHAN_COUNT;
//     for (uint8_t i = 0; i < len; i++) {
//         period_us[i] = *SERVO_CHAN_REG(i);
//     }
// }

// void RCOutput_BVF::cork(void) {
//     corked = true;
// }

// void RCOutput_BVF::push(void) {
//     if (!corked) return;
//     corked = false;

//     for (uint8_t ch = 0; ch < SERVO_CHAN_COUNT; ch++) {
//         if (pending_mask & (1U << ch)) {
//             *SERVO_CHAN_REG(ch) = pending[ch];
//         }
//     }

//     pending_mask = 0;
// }

#include "RCOutput_BVF.h"
#include <fcntl.h>
#include <sys/mman.h>
#include <unistd.h>
#include <cstring>
#include <cstdio>
#include <cstdlib>
#include <signal.h>

using namespace Linux;

static void catch_sigbus(int sig) {
    AP_HAL::panic("RCOutput_BVF.cpp: SIGBUS error generated");
}

void RCOutput_BVF::init() {
    signal(SIGBUS, catch_sigbus);

    memset(pending, 0, sizeof(pending));
    pending_mask = 0;
    corked = false;

    int fd = open("/dev/mem", O_RDWR | O_SYNC);
    if (fd < 0) {
        perror("open /dev/mem");
        AP_HAL::panic("Failed to open /dev/mem");
    }

    // Map 4KB page containing servo registers
    mmio = mmap(nullptr, 0x1000, PROT_READ | PROT_WRITE, MAP_SHARED, fd, SERVO_CTRL_BASE & ~0xFFF);
    if (mmio == MAP_FAILED) {
        perror("mmap");
        close(fd);
        AP_HAL::panic("Failed to mmap servo registers");
    }
    close(fd);

    servo_regs = (volatile uint32_t *)((uintptr_t)mmio + (SERVO_CTRL_BASE & 0xFFF));

    // Initialize all servos to mid-position (1500us)
    for (uint8_t ch = 0; ch < SERVO_CHAN_COUNT; ch++) {
        *SERVO_CHAN_REG(ch) = 1500 - SERVO_MIN_US;
    }
}

void RCOutput_BVF::set_freq(uint32_t chmask, uint16_t freq_hz) {
    (void)chmask;
    (void)freq_hz;
    // Hardware is fixed at 50Hz (20ms period)
}

uint16_t RCOutput_BVF::get_freq(uint8_t ch) {
    (void)ch;
    return 50;
}

void RCOutput_BVF::enable_ch(uint8_t ch) { (void)ch; }
void RCOutput_BVF::disable_ch(uint8_t ch) { (void)ch; }

void RCOutput_BVF::write(uint8_t ch, uint16_t period_us) {
    if (ch >= SERVO_CHAN_COUNT) return;

    if (period_us < SERVO_MIN_US) period_us = SERVO_MIN_US;
    if (period_us > SERVO_MAX_US) period_us = SERVO_MAX_US;

    uint16_t delta = period_us - SERVO_MIN_US;

    if (corked) {
        pending[ch] = delta;
        pending_mask |= (1U << ch);
    } else {
        *SERVO_CHAN_REG(ch) = delta;
    }
}

uint16_t RCOutput_BVF::read(uint8_t ch) {
    if (ch >= SERVO_CHAN_COUNT) return 0;
    return SERVO_MIN_US + (*SERVO_CHAN_REG(ch) & 0xFFFF);
}

void RCOutput_BVF::read(uint16_t* period_us, uint8_t len) {
    if (len > SERVO_CHAN_COUNT) len = SERVO_CHAN_COUNT;
    for (uint8_t i = 0; i < len; i++) {
        period_us[i] = SERVO_MIN_US + (*SERVO_CHAN_REG(i) & 0xFFFF);
    }
}

void RCOutput_BVF::cork(void) {
    corked = true;
}

void RCOutput_BVF::push(void) {
    if (!corked) return;
    corked = false;

    for (uint8_t ch = 0; ch < SERVO_CHAN_COUNT; ch++) {
        if (pending_mask & (1U << ch)) {
            *SERVO_CHAN_REG(ch) = pending[ch];
        }
    }
    pending_mask = 0;
}
