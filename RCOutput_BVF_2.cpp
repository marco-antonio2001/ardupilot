
/*
 * Copyright (C) 2016  Andrew Tridgell. All rights reserved.
 *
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

/*
  RCOutput on the Disco combines I2C motor output (for channel 3) with
  PWM output for the other channels. This class is a wrapper around
  the two other classes
 */
#include "RCOutput_BVF.h"

#include <AP_HAL/AP_HAL.h>
#include <stdio.h>

namespace Linux {

RCOutput_BVF::RCOutput_BVF()
{
}
    
void RCOutput_BVF::init()
{
    sysfs_out_front.init();
    sysfs_out_back.init();
    printf("RCOutput_BVF: initialised\n");
}

void RCOutput_BVF::set_freq(uint32_t chmask, uint16_t freq_hz)
{
    for (uint8_t i = 0; i < ARRAY_SIZE(output_table); i++) {
        if (chmask & (1U << i)) {
            output_table[i].output.set_freq(1U<<output_table[i].channel, freq_hz);
        }
    }
}

uint16_t RCOutput_BVF::get_freq(uint8_t ch)
{
    if (ch >= ARRAY_SIZE(output_table)) {
        return 0;
    }
    return output_table[ch].output.get_freq(output_table[ch].channel);
}

void RCOutput_BVF::enable_ch(uint8_t ch)
{
    if (ch >= ARRAY_SIZE(output_table)) {
        return;
    }
    output_table[ch].output.enable_ch(output_table[ch].channel);
}

void RCOutput_BVF::disable_ch(uint8_t ch)
{
    if (ch >= ARRAY_SIZE(output_table)) {
        return;
    }
    output_table[ch].output.disable_ch(output_table[ch].channel);
}

void RCOutput_BVF::write(uint8_t ch, uint16_t period_us)
{
    if (ch >= ARRAY_SIZE(output_table)) {
        return;
    }
    output_table[ch].output.write(output_table[ch].channel, period_us);
}

uint16_t RCOutput_BVF::read(uint8_t ch)
{
    if (ch >= ARRAY_SIZE(output_table)) {
        return 0;
    }
    return output_table[ch].output.read(output_table[ch].channel);
}

void RCOutput_BVF::read(uint16_t *period_us, uint8_t len)
{
    for (int i = 0; i < len; i++) {
        period_us[i] = read(i);
    }
}

void RCOutput_BVF::cork(void)
{
    sysfs_out_front.cork();
    sysfs_out_back.cork();
}

void RCOutput_BVF::push(void)
{
    sysfs_out_front.push();
    sysfs_out_back.push();
}

}
