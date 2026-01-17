#pragma once

#include "HAL_BVF_Namespace.h"
#include "AP_HAL_BVF.h"
#include "drivers/mss/mss_timer/mss_timer.h"


class BVF::Util : public AP_HAL::Util {
    // Implement the required pure virtual functions
    void set_hw_rtc(uint64_t time_utc_usec) override {
        // Implementation for setting hardware RTC
    }

    uint64_t get_hw_rtc() const override {
        // Implementation for getting hardware RTC
        return 0; // Return a default value or actual RTC value
    }
};
