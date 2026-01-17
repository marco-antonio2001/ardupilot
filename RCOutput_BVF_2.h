#pragma once

#include "AP_HAL_Linux.h"
#include "RCOutput_Sysfs.h"

namespace Linux {

class RCOutput_BVF : public AP_HAL::RCOutput {
public:
    RCOutput_BVF();
    ~RCOutput_BVF() {}

    void init() override;
    void set_freq(uint32_t chmask, uint16_t freq_hz) override;
    uint16_t get_freq(uint8_t ch) override;
    void enable_ch(uint8_t ch) override;
    void disable_ch(uint8_t ch) override;
    void write(uint8_t ch, uint16_t period_us) override;
    uint16_t read(uint8_t ch) override;
    void read(uint16_t *period_us, uint8_t len) override;
    void cork() override;
    void push() override;

private:
    RCOutput_Sysfs sysfs_out_front{0, 0, 2};
    RCOutput_Sysfs sysfs_out_back{16, 0, 2};

    /*
      use a table to provide the mapping to channel numbers in each
      backend
     */
    typedef struct {
        RCOutput &output;
        uint8_t channel;
    } output_table_t;
    const output_table_t output_table[4] = {
        /*
          servo rail pin numbers are from left to right when looking
          at the CHUCK from the back, so pin1 on the servo rail is
          closest to the first 'C' in 'C.H.U.C.K' on the case
        */
        { sysfs_out_front, 0 }, // chan0, pin P8_19	
        { sysfs_out_front, 1 }, // chan1, pin P8_13
        { sysfs_out_back, 0 }, // chan0 , pin P9_14
        { sysfs_out_back, 1 }, // chan1, pin P9_16
    };
};

}
