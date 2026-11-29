#pragma once
#include "Input.h"
#include "WaterSort.h"

class Arduino_GFX;
class Preferences;

namespace leap {
class WaterSortGame {
  enum class Screen { Difficulty, Play, Pause, Restart, Solved, Finished };
  static constexpr uint32_t ApproachMs = 150, FillMs = 420, PourMs = 600, CorkMs = 740;
  water_sort::Progress progress[water_sort::DifficultyCount];
  bool dirty[water_sort::DifficultyCount]{};
  uint32_t savedAt = 0;

  Screen screen = Screen::Difficulty;
  int difficulty = 0, focus = 0, source = -1, option = 0;
  bool invalid = false, animatingPour = false, madeCork = false;
  uint32_t invalidAt = 0, pourAt = 0;
  int from = 0, to = 0, amount = 0;
  bool wonRound = false;
  water_sort::Board before{}, after{};

  const water_sort::Progress &current() const { return progress[difficulty]; }
  void resume();
  void save(Preferences &prefs, uint32_t now);

public:
  void load(Preferences &prefs);
  void open();
  void close(Preferences &prefs, uint32_t now);
  // True returns control to the games list.
  bool input(const InputEvent &event, Preferences &prefs, uint32_t now);
  void tick(Preferences &prefs, uint32_t now);
  bool animating() const { return animatingPour || invalid; }
  void draw(Arduino_GFX &gfx, int left, uint16_t accent, uint32_t now) const;
};
} // namespace leap
