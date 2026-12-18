// climate_cop.h — COP z průtoku, ΔT vody a příkonu PZEM (EMA)
#ifndef CLIMATE_COP_H
#define CLIMATE_COP_H

#include <stdbool.h>

#ifdef __cplusplus
extern "C" {
#endif

/** Periodický filtr (volat z uiBusBindingsTick). */
void climateCopTick(void);

/**
 * Filtrovaný COP = Q_voda / P_el (EMA).
 * Q_voda [kW] ≈ průtok[m³/h] · 1.163 · (Tout − Tin).
 * P_el z climateEnergyPowerW() (PZEM + el. topení).
 * @return false = nelze zobrazit (ještě není vzorek / dlouho neplatné).
 */
bool climateCopCurrent(float* outCop);

/** Filtrovaný tepelný výkon do vody [kW]. */
bool climateCopHeatKw(float* outHeatKw);

#ifdef __cplusplus
}
#endif

#endif
