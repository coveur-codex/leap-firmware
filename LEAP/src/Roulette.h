#pragma once
#include "Input.h"
#include <Arduino_GFX_Library.h>

class Preferences;

namespace leap {
constexpr int RouletteFields = 49;
constexpr int RouletteStart = 1000;
constexpr int RouletteMaximum = 999999;
constexpr int RouletteChips[] = {1, 5, 10, 25, 100};

bool rouletteRed(int number);
int rouletteMultiplier(int field, int number);

enum class RouletteAction : uint8_t { Sync, Bet, Undo, Ready, Leave };
enum class RoulettePhase : uint8_t { Connecting, Lobby, Betting, Result, Failed };

struct RoulettePlayer {
  char name[101]{};
  uint16_t color = 0;
  bool ready = false;
  uint16_t bets[RouletteFields]{};
};

struct RouletteSnapshot {
  uint32_t generation = 0, round = 0, remaining = 0, seq = 0;
  int balance = 0, stake = 0, payout = 0, number = -1;
  int8_t me = -1;
  uint8_t count = 0;
  RoulettePhase phase = RoulettePhase::Connecting;
  bool online = false;
  char error[12]{};
  RoulettePlayer players[4];
};

class RouletteGame {
  enum class Mode { Menu, Solo, Online, Reset };
  Mode mode = Mode::Menu;
  RouletteSnapshot table;
  uint16_t localBets[RouletteFields]{};
  struct Bet { uint8_t field, amount; };
  Bet history[64]{};
  int betCount = 0, stake = 0, payout = 0, balance = RouletteStart;
  int option = 0, x = 1, y = 0, chip = 2, number = -1;
  uint32_t spinningAt = 0, receivedAt = 0;
  bool spinning = false, resetYes = false, saveFailed = false;
  int field() const;
  void clearBets();
  bool save(Preferences &prefs, int value);
  void startSpin(int result, uint32_t now);
  void drawWheel(Arduino_GFX &gfx, uint32_t now) const;

public:
  void begin(Preferences &prefs);
  void start();
  void close();
  void tick(uint32_t now);
  bool input(const InputEvent &event, Preferences &prefs, uint32_t now);
  void draw(Arduino_GFX &gfx, uint16_t accent, uint32_t now) const;
};

bool startRouletteNetwork();
void closeRouletteNetwork();
bool pollRouletteNetwork(RouletteSnapshot &out);
void sendRouletteCommand(RouletteAction action, uint32_t round, uint8_t field = 0, uint8_t amount = 0);
} // namespace leap
