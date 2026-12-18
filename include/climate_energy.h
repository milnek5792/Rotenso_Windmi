// climate_energy.h — spotřeba TČ z PZEM (ΔEnergy) + historie
#ifndef CLIMATE_ENERGY_H
#define CLIMATE_ENERGY_H

#include <stdbool.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define ENERGY_MINUTES_PER_DAY 1440
#define ENERGY_WEEK_DAYS 7
#define ENERGY_SEASON_MONTHS 9
#define ENERGY_YEAR_SLOTS 5

/** Bit 15 v minutovém vzorku W = přídavné el. topení (integrované). */
#define ENERGY_PWR_AUX_BIT 0x8000u
/** Bit 14 = odmrazování (Running mode 7) během minuty. */
#define ENERGY_PWR_DEFROST_BIT 0x4000u
/** Příkon W v dolních 14 bitech (≤ 16 kW — stačí pro TČ + el. topení). */
#define ENERGY_PWR_W_MASK 0x3FFFu

/** Index měsíce v sezóně: 0=Zář … 8=Kvě. -1 = mimo topné období. */
int climateEnergySeasonMonthIndex(int calendarMonth1to12);

/** Rok startu sezóny (září Y … květen Y+1 → Y). */
int climateEnergySeasonYear(int calendarYear, int calendarMonth1to12);

void climateEnergyInit(void);
void climateEnergyTick(void);
/** Vymaže RAM + NVS historii spotřeby (den/měsíc/rok/příkon). */
void climateEnergyClearHistory(void);

/** Vzorek z bridge UART: W, E[kWh], R=reset flag. */
void climateEnergyOnSample(uint16_t avgPowerW, float energyKwh, bool energyReset);

bool climateEnergyIsOk(void);
/** Okamžitý příkon = PZEM (+ 3 kW pokud běží el. topení). */
uint16_t climateEnergyPowerW(void);
bool climateEnergyAuxHeatOn(void);
float climateEnergyTodayKwh(void);
/** kWh v aktuálním kalendářním měsíci (jen topné období zář–kvě). */
float climateEnergyMonthKwh(void);
/** Součet 9 měsíců aktuální topné sezóny (zář…kvě). */
float climateEnergySeasonTotalKwh(void);
/** @deprecated alias — použij climateEnergySeasonTotalKwh. */
float climateEnergyYearKwh(void);
/** Krátký název měsíce pro UI („Říj“) nebo „mimo sezónu“. */
const char* climateEnergySeasonMonthLabel(void);

/** dayOffset: 0 = dnes, 1 = včera, … max 6. */
bool climateEnergyDayPowerGet(int dayOffset, const uint16_t** outSamples,
                              float* outDayKwh, int* outYmd);
/** Minutové COP (desetiny; 0 = neplatné). */
bool climateEnergyDayCopGet(int dayOffset, const uint8_t** outSamples);
/** SCOP dne = Q_teplo / E_el; false = zatím bez dat. */
bool climateEnergyDayCop(int dayOffset, float* outCop);
bool climateEnergyMonthCop(float* outCop);
bool climateEnergySeasonCop(float* outCop);
uint32_t climateEnergyHistoryGen(void);

static inline uint16_t climateEnergySampleWatts(uint16_t sample) {
  return (uint16_t)(sample & ENERGY_PWR_W_MASK);
}
static inline bool climateEnergySampleAux(uint16_t sample) {
  return (sample & ENERGY_PWR_AUX_BIT) != 0;
}
static inline bool climateEnergySampleDefrost(uint16_t sample) {
  return (sample & ENERGY_PWR_DEFROST_BIT) != 0;
}

/** Měsíce aktuální sezóny [0..8] = Zář..Kvě. */
float climateEnergySeasonMonthKwh(int seasonMonthIndex);
int climateEnergyCurrentSeasonYear(void);

/** Roky: index 0 = nejnovější. */
bool climateEnergyYearGet(int index, int* outYear, float* outKwh);

#ifdef __cplusplus
}
#endif

#endif
