#ifndef STORAGE_CONFIG_NVS_H
#define STORAGE_CONFIG_NVS_H

#include <stddef.h>
#include <stdbool.h>
#include <stdint.h>

#include "climate_plan.h"
#include "climate_regulator.h"

#ifdef __cplusplus
extern "C" {
#endif

void storageInit();
bool storageLoadWifiEnabled();
/** true, pokud je klíč wifi_en už v NVS (explicitní volba uživatele / dřívější save). */
bool storageWifiEnabledIsSet();
void storageSaveWifiEnabled(bool on);
bool storageLoadWifiCredentials(char* ssid, size_t ssidLen, char* pass, size_t passLen);
void storageSaveWifiCredentials(const char* ssid, const char* pass);
bool storageLoadMqttEnabled();
void storageSaveMqttEnabled(bool on);

/** Jas displeje 10–97 %, default 60. */
uint8_t storageLoadBrightness(void);
void storageSaveBrightness(uint8_t percent);
/** Usínání: 0 = vypnuto, jinak sekundy. Default 120. */
uint32_t storageLoadSleepTimeoutSec(void);
void storageSaveSleepTimeoutSec(uint32_t sec);

bool storagePlanConfigKeyExists(void);
bool storageLoadPlanConfig(PlanTydenConfig* cfg);
void storageSavePlanConfig(const PlanTydenConfig* cfg);

bool storageLoadRegulatorConfig(RegulatorConfig* cfg);
void storageSaveRegulatorConfig(const RegulatorConfig* cfg);
bool storageRegulatorConfigKeyExists(void);
/** Historie grafu regulátoru (přežije OTA/reboot). */
bool storageLoadRegulatorHistory(RegulatorHistoryPoint* pts, int cap, int* count,
                                 int* head);
void storageSaveRegulatorHistory(const RegulatorHistoryPoint* pts, int cap,
                                 int count, int head);
/** Room SP v desetinách °C (225 = 22.5). Spolehlivější než float v reg_cfg blobu. */
bool storageLoadRoomSpTenths(int16_t* outTenths);
void storageSaveRoomSpTenths(int16_t tenths);

/** Práh OAT pro auto-vypnutí tichého režimu (desetiny °C, −50 = −5.0). */
bool storageLoadQuietOatOffTenths(int16_t* outTenths);
void storageSaveQuietOatOffTenths(int16_t tenths);

/** uiEez.rezim: 0 = auto, 1 = vystupni teplota (UiRezimRegulace). */
bool storageLoadUiRezim(uint8_t* out);
void storageSaveUiRezim(uint8_t rezim);

/** Poslední HMI session TČ (přežije FW restart). outSp volitelné. */
bool storageLoadTcSession(bool* outOn, uint8_t* outSp);
void storageSaveTcSession(bool on, uint8_t spC);
/** Odložený zápis — nevolat z LIN tasku (flash blokuje UART). */
void storageRequestSaveTcSession(bool on, uint8_t spC);
void storageFlushTcSessionPending(void);

/** SwitchBot MAC pro H2 bridge (pokoj). Prázdný = neuloženo. */
bool storageLoadBleRoomMac(char* mac, size_t len);
void storageSaveBleRoomMac(const char* mac);

/** Blob meta spotřeby (climate_energy EnergyMeta). */
bool storageEnergyMetaKeyExists(void);
bool storageLoadEnergyMeta(void* dst, size_t len);
void storageSaveEnergyMeta(const void* src, size_t len);
/**
 * Týdenní příkon v RAM: count = 7*1440 uint16.
 * Do NVS se ukládají jen dny 0+1 (dnes+včera) — celý týden by přetekl 20 KB NVS.
 */
bool storageLoadEnergyWeekPower(uint16_t* dst, size_t count);
void storageSaveEnergyWeekPower(const uint16_t* src, size_t count);
/** Jen jeden den (0=dnes, 1=včera). daySamples = 1440 × uint16. */
void storageSaveEnergyWeekPowerDay(int dayIndex, const uint16_t* daySamples);
/** Týdenní COP v RAM: count = 7*1440 uint8 (desetiny; 0 = neplatné). */
bool storageLoadEnergyWeekCop(uint8_t* dst, size_t count);
/** Jen jeden den (0=dnes, 1=včera). daySamples = 1440 × uint8. */
void storageSaveEnergyWeekCopDay(int dayIndex, const uint8_t* daySamples);
/** Poslední běh oběhového čerpadla (unix s). false = ještě neuloženo. */
bool storageLoadPumpLastEpoch(uint32_t* outEpoch);
void storageSavePumpLastEpoch(uint32_t epoch);
/** Rozpracované protočení — po restartu vrátit TČ do Off, pokud session zůstala OFF. */
bool storageLoadPumpExerciseActive(void);
void storageSavePumpExerciseActive(bool on);

/** Smaže meta + týdenní příkon/COP z NVS. */
void storageClearEnergyHistory(void);
/** Uvolní staré en_p2..en_p6 (příliš velké pro NVS). */
void storagePruneEnergyWeekPowerOldDays(void);

#ifdef __cplusplus
}
#endif

#endif
