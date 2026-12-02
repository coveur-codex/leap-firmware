#pragma once
#include "Core.h"
#include <ctime>

namespace leap {
struct ParentalControlsSettings {
  bool scheduleEnabled = false, manualLock = false;
  uint16_t start = 20 * 60, end = 7 * 60;

  bool valid() const { return start < 1440 && end < 1440 && start != end; }

  // Both times and both flags travel together between tasks and in NVS.
  constexpr uint32_t packed() const {
    return uint32_t(start) | (uint32_t(end) << 11) |
           (uint32_t(scheduleEnabled) << 22) | (uint32_t(manualLock) << 23);
  }
  static ParentalControlsSettings unpack(uint32_t value) {
    return {bool(value & (1u << 22)), bool(value & (1u << 23)),
            uint16_t(value & 0x7ff), uint16_t((value >> 11) & 0x7ff)};
  }
};

struct ParentalControlsStatus {
  bool locked = false;
  int warningMinutes = 0;
};

inline bool berlinSummerTime(time_t utc) {
  tm date{};
  gmtime_r(&utc, &date);
  // Berlin uses CEST from 01:00 UTC on the last Sunday in March through
  // 01:00 UTC on the last Sunday in October, independently of the device TZ.
  auto lastSunday = [&](int month) {
    time_t lastDay = utcTimestamp(date.tm_year + 1900, month, 31, 1, 0, 0);
    tm last{};
    gmtime_r(&lastDay, &last);
    return lastDay - last.tm_wday * 86400;
  };
  return utc >= lastSunday(3) && utc < lastSunday(10);
}

inline time_t berlinScheduleTime(time_t midnight, int minutes) {
  // A repeated time is used at its first occurrence. A skipped time takes
  // effect at the first available local time (03:00).
  time_t local = midnight + minutes * 60;
  time_t summer = local - 7200, winter = local - 3600;
  if (berlinSummerTime(summer)) return summer;
  if (!berlinSummerTime(winter)) return winter;
  return midnight + 3600;
}

inline ParentalControlsStatus evaluateParentalControls(ParentalControlsSettings settings, time_t utc) {
  if (settings.manualLock) return {true, 0};
  if (!settings.scheduleEnabled || !settings.valid()) return {};
  if (utc <= 0) return {true, 0}; // A saved schedule requires a trusted clock.

  constexpr time_t day = 86400;
  time_t local = utc + (berlinSummerTime(utc) ? 7200 : 3600);
  time_t today = local - local % day;
  for (time_t date = today - day; date <= today + day; date += day) {
    time_t start = berlinScheduleTime(date, settings.start);
    time_t end = berlinScheduleTime(date + (settings.end < settings.start ? day : 0), settings.end);
    if (start >= end || utc >= end) continue;
    if (utc >= start) return {true, 0};
    for (int warning : {15, 5, 1}) {
      time_t seconds = start - utc;
      if (seconds <= warning * 60 && seconds > warning * 60 - 10) return {false, warning};
    }
    return {};
  }
  return {};
}
} // namespace leap
