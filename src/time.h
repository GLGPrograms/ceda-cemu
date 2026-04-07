#ifndef CEDA_TIME_H
#define CEDA_TIME_H

#include <stdint.h>

typedef long ms_time_t;
typedef long ms_interval_t;
typedef long us_time_t;
typedef long us_interval_t;

typedef int64_t ticks_t;

/**
 * @brief Get current clock time in [ms].
 *
 * @return long Current clock time. [ms]
 */
ms_time_t time_now_ms(void);

/**
 * @brief Get current clock time in [us].
 *
 * @return long Current clock time. [us]
 */
us_time_t time_now_us(void);

#endif
