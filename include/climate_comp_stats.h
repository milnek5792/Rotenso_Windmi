// climate_comp_stats.h — diagnostika startů kompresoru (filtr Modbus Hz)
#ifndef CLIMATE_COMP_STATS_H
#define CLIMATE_COMP_STATS_H

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

void climateCompStatsTick(void);

/** Starty dnes (kalendářní den při platném NTP; jinak od bootu). */
uint16_t climateCompStartsToday(void);

/** Starty za posledních 60 minut (rolling podle millis). */
uint16_t climateCompStartsLastHour(void);

#ifdef __cplusplus
}
#endif

#endif
