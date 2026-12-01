#include "Roulette.h"
#include "AccentColor.h"
#include "DisplayText.h"
#include <Preferences.h>
#include <algorithm>
#include <iterator>

namespace leap {
namespace {
constexpr int Wheel[] = {0, 32, 15, 19, 4, 21, 2, 25, 17, 34, 6, 27, 13, 36, 11, 30, 8, 23, 10,
                         5, 24, 16, 33, 1, 20, 14, 31, 9, 22, 18, 29, 7, 28, 12, 35, 3, 26};
constexpr uint16_t Green = 0x0549, Red = 0xa945, Black = 0x18e4, Felt = 0x0329;
constexpr uint16_t Gold = 0xf64c, White = 0xffff, Background = 0x0945, SoloChip = 0xfdb3;
constexpr uint32_t SpinMs = 2200;

uint16_t pocketColor(int number) {
  return number == 0 ? Green : rouletteRed(number) ? Red : Black;
}

void text(Arduino_GFX &gfx, int x, int y, const char *label, uint16_t color = White, int size = 1) {
  gfx.setTextSize(size);
  gfx.setTextColor(color);
  gfx.setCursor(x, y);
  printDisplayText(gfx, label);
}

void integer(Arduino_GFX &gfx, int x, int y, int value, uint16_t color = White, int size = 1) {
  char label[12];
  snprintf(label, sizeof(label), "%d", value);
  text(gfx, x, y, label, color, size);
}

int horizontalLimit(int row) {
  return row < 3 ? 13 : row == 3 ? 2 : 5;
}
} // namespace

bool rouletteRed(int number) {
  constexpr int numbers[] = {1, 3, 5, 7, 9, 12, 14, 16, 18, 19, 21, 23, 25, 27, 30, 32, 34, 36};
  return std::find(std::begin(numbers), std::end(numbers), number) != std::end(numbers);
}

int rouletteMultiplier(int field, int number) {
  if (field <= 36)
    return number == field ? 36 : 0;
  if (number == 0)
    return 0;
  if (field <= 39)
    return (number - 1) % 3 == field - 37 ? 3 : 0;
  if (field <= 42)
    return (number - 1) / 12 == field - 40 ? 3 : 0;
  const bool wins[] = {number <= 18, number % 2 == 0, rouletteRed(number),
                       !rouletteRed(number), number % 2 != 0, number >= 19};
  return wins[field - 43] ? 2 : 0;
}

void RouletteGame::begin(Preferences &prefs) {
  balance = std::clamp<int32_t>(prefs.getInt("roulette-solo", RouletteStart), 0, RouletteMaximum);
}

bool RouletteGame::save(Preferences &prefs, int value) {
  saveFailed = prefs.putInt("roulette-solo", value) != sizeof(int32_t);
  if (!saveFailed)
    balance = value;
  return !saveFailed;
}

void RouletteGame::clearBets() {
  std::fill(std::begin(localBets), std::end(localBets), 0);
  betCount = stake = 0;
}

void RouletteGame::start() {
  mode = Mode::Menu;
  option = payout = 0;
  x = 1;
  y = 0;
  chip = 2;
  number = -1;
  spinning = saveFailed = false;
  clearBets();
}

void RouletteGame::close() {
  if (mode == Mode::Online)
    closeRouletteNetwork();
  mode = Mode::Menu;
}

void RouletteGame::startSpin(int result, uint32_t now) {
  number = result;
  spinningAt = now;
  spinning = true;
}

void RouletteGame::tick(uint32_t now) {
  const uint32_t previousRound = table.round;
  if (mode == Mode::Online && pollRouletteNetwork(table)) {
    receivedAt = now;
    if (table.phase == RoulettePhase::Result && (number == -1 || previousRound != table.round)) {
      if (table.remaining > 5000)
        startSpin(table.number, now - (7000 - table.remaining));
      else {
        number = table.number;
        spinning = false;
      }
    } else if (table.phase != RoulettePhase::Result && table.online) {
      number = -1;
      spinning = false;
    }
  }
  if (spinning && now - spinningAt >= SpinMs) {
    spinning = false;
    if (mode == Mode::Solo)
      clearBets();
  }
}

int RouletteGame::field() const {
  if (y == 3)
    return 40 + x;
  if (y == 4)
    return 43 + x;
  if (x == 0)
    return 0;
  if (x == 13)
    return 39 - y;
  return 3 * x - y;
}

bool RouletteGame::input(const InputEvent &event, Preferences &prefs, uint32_t now) {
  const Key key = event.key;
  if (event.longPress)
    return false;
  if (mode == Mode::Menu) {
    if (!event.right)
      return key == Key::Center;
    if (key == Key::Up || key == Key::Down)
      option = std::clamp(option + (key == Key::Down ? 1 : -1), 0, 2);
    if (key == Key::Center) {
      if (option == 0)
        mode = Mode::Solo;
      else if (option == 1) {
        mode = Mode::Online;
        table = RouletteSnapshot{};
        if (!startRouletteNetwork())
          table.phase = RoulettePhase::Failed;
      } else {
        mode = Mode::Reset;
        resetYes = false;
      }
    }
    return false;
  }
  if (mode == Mode::Reset) {
    if (!event.right && key == Key::Center)
      mode = Mode::Menu;
    if (event.right && (key == Key::Left || key == Key::Right))
      resetYes = key == Key::Right;
    if (event.right && key == Key::Center && (!resetYes || save(prefs, RouletteStart)))
      mode = Mode::Menu;
    return false;
  }
  if (!event.right && key == Key::Center) {
    close();
    start();
    return false;
  }
  if (spinning)
    return false;
  if (event.right && key != Key::Center) {
    if (key == Key::Up || key == Key::Down) {
      const int previous = y;
      y = std::clamp(y + (key == Key::Down ? 1 : -1), 0, 4);
      if (previous != y) {
        if (previous < 3 && y == 3)
          x = std::clamp((x - 1) / 4, 0, 2);
        else if (previous == 3 && y < 3)
          x = 4 * x + 2;
        else if (y == 4)
          x *= 2;
        else if (previous == 4)
          x /= 2;
      }
    } else {
      x = std::clamp(x + (key == Key::Right ? 1 : -1), 0, horizontalLimit(y));
    }
    return false;
  }
  if (!event.right && (key == Key::Left || key == Key::Right)) {
    chip = std::clamp(chip + (key == Key::Right ? 1 : -1), 0, 4);
    return false;
  }
  const int amount = RouletteChips[chip];
  if (mode == Mode::Online) {
    if (table.phase == RoulettePhase::Failed && event.right && key == Key::Center) {
      close();
      start();
    } else if (table.online && table.phase == RoulettePhase::Betting && table.me >= 0 &&
               !table.players[table.me].ready) {
      if (event.right)
        sendRouletteCommand(RouletteAction::Bet, table.round, field(), amount);
      else if (key == Key::Down)
        sendRouletteCommand(RouletteAction::Undo, table.round);
      else if (key == Key::Up)
        sendRouletteCommand(RouletteAction::Ready, table.round);
    }
    return false;
  }
  if (event.right && betCount < 64 && amount <= balance - stake) {
    const int target = field();
    history[betCount++] = Bet{uint8_t(target), uint8_t(amount)};
    localBets[target] += amount;
    stake += amount;
  } else if (!event.right && key == Key::Down && betCount) {
    const Bet bet = history[--betCount];
    localBets[bet.field] -= bet.amount;
    stake -= bet.amount;
  } else if (!event.right && key == Key::Up && stake) {
    uint32_t random;
    do { random = esp_random(); } while (random >= UINT32_MAX - UINT32_MAX % 37);
    const int result = random % 37;
    int returned = 0;
    for (int target = 0; target < RouletteFields; ++target)
      returned += localBets[target] * rouletteMultiplier(target, result);
    returned = std::min(RouletteMaximum - (balance - stake), returned);
    if (save(prefs, balance - stake + returned)) {
      payout = returned;
      startSpin(result, now);
    }
  }
  return false;
}

void RouletteGame::drawWheel(Arduino_GFX &gfx, uint32_t now) const {
  int index = 0;
  if (number >= 0)
    index = std::find(std::begin(Wheel), std::end(Wheel), number) - std::begin(Wheel);
  if (spinning) {
    const float remaining = std::max(0.0f, 1.0f - float(now - spinningAt) / SpinMs);
    index = (index + 111 - int(100 * remaining * remaining)) % 37;
  }
  gfx.fillRect(0, 7, 64, 117, 0x21c8);
  for (int row = -2; row <= 2; ++row) {
    const int pocket = Wheel[(index + row + 37) % 37];
    const int left = row * row * 5;
    const int y = 57 + row * 19;
    gfx.fillRoundRect(0, y, 52 - left, 18, 4, pocketColor(pocket));
    integer(gfx, 29 - left, y + 5, pocket);
  }
  gfx.drawLine(56, 61, 50, 66, Gold);
  gfx.drawLine(50, 66, 56, 71, Gold);
  if (spinning || number >= 0)
    gfx.fillCircle(43, 66, 3, White);
  if (number >= 0 && !spinning) {
    gfx.fillRoundRect(7, 112, 47, 21, 4, pocketColor(number));
    integer(gfx, number >= 10 ? 18 : 24, 115, number, White, 2);
  }
}

void RouletteGame::draw(Arduino_GFX &gfx, uint16_t accent, uint32_t now) const {
  gfx.fillScreen(Background);
  drawWheel(gfx, now);
  if (mode == Mode::Menu || mode == Mode::Reset) {
    text(gfx, 84, 11, "Roulette", Gold, 2);
    if (mode == Mode::Reset) {
      text(gfx, 84, 42, "Solo-Guthaben auf 1000 Chips zurücksetzen?");
      text(gfx, 84, 67, resetYes ? "  Nein     > Ja" : "> Nein       Ja");
      if (saveFailed)
        text(gfx, 84, 87, "Speichern fehlgeschlagen", Gold);
      text(gfx, 84, 119, "R: wählen / OK    L OK: zurück");
    } else {
      const char *labels[] = {"Einzelspieler", "Multiplayer", "Solo-Guthaben zurücksetzen"};
      for (int i = 0; i < 3; ++i) {
        if (i == option)
          gfx.fillRoundRect(80, 36 + i * 22, 214, 18, 4, accent);
        text(gfx, 86, 41 + i * 22, labels[i], i == option ? contrastInk(accent) : White);
      }
      integer(gfx, 323, 45, balance, Gold);
      text(gfx, 323, 59, "Solo-Chips");
      text(gfx, 84, 119, "R: wählen / OK    L OK: Spiele");
    }
    return;
  }

  const bool online = mode == Mode::Online;
  const bool ready = online && table.me >= 0 && table.players[table.me].ready;
  const uint16_t chipColor = online && table.me >= 0 ? table.players[table.me].color : SoloChip;
  const int available = online ? table.balance : balance - (spinning ? 0 : stake);
  gfx.fillRoundRect(66, 6, 299, 112, 4, Felt);
  for (int row = 0; row < 5; ++row) {
    for (int col = 0; col <= horizontalLimit(row); ++col) {
      if (col == 0 && row > 0 && row < 3)
        continue;
      const int target = row == 3 ? 40 + col : row == 4 ? 43 + col :
                         col == 0 ? 0 : col == 13 ? 39 - row : 3 * col - row;
      const int w = row < 3 ? 21 : row == 3 ? 91 : 45;
      const int left = 69 + (row < 3 ? col * w : 21 + col * w);
      const int top = 9 + row * 21;
      const int h = target == 0 ? 62 : 20;
      const bool selected = col == x && (row == y || (target == 0 && y < 3));
      const uint16_t fill = target <= 36 ? pocketColor(target) : target == 45 ? Red : target == 46 ? Black : Green;
      gfx.fillRect(left, top, w - 1, h, fill);
      if (selected)
        gfx.drawRect(left, top, w - 1, h, Gold);
      if (target <= 36)
        integer(gfx, left + (target < 10 ? 7 : 4), top + (target == 0 ? 25 : 2), target);
      else if (target <= 39)
        text(gfx, left + 1, top + 2, "2:1");
      else {
        const char *labels[] = {"1-12", "13-24", "25-36", "1-18", "Gerade", "Rot", "Schwarz", "Unger.", "19-36"};
        text(gfx, left + 3, top + 2, labels[target - 40]);
      }
      if (!online && localBets[target]) {
        gfx.fillRect(left + 1, top + h - 9, w - 3, 8, chipColor);
        if (localBets[target] < 1000 || w > 26)
          integer(gfx, left + 2, top + h - 9, localBets[target], contrastInk(chipColor));
      }
      if (online) {
        for (int player = 0; player < table.count; ++player) {
          if (table.players[player].bets[target])
            gfx.fillRect(left + 2 + player * 4, top + h - 7, 3, 5, table.players[player].color);
        }
      }
    }
  }

  text(gfx, 372, 7, online ? "Bank" : "Solo", Gold);
  if (!online || table.me >= 0)
    integer(gfx, 372, 20, available);
  for (int denomination = 0; denomination < 5; ++denomination) {
    const int top = 34 + 14 * denomination;
    if (denomination == chip)
      gfx.drawRect(367, top - 1, 54, 13, Gold);
    gfx.fillRoundRect(372, top, 36, 11, 5, chipColor);
    integer(gfx, 378, top + 2, RouletteChips[denomination], contrastInk(chipColor));
  }
  if (online) {
    for (int i = 0; i < table.count; ++i) {
      const int left = 68 + i * 73;
      gfx.fillRect(left, 122, 5, 7, table.players[i].color);
      char label[13];
      const int amount = table.players[i].bets[field()];
      if (amount)
        snprintf(label, sizeof(label), "%.5s %d", table.players[i].name, amount);
      else
        snprintf(label, sizeof(label), "%.8s%s", table.players[i].name, table.players[i].ready ? "*" : "");
      text(gfx, left + 8, 122, label);
    }
  }
  if (!online || table.me >= 0) {
    const int selected = online ? table.players[table.me].bets[field()] : localBets[field()];
    text(gfx, 369, 110, "Feld");
    integer(gfx, 369, 122, selected, Gold);
  }
  char status[58];
  if (online && !table.online)
    snprintf(status, sizeof(status), "%s", table.phase == RoulettePhase::Failed ?
             "Server nicht erreichbar. R OK: zurück" : "Verbinde mit Home Server …");
  else if (online && table.me < 0)
    snprintf(status, sizeof(status), "Tisch voll. Warte auf einen Platz.");
  else if (online && table.phase == RoulettePhase::Lobby)
    snprintf(status, sizeof(status), "Warte auf weitere LEAPs. L OK: zurück");
  else if (spinning)
    snprintf(status, sizeof(status), "Die Kugel rollt …");
  else if (online && table.phase == RoulettePhase::Result)
    snprintf(status, sizeof(status), "Letzte Auszahlung %d", table.payout);
  else if (saveFailed)
    snprintf(status, sizeof(status), "Speichern fehlgeschlagen. L hoch: erneut");
  else if (online && table.error[0])
    snprintf(status, sizeof(status), "%s", table.error[0] == 'b' ? "Zu wenig Guthaben." : "Einsatz nicht möglich.");
  else if (online || stake || number < 0) {
    const uint32_t passed = now - receivedAt;
    if (online)
      snprintf(status, sizeof(status), "%lus  %s", (unsigned long)
               (passed < table.remaining ? (table.remaining - passed + 999) / 1000 : 0),
               ready ? "Bereit. Warte auf Mitspieler." :
               "R OK setzen | L <> Chips, v zurück, ^ bereit");
    else
      snprintf(status, sizeof(status), "Einsatz %d | L hoch: drehen | R OK: setzen", stake);
  } else
    snprintf(status, sizeof(status), "Auszahlung %d | R OK: neu setzen", payout);
  text(gfx, 68, 132, status);
  if (!online && !spinning && !saveFailed)
    text(gfx, 68, 121, "L links/rechts: Chip    L runter: rückgängig");
}
} // namespace leap
