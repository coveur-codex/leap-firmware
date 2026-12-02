#include "ParentalControls.h"
#include <cassert>

using namespace leap;

int main() {
  ParentalControlsSettings settings;
  assert(!evaluateParentalControls(settings, 0).locked);
  settings.scheduleEnabled = true;
  assert(evaluateParentalControls(settings, 0).locked);

  const auto winterStart = utcTimestamp(2026, 12, 2, 19, 0, 0);
  const auto winterEnd = utcTimestamp(2026, 12, 3, 6, 0, 0);
  const auto summerStart = utcTimestamp(2026, 7, 2, 18, 0, 0);
  const auto summerEnd = utcTimestamp(2026, 7, 3, 5, 0, 0);
  for (time_t start : {winterStart, summerStart}) {
    for (int warning : {15, 5, 1}) {
      time_t warningAt = start - warning * 60;
      assert(evaluateParentalControls(settings, warningAt - 1).warningMinutes == 0);
      auto shown = evaluateParentalControls(settings, warningAt);
      assert(!shown.locked && shown.warningMinutes == warning);
      assert(evaluateParentalControls(settings, warningAt + 9).warningMinutes == warning);
      assert(evaluateParentalControls(settings, warningAt + 10).warningMinutes == 0);
    }
    assert(!evaluateParentalControls(settings, start - 1).locked);
    assert(evaluateParentalControls(settings, start).locked);
  }
  for (time_t end : {winterEnd, summerEnd}) {
    assert(evaluateParentalControls(settings, end - 1).locked);
    assert(!evaluateParentalControls(settings, end).locked);
  }

  settings.manualLock = true;
  auto restored = ParentalControlsSettings::unpack(settings.packed());
  assert(restored.valid() && restored.scheduleEnabled && restored.manualLock);
  assert(restored.start == settings.start && restored.end == settings.end);
  assert(evaluateParentalControls(settings, winterEnd).locked);
  assert(evaluateParentalControls(settings, winterStart - 900).warningMinutes == 0);
  settings.manualLock = false;
  assert(evaluateParentalControls(settings, winterStart).locked);
  settings.scheduleEnabled = false;
  assert(!evaluateParentalControls(settings, winterStart).locked);

  // The missing 02:30 becomes 03:00 in spring. In autumn, a second 02:30
  // does not start the schedule again after the first interval has ended.
  settings = {true, false, 150, 165};
  const auto spring = utcTimestamp(2026, 3, 29, 1, 0, 0);
  assert(!evaluateParentalControls(settings, spring).locked);
  settings.end = 240;
  assert(evaluateParentalControls(settings, spring - 900).warningMinutes == 15);
  assert(evaluateParentalControls(settings, spring).locked);
  assert(!evaluateParentalControls(settings, spring + 3600).locked);

  settings.end = 165;
  const auto autumn = utcTimestamp(2026, 10, 25, 0, 30, 0);
  assert(evaluateParentalControls(settings, autumn).locked);
  assert(!evaluateParentalControls(settings, autumn + 900).locked);
  assert(!evaluateParentalControls(settings, autumn + 3600).locked);
}
