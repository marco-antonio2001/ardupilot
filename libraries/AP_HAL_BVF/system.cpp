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

#include <AP_HAL/AP_HAL.h>
#include <AP_HAL_BVF/HAL_BVF_Class.h>
#include <AP_Math/div1000.h>
//#include "SdCard.h"
#define TIMER_MAX_VALUE 0xFFFFFFFFFFFFFFFFULL
#include <stdint.h>
#include <stdio.h>
//#include "esp_timer.h"
#include "drivers/mss/mss_timer/mss_timer.h"

namespace AP_HAL
{

void panic(const char *errormsg, ...)
{
    va_list ap;

    va_start(ap, errormsg);
    vprintf(errormsg, ap);
    va_end(ap);

    while (1) {}
}

uint32_t micros()
{
    return micros64();
}

uint32_t millis()
{
    return millis64();
}

uint64_t micros64()
{
    // return millis64() * 1000;
    uint32_t hi, lo;
    MSS_TIM64_get_current_value(TIMER_LO, &hi, &lo);
    uint64_t current = ((uint64_t)hi << 32) | lo;
    return TIMER_MAX_VALUE - current; // This is your "count up" value
}

uint64_t millis64()
{
    return uint64_div1000(micros64());
}

} // namespace AP_HAL

static HAL_BVF hal_BVF;

const AP_HAL::HAL& AP_HAL::get_HAL()
{
    return hal_BVF;
}

AP_HAL::HAL& AP_HAL::get_HAL_mutable()
{
    return hal_BVF;
}
