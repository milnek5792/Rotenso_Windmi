// climate_comp_stats.cpp — start kompresoru z filtrované Modbus frekvence
#include "climate_comp_stats.h"

#include "bus_lg_model.h"
#include "bus_rotenso_config.h"

#include <Arduino.h>
#include <time.h>

namespace {

constexpr uint32_t kHourMs = 60u * 60u * 1000u;

/** EMA: pomalé stažení při výpadku jednoho pollu (Hz→0). */
constexpr float kEmaAlpha = 0.25f;
/** Schmitt: náběh / odpad (Hz). */
constexpr float kOnHz = 8.0f;
constexpr float kOffHz = 2.0f;
/**
 * Po potvrzeném OFF musí uplynout tolik, než další ON = nový start.
 * Kratší díry v Hz (EMA + Schmitt) se nepočítají.
 */
constexpr uint32_t kMinOffBeforeStartMs = 30u * 1000u;
/** ON musí vydržet, než započteme start (odfiltruje spike). */
constexpr uint32_t kOnConfirmMs = 30u * 1000u;
constexpr int kHourRing = 64;

enum class Phase : uint8_t { Unknown = 0, Off, On };

Phase s_phase = Phase::Unknown;
float s_filtHz = 0.0f;
bool s_haveFilt = false;
bool s_schmittOn = false;

uint32_t s_offSinceMs = 0;
uint32_t s_onSinceMs = 0;
bool s_pendingStart = false;

uint16_t s_dayCount = 0;
int32_t s_dayYmd = 0;

uint32_t s_hourMs[kHourRing] = {};
uint8_t s_hourHead = 0;
uint8_t s_hourCount = 0;

int ymdNow(void) {
  time_t now = time(nullptr);
  if (now < 1700000000) {
    return 0;
  }
  struct tm tmLocal {};
  if (localtime_r(&now, &tmLocal) == nullptr) {
    return 0;
  }
  return (tmLocal.tm_year + 1900) * 10000 + (tmLocal.tm_mon + 1) * 100 +
         tmLocal.tm_mday;
}

void pruneHour(uint32_t nowMs) {
  while (s_hourCount > 0) {
    const uint32_t t =
        s_hourMs[(s_hourHead + kHourRing - s_hourCount) % kHourRing];
    if ((nowMs - t) < kHourMs) {
      break;
    }
    --s_hourCount;
  }
}

void recordStart(uint32_t nowMs) {
  const int ymd = ymdNow();
  if (ymd > 0) {
    if (s_dayYmd != 0 && s_dayYmd != ymd) {
      s_dayCount = 0;
    }
    s_dayYmd = ymd;
  }
  if (s_dayCount < 0xFFFEu) {
    ++s_dayCount;
  }

  pruneHour(nowMs);
  s_hourMs[s_hourHead] = nowMs;
  s_hourHead = (uint8_t)((s_hourHead + 1) % kHourRing);
  if (s_hourCount < kHourRing) {
    ++s_hourCount;
  }
}

/** true = máme čerstvý vzorek Hz; false = drž filtr (výpadek MB / defrost). */
bool readHzSample(float* outHz) {
  if (!outHz) {
    return false;
  }
  WindmiLiveSnap live {};
  lgModelReadLiveSnap(&live);
  if (!live.valid) {
    return false;
  }
  // Během odmrazování frekvence skáče — nehnat filtr dolů.
  if (live.running_mode == (uint16_t)WINDMI_RUN_DEFROST) {
    return false;
  }
  float hz = (float)live.comp_freq_x10 * 0.1f;
  if (hz < 0.0f) {
    hz = 0.0f;
  }
  if (hz > 120.0f) {
    hz = 120.0f;
  }
  *outHz = hz;
  return true;
}

}  // namespace

void climateCompStatsTick(void) {
  const uint32_t nowMs = millis();

  float rawHz = 0.0f;
  if (readHzSample(&rawHz)) {
    if (!s_haveFilt) {
      s_filtHz = rawHz;
      s_haveFilt = true;
      s_schmittOn = (rawHz >= kOnHz);
      s_phase = s_schmittOn ? Phase::On : Phase::Off;
      s_offSinceMs = s_schmittOn ? 0 : nowMs;
      s_onSinceMs = s_schmittOn ? nowMs : 0;
      s_pendingStart = false;
    } else {
      s_filtHz += kEmaAlpha * (rawHz - s_filtHz);
    }
  }

  if (!s_haveFilt) {
    pruneHour(nowMs);
    return;
  }

  // Schmitt na filtrované frekvenci
  if (s_schmittOn) {
    if (s_filtHz <= kOffHz) {
      s_schmittOn = false;
    }
  } else if (s_filtHz >= kOnHz) {
    s_schmittOn = true;
  }

  if (s_phase == Phase::On) {
    if (!s_schmittOn) {
      s_phase = Phase::Off;
      s_offSinceMs = nowMs;
      s_pendingStart = false;
      s_onSinceMs = 0;
    }
  } else {  // Off / Unknown→Off
    if (s_phase == Phase::Unknown) {
      s_phase = Phase::Off;
      if (s_offSinceMs == 0) {
        s_offSinceMs = nowMs;
      }
    }
    if (s_schmittOn) {
      if (!s_pendingStart) {
        const bool longEnoughOff =
            (s_offSinceMs == 0) ||
            ((nowMs - s_offSinceMs) >= kMinOffBeforeStartMs);
        if (longEnoughOff) {
          s_pendingStart = true;
          s_onSinceMs = nowMs;
        } else {
          // Krátké „off“ — návrat do běhu bez nového startu.
          s_phase = Phase::On;
          s_pendingStart = false;
          s_onSinceMs = 0;
        }
      } else if ((nowMs - s_onSinceMs) >= kOnConfirmMs) {
        recordStart(nowMs);
        s_phase = Phase::On;
        s_pendingStart = false;
      }
    } else {
      s_pendingStart = false;
      s_onSinceMs = 0;
    }
  }

  pruneHour(nowMs);

  const int ymd = ymdNow();
  if (ymd > 0 && s_dayYmd != 0 && s_dayYmd != ymd) {
    s_dayYmd = ymd;
    s_dayCount = 0;
  }
}

uint16_t climateCompStartsToday(void) { return s_dayCount; }

uint16_t climateCompStartsLastHour(void) {
  pruneHour(millis());
  return s_hourCount;
}
