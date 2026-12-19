// climate_pump_exercise.cpp — po ~týdnu klidu protočit čerpadlo na 15 min
#include "climate_pump_exercise.h"

#include "bus_lg_model.h"
#include "bus_rotenso_config.h"
#include "src/bus/bus_rotenso_modbus.h"
#include "storage_config_nvs.h"

#include <Arduino.h>
#include <stdio.h>
#include <time.h>

namespace {

constexpr uint32_t kEpochMin = 1700000000u;
constexpr uint32_t kIntervalS = 7u * 24u * 60u * 60u;
constexpr uint32_t kRunMs = 15u * 60u * 1000u;
constexpr uint32_t kStartTimeoutMs = 90u * 1000u;
constexpr uint32_t kStopTimeoutMs = 60u * 1000u;
constexpr uint32_t kSpWaitMs = 15u * 1000u;
constexpr uint32_t kRetryS = 6u * 60u * 60u;
constexpr uint32_t kPersistEveryS = 6u * 60u * 60u;
constexpr uint8_t kExerciseSpC = (uint8_t)WINDMI_WATER_SP_MIN_C;

enum class Phase : uint8_t {
  Idle = 0,
  WaitSp,
  WaitPump,
  Run,
  WaitOff,
  RecoverOff,
};

Phase s_phase = Phase::Idle;
bool s_inited = false;
bool s_pumpWasOn = false;
uint32_t s_lastPumpEpoch = 0;
uint32_t s_savedEpoch = 0;
uint32_t s_retryAfterEpoch = 0;
uint32_t s_phaseMs = 0;
uint32_t s_runStartMs = 0;
uint8_t s_restoreSpC = 0;
bool s_spLowered = false;

uint32_t epochNow(void) {
  const time_t now = time(nullptr);
  if (now < (time_t)kEpochMin) {
    return 0;
  }
  return (uint32_t)now;
}

bool userWantsOn(void) {
  return cilovyZapnutoTab5 || tcPozadavekZap || cekameNaOrigStart;
}

bool pumpLooksOn(const WindmiLiveSnap& live) {
  if (!live.valid) {
    return false;
  }
  return live.pump_speed > 0u || live.water_flow_x100 > 0u ||
         live.running_mode != 0u;
}

void persistLast(uint32_t epoch) {
  if (epoch < kEpochMin) {
    return;
  }
  s_lastPumpEpoch = epoch;
  if (s_savedEpoch == 0u || epoch >= s_savedEpoch + kPersistEveryS ||
      epoch < s_savedEpoch) {
    storageSavePumpLastEpoch(epoch);
    s_savedEpoch = epoch;
  }
}

void restoreSp(void) {
  if (!s_spLowered || s_restoreSpC < kExerciseSpC) {
    s_spLowered = false;
    return;
  }
  const uint16_t raw = (uint16_t)s_restoreSpC * 10u;
  if (!rotensoBusQueueConfigWrite((uint16_t)WINDMI_REG_WATER_SP, raw)) {
    Serial.println("[PUMP] obnova SP se nezaradila");
    return;
  }
  s_spLowered = false;
}

void finishIdle(uint32_t epoch, bool markDone) {
  restoreSp();
  storageSavePumpExerciseActive(false);
  s_phase = Phase::Idle;
  s_runStartMs = 0;
  if (markDone && epoch >= kEpochMin) {
    persistLast(epoch);
    s_retryAfterEpoch = 0;
  }
}

void beginStop(uint32_t nowMs) {
  rotensoBusRequestExerciseMode(false);
  s_phase = Phase::WaitOff;
  s_phaseMs = nowMs;
}

void notePumpActivity(uint32_t epoch, bool pumpOn) {
  if (!pumpOn || epoch < kEpochMin) {
    if (s_pumpWasOn && epoch >= kEpochMin) {
      persistLast(epoch);
    }
    s_pumpWasOn = pumpOn;
    return;
  }
  s_lastPumpEpoch = epoch;
  if (!s_pumpWasOn || s_savedEpoch == 0u ||
      epoch >= s_savedEpoch + kPersistEveryS) {
    persistLast(epoch);
  }
  s_pumpWasOn = true;
}

}  // namespace

void climatePumpExerciseInit(void) {
  if (s_inited) {
    return;
  }
  storageInit();
  uint32_t last = 0;
  if (storageLoadPumpLastEpoch(&last)) {
    s_lastPumpEpoch = last;
    s_savedEpoch = last;
  }
  if (storageLoadPumpExerciseActive()) {
    s_phase = Phase::RecoverOff;
  }
  s_inited = true;
}

void climatePumpExerciseYield(bool keepUserSp) {
  if (!s_inited) {
    climatePumpExerciseInit();
  }
  if (s_phase == Phase::Idle && !s_spLowered) {
    return;
  }
  // Volající sám zapíše Heat nebo Off.
  if (keepUserSp) {
    s_spLowered = false;
  }
  storageSavePumpExerciseActive(false);
  const uint32_t epoch = epochNow();
  if (epoch >= kEpochMin) {
    s_savedEpoch = 0;
    persistLast(epoch);
  }
  s_phase = Phase::Idle;
  s_runStartMs = 0;
  Serial.println("[PUMP] protoceni preruseno — rizeni prevzal START/STOP");
}

bool climatePumpExerciseActive(void) {
  return s_phase == Phase::WaitSp || s_phase == Phase::WaitPump ||
         s_phase == Phase::Run || s_phase == Phase::WaitOff ||
         s_phase == Phase::RecoverOff;
}

void climatePumpExerciseStatus(char* buf, size_t n) {
  if (!buf || n == 0) {
    return;
  }
  if (!s_inited) {
    climatePumpExerciseInit();
  }

  if (s_phase == Phase::Run && s_runStartMs != 0u) {
    const uint32_t elapsed = millis() - s_runStartMs;
    const uint32_t leftMs = (elapsed >= kRunMs) ? 0u : (kRunMs - elapsed);
    const uint32_t leftS = (leftMs + 999u) / 1000u;
    snprintf(buf, n, "Protočení čerpadla: %u:%02u", (unsigned)(leftS / 60u),
             (unsigned)(leftS % 60u));
    return;
  }
  if (s_phase == Phase::WaitSp || s_phase == Phase::WaitPump) {
    snprintf(buf, n, "Protočení čerpadla: start");
    return;
  }
  if (s_phase == Phase::WaitOff || s_phase == Phase::RecoverOff) {
    snprintf(buf, n, "Protočení čerpadla: vypínám");
    return;
  }

  const uint32_t epoch = epochNow();
  if (epoch == 0u || s_lastPumpEpoch == 0u) {
    snprintf(buf, n, "Protočení čerpadla: čeká na čas");
    return;
  }
  uint32_t due = s_lastPumpEpoch + kIntervalS;
  if (s_retryAfterEpoch > due) {
    due = s_retryAfterEpoch;
  }
  if (epoch >= due) {
    snprintf(buf, n, "Protočení čerpadla: čeká na klid TČ");
    return;
  }
  const uint32_t left = due - epoch;
  const uint32_t days = left / 86400u;
  const uint32_t hours = (left % 86400u) / 3600u;
  snprintf(buf, n, "Další protočení čerpadla: %u d %u h", (unsigned)days,
           (unsigned)hours);
}

void climatePumpExerciseTick(void) {
  if (!s_inited) {
    climatePumpExerciseInit();
  }

  const uint32_t nowMs = millis();
  const uint32_t epoch = epochNow();

  WindmiLiveSnap live = {};
  lgModelReadLiveSnap(&live);
  const bool pumpOn = pumpLooksOn(live);

  if (s_phase == Phase::Idle) {
    if (s_spLowered && !userWantsOn()) {
      restoreSp();
    }
    notePumpActivity(epoch, pumpOn);
    if (s_lastPumpEpoch == 0u && epoch >= kEpochMin) {
      // První start funkce: týden počítat od teď, ne spouštět hned.
      persistLast(epoch);
    }
    if (epoch < kEpochMin || s_lastPumpEpoch == 0u) {
      return;
    }
    if (userWantsOn() || !live.valid || pumpOn || lgModelHasHpAlarm()) {
      return;
    }
    if (!rotensoBusIsReady() || rotensoBusOkCount() == 0) {
      return;
    }
    uint32_t due = s_lastPumpEpoch + kIntervalS;
    if (s_retryAfterEpoch > due) {
      due = s_retryAfterEpoch;
    }
    if (epoch < due) {
      return;
    }

    lgModelLock();
    const uint8_t spNow = mCilova;
    lgModelUnlock();
    s_restoreSpC = 0;
    s_spLowered = false;
    if (spNow >= kExerciseSpC && spNow <= (uint8_t)WINDMI_WATER_SP_MAX_C) {
      s_restoreSpC = spNow;
    }
    storageSavePumpExerciseActive(true);
    s_phaseMs = nowMs;
    if (s_restoreSpC > kExerciseSpC) {
      const uint16_t raw = (uint16_t)kExerciseSpC * 10u;
      if (rotensoBusQueueConfigWrite((uint16_t)WINDMI_REG_WATER_SP, raw)) {
        s_spLowered = true;
        s_phase = Phase::WaitSp;
        Serial.printf("[PUMP] protoceni: SP %u -> %u, pak Heat 15 min\n",
                      (unsigned)s_restoreSpC, (unsigned)kExerciseSpC);
        return;
      }
    }
    rotensoBusRequestExerciseMode(true);
    s_phase = Phase::WaitPump;
    Serial.println("[PUMP] protoceni: Heat, cekam na cerpadlo");
    return;
  }

  if (s_phase == Phase::RecoverOff) {
    if (userWantsOn()) {
      climatePumpExerciseYield(true);
      return;
    }
    if (!live.valid) {
      return;
    }
    if (live.running_mode != 0u || live.setting_mode != 0u) {
      rotensoBusRequestExerciseMode(false);
      s_phaseMs = nowMs;
      s_runStartMs = nowMs;
      s_phase = Phase::WaitOff;
      Serial.println("[PUMP] po restartu vracim TČ do Off");
      return;
    }
    s_savedEpoch = 0;
    finishIdle(epoch, true);
    Serial.println("[PUMP] po restartu TČ uz je Off");
    return;
  }

  if (userWantsOn()) {
    climatePumpExerciseYield(true);
    return;
  }

  if (s_phase == Phase::WaitSp) {
    lgModelLock();
    const uint8_t spNow = mCilova;
    lgModelUnlock();
    const bool spReady = (spNow == kExerciseSpC);
    if (!spReady && (nowMs - s_phaseMs) < kSpWaitMs) {
      return;
    }
    rotensoBusRequestExerciseMode(true);
    s_phase = Phase::WaitPump;
    s_phaseMs = nowMs;
    Serial.println("[PUMP] protoceni: Heat, cekam na cerpadlo");
    return;
  }

  if (s_phase == Phase::WaitPump) {
    if (pumpOn) {
      s_phase = Phase::Run;
      s_runStartMs = nowMs;
      s_phaseMs = nowMs;
      Serial.println("[PUMP] cerpadlo bezi — odpocet 15 min");
      return;
    }
    if ((nowMs - s_phaseMs) >= kStartTimeoutMs) {
      Serial.println("[PUMP] cerpadlo nenaskocilo — Off a dalsi pokus za 6 h");
      if (epoch >= kEpochMin) {
        s_retryAfterEpoch = epoch + kRetryS;
      }
      beginStop(nowMs);
    }
    return;
  }

  if (s_phase == Phase::Run) {
    if ((nowMs - s_runStartMs) >= kRunMs) {
      Serial.println("[PUMP] 15 min hotovo — Off");
      beginStop(nowMs);
    }
    return;
  }

  if (s_phase == Phase::WaitOff) {
    const bool off = live.valid && live.running_mode == 0u &&
                     live.pump_speed == 0u && live.water_flow_x100 == 0u;
    if (off) {
      const bool ran = s_runStartMs != 0u;
      if (ran) {
        s_savedEpoch = 0;
      }
      finishIdle(epoch, ran);
      Serial.println("[PUMP] protoceni ukonceno");
      return;
    }
    if ((nowMs - s_phaseMs) >= kStopTimeoutMs) {
      rotensoBusRequestExerciseMode(false);
      s_phaseMs = nowMs;
      Serial.println("[PUMP] Off jeste nepotvrzeno — opakuji zapis");
    }
  }
}
