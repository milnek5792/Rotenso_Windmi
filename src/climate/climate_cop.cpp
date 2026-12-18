// climate_cop.cpp — COP s EMA (průtok × ΔT / elektrický příkon)
#include "climate_cop.h"

#include "bus_lg_model.h"
#include "bus_rotenso_config.h"
#include "climate_energy.h"

#include <Arduino.h>
#include <math.h>

namespace {

/** ρ·cp/3600 pro vodu ≈ 1.163 kW / ((m³/h)·K). */
constexpr float kKwPerM3hK = 1.163f;
constexpr float kMinFlowM3h = 0.25f;
constexpr float kMinDtK = 0.5f;
constexpr float kMinPowerW = 150.0f;
constexpr float kMinCop = 0.3f;
constexpr float kMaxCop = 12.0f;

/**
 * Vzorkování = tempo občerstvení teplot na HMI (~3 s).
 * Příkon z PZEM je minutový; mezi PWR držíme poslední W.
 */
constexpr uint32_t kSampleMs = 3000u;
/** τ ≈ 45 s — klidnější COP při skokovém průtoku/ΔT. */
constexpr float kTauS = 45.0f;
/** Po výpadku platného vzorku ještě drž poslední COP. */
constexpr uint32_t kHoldMs = 45000u;

uint32_t s_lastSampleMs = 0;
uint32_t s_lastGoodMs = 0;

float s_heatKw = 0.0f;
float s_powerKw = 0.0f;
float s_cop = 0.0f;
bool s_have = false;
bool s_ok = false;

bool sampleRaw(float* outHeatKw, float* outPowerKw) {
  if (!outHeatKw || !outPowerKw) {
    return false;
  }

  WindmiLiveSnap live {};
  lgModelReadLiveSnap(&live);
  if (!live.valid) {
    return false;
  }
  if (live.running_mode == (uint16_t)WINDMI_RUN_DEFROST) {
    return false;
  }

  const float flowM3h = (float)live.water_flow_x100 * 0.01f;
  if (!(flowM3h >= kMinFlowM3h)) {
    return false;
  }

  lgModelLock();
  const float tin = mVstupniC;
  const float tout = mVystupniC;
  const bool tinOk = mVstupniOk;
  const bool toutOk = mVystupniOk;
  lgModelUnlock();
  if (!tinOk || !toutOk || isnan(tin) || isnan(tout)) {
    return false;
  }

  const float dT = tout - tin;
  if (!(dT >= kMinDtK)) {
    return false;
  }

  const float heatKw = flowM3h * kKwPerM3hK * dT;
  if (!(isfinite(heatKw) && heatKw > 0.0f)) {
    return false;
  }

  const float powerW = (float)climateEnergyPowerW();
  if (!(powerW >= kMinPowerW)) {
    return false;
  }
  const float powerKw = powerW * 0.001f;
  const float cop = heatKw / powerKw;
  if (!(cop >= kMinCop) || !(cop <= kMaxCop) || !isfinite(cop)) {
    return false;
  }

  *outHeatKw = heatKw;
  *outPowerKw = powerKw;
  return true;
}

}  // namespace

void climateCopTick(void) {
  const uint32_t now = millis();
  if (s_lastSampleMs != 0 && (now - s_lastSampleMs) < kSampleMs) {
    if (s_have && s_ok && (now - s_lastGoodMs) > kHoldMs) {
      s_ok = false;
    }
    return;
  }
  s_lastSampleMs = now;

  float heatKw = 0.0f;
  float powerKw = 0.0f;
  if (!sampleRaw(&heatKw, &powerKw)) {
    if (s_have && (now - s_lastGoodMs) > kHoldMs) {
      s_ok = false;
    }
    return;
  }

  if (!s_have) {
    s_heatKw = heatKw;
    s_powerKw = powerKw;
    s_have = true;
  } else {
    const float alpha = 1.0f - expf(-((float)kSampleMs / 1000.0f) / kTauS);
    s_heatKw += alpha * (heatKw - s_heatKw);
    s_powerKw += alpha * (powerKw - s_powerKw);
  }

  if (s_powerKw < 0.05f) {
    s_ok = false;
    return;
  }

  const float cop = s_heatKw / s_powerKw;
  if (!(cop >= kMinCop) || !(cop <= kMaxCop) || !isfinite(cop)) {
    s_ok = false;
    return;
  }

  s_cop = cop;
  s_lastGoodMs = now;
  s_ok = true;
}

bool climateCopHeatKw(float* outHeatKw) {
  if (!outHeatKw || !s_ok) {
    return false;
  }
  *outHeatKw = s_heatKw;
  return true;
}

bool climateCopCurrent(float* outCop) {
  if (!outCop || !s_ok) {
    return false;
  }
  *outCop = s_cop;
  return true;
}
