// climate_pump_exercise.h — týdenní protočení oběhového čerpadla na 15 min při vypnutém TČ
#ifndef CLIMATE_PUMP_EXERCISE_H
#define CLIMATE_PUMP_EXERCISE_H

#include <stdbool.h>
#include <stddef.h>

#ifdef __cplusplus
extern "C" {
#endif

void climatePumpExerciseInit(void);
void climatePumpExerciseTick(void);

/**
 * START/STOP/plán převzal řízení — protočení ukončit bez dalšího zápisu režimu.
 * keepUserSp=true: START si sám zapíše SP, snížený SP nevracet.
 */
void climatePumpExerciseYield(bool keepUserSp);

bool climatePumpExerciseActive(void);

/** Text pro obrazovku TČ: odpočet běhu, nebo čas do dalšího protočení. */
void climatePumpExerciseStatus(char* buf, size_t n);

#ifdef __cplusplus
}
#endif

#endif
