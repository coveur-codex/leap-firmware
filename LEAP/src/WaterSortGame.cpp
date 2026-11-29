#include "WaterSortGame.h"
#include "AccentColor.h"
#include "DisplayText.h"
#include <Arduino_GFX_Library.h>
#include <Preferences.h>
#include <cmath>
#include <cstdio>

namespace leap {
using namespace water_sort;
namespace {
constexpr const char *SaveKeys[] = {"water-easy", "water-mid", "water-hard"};
constexpr const char *Names[] = {"Leicht", "Mittel", "Knifflig"};
constexpr const char *Actions[] = {"Weiterspielen", "Zug zurück", "Runde neu starten", "Schwierigkeit wählen"};
constexpr uint16_t Background = 0x10e5, Panel = 0x212a, Light = 0xffdf, Muted = 0xbdf7;
constexpr uint16_t Glass = 0x7cf5, WaterColors[] = {0, 0x459f, 0xfcc4, 0x66a9, 0xde5e, 0xff27};
constexpr uint16_t Cork = 0xd4aa, CorkLight = 0xfdf1, Error = 0xfa69;
constexpr int BaseY = 83, BaseMouthY = BaseY - 34, LayerPixels = 12;

void text(Arduino_GFX &gfx, int x, int y, const char *value, uint16_t color = Light) {
  gfx.setTextSize(1);
  gfx.setTextColor(color);
  gfx.setCursor(x, y);
  printDisplayText(gfx, value);
}

void tile(Arduino_GFX &gfx, int x, int y, int width, const char *label, bool selected, uint16_t accent) {
  const uint16_t fill = selected ? accent : Panel;
  gfx.fillRoundRect(x, y, width, 19, 4, fill);
  text(gfx, x + 8, y + 6, label, selected ? contrastInk(fill) : Light);
}

struct Point { int x, y; };

struct Pose {
  float x, y, sine = 0, cosine = 1;

  Point at(int px, int py) const {
    return {int(std::lround(x + px * cosine - py * sine)),
            int(std::lround(y + px * sine + py * cosine))};
  }
};

void line(Arduino_GFX &gfx, Point a, Point b, uint16_t color) {
  gfx.drawLine(a.x, a.y, b.x, b.y, color);
}

void quad(Arduino_GFX &gfx, Point a, Point b, Point c, Point d, uint16_t color) {
  gfx.fillTriangle(a.x, a.y, b.x, b.y, c.x, c.y, color);
  gfx.fillTriangle(a.x, a.y, c.x, c.y, d.x, d.y, color);
}

void rectangle(Arduino_GFX &gfx, const Pose &pose, int x1, int y1, int x2, int y2, uint16_t color) {
  quad(gfx, pose.at(x1, y1), pose.at(x2, y1), pose.at(x2, y2), pose.at(x1, y2), color);
}

void bottle(Arduino_GFX &gfx, const Pose &pose, uint16_t layers, int fluidPixels, uint16_t rim) {
  rectangle(gfx, pose, -15, -21, 15, 32, Background);
  rectangle(gfx, pose, -8, -33, 8, -21, Background);
  quad(gfx, pose.at(-8, -29), pose.at(8, -29), pose.at(15, -21), pose.at(-15, -21), Background);
  for (int slot = 0; slot < Capacity && fluidPixels > slot * LayerPixels; ++slot) {
    const uint8_t color = layer(layers, slot);
    const int pixels = std::min(fluidPixels - slot * LayerPixels, LayerPixels);
    const int bottom = 29 - slot * LayerPixels;
    rectangle(gfx, pose, -12, bottom - pixels + 1, 12, bottom, WaterColors[color]);
    if (pixels >= 7) {
      const int y = bottom - 4;
      const uint16_t ink = contrastInk(WaterColors[color]);
      // The dot count identifies the color even on a grayscale display.
      for (int mark = 0; mark < color; ++mark) {
        const int x = 4 * mark - 2 * (color - 1);
        line(gfx, pose.at(x, y), pose.at(x, y + 1), ink);
      }
    }
  }
  constexpr Point Outline[] = {{-8,-34}, {8,-34}, {8,-28}, {15,-21}, {15,27}, {12,32},
                                {-12,32}, {-15,27}, {-15,-21}, {-8,-28}, {-8,-34}};
  for (size_t i = 1; i < sizeof(Outline) / sizeof(*Outline); ++i)
    line(gfx, pose.at(Outline[i - 1].x, Outline[i - 1].y), pose.at(Outline[i].x, Outline[i].y), rim);
  line(gfx, pose.at(-4, -24), pose.at(-10, -18), Glass);
  line(gfx, pose.at(-10, -18), pose.at(-10, -9), Glass);
}

void stopper(Arduino_GFX &gfx, int x, int y) {
  gfx.fillRoundRect(x - 9, y - 7, 19, 8, 2, Cork);
  gfx.drawFastHLine(x - 6, y - 5, 13, CorkLight);
  gfx.drawPixel(x - 3, y - 2, Background);
  gfx.drawPixel(x + 4, y - 3, Background);
}
} // namespace

void WaterSortGame::load(Preferences &prefs) {
  for (int i = 0; i < DifficultyCount; ++i) {
    progress[i].loadRound(i, 0);
    uint8_t data[Progress::SaveSize];
    if (prefs.getBytesLength(SaveKeys[i]) == sizeof(data) &&
        prefs.getBytes(SaveKeys[i], data, sizeof(data)) == sizeof(data))
      progress[i].decode(i, data, sizeof(data));
  }
}

void WaterSortGame::save(Preferences &prefs, uint32_t now) {
  for (int i = 0; i < DifficultyCount; ++i) {
    if (!dirty[i])
      continue;
    uint8_t data[Progress::SaveSize];
    progress[i].encode(data);
    dirty[i] = prefs.putBytes(SaveKeys[i], data, sizeof(data)) != sizeof(data);
  }
  savedAt = now;
}

void WaterSortGame::open() {
  screen = Screen::Difficulty;
  animatingPour = invalid = false;
}

void WaterSortGame::close(Preferences &prefs, uint32_t now) {
  save(prefs, now);
  open();
}

void WaterSortGame::resume() {
  screen = current().round == RoundsPerDifficulty ? Screen::Finished : Screen::Play;
  focus = 0;
  source = -1;
  invalid = false;
}

void WaterSortGame::tick(Preferences &prefs, uint32_t now) {
  if (invalid && elapsed(now, invalidAt, 280))
    invalid = false;
  if (animatingPour && elapsed(now, pourAt, madeCork ? CorkMs : PourMs)) {
    animatingPour = false;
    if (wonRound)
      screen = Screen::Solved;
  }
  if (elapsed(now, savedAt, 5000) && std::any_of(dirty, dirty + DifficultyCount, [](bool value) { return value; }))
    save(prefs, now);
}

bool WaterSortGame::input(const InputEvent &event, Preferences &prefs, uint32_t now) {
  const Key key = event.key;
  if (!event.right) {
    if (key != Key::Center)
      return false;
    if (screen == Screen::Difficulty)
      return true;
    source = -1;
    if (screen == Screen::Pause || screen == Screen::Restart) {
      screen = Screen::Play;
      invalid = false;
    } else
      open();
    return false;
  }
  const int vertical = (key == Key::Down) - (key == Key::Up);
  const int horizontal = (key == Key::Right) - (key == Key::Left);
  const bool confirm = key == Key::Center;
  auto &run = progress[difficulty];

  switch (screen) {
  case Screen::Difficulty:
    difficulty = std::clamp(difficulty + vertical + horizontal, 0, DifficultyCount - 1);
    if (confirm)
      resume();
    break;
  case Screen::Finished:
    if (confirm)
      open();
    break;
  case Screen::Solved:
    if (confirm)
      resume();
    break;
  case Screen::Pause:
    option = std::clamp(option + vertical, 0, 3);
    if (confirm) {
      if (option == 3)
        open();
      else if (option == 2) {
        screen = Screen::Restart;
        option = 0;
      } else if (option != 1 || run.undo()) {
        screen = Screen::Play;
        if (option == 1) {
          dirty[difficulty] = true;
          save(prefs, now);
        }
      }
    }
    break;
  case Screen::Restart:
    option = std::clamp(option + horizontal + vertical, 0, 1);
    if (confirm) {
      if (option) {
        run.loadRound(difficulty, run.round);
        dirty[difficulty] = true;
        save(prefs, now);
        resume();
      } else {
        screen = Screen::Pause;
        option = 2;
      }
    }
    break;
  case Screen::Play:
    if (animatingPour || (event.repeated && vertical))
      break;
    if (horizontal) {
      focus = std::clamp(focus + horizontal, 0, run.board.count - 1);
      invalid = false;
    } else if (confirm) {
      screen = Screen::Pause;
      option = 0;
      source = -1;
      invalid = false;
    } else if (key == Key::Up) {
      if (source >= 0)
        source = -1;
      else if (run.board.bottles[focus] && !corked(run.board.bottles[focus]))
        source = focus;
      invalid = false;
    } else if (key == Key::Down && source >= 0) {
      amount = pourAmount(run.board, source, focus);
      if (!amount) {
        invalid = true;
        invalidAt = now;
        break;
      }
      from = source;
      to = focus;
      source = -1;
      before = run.board;
      run.pour(from, to);
      after = run.board;
      wonRound = solved(after);
      madeCork = corked(after.bottles[to]);
      if (wonRound) {
        if (run.round + 1 < RoundsPerDifficulty)
          run.loadRound(difficulty, run.round + 1);
        else {
          ++run.round;
          run.undoCount = 0;
        }
      }
      invalid = false;
      animatingPour = true;
      pourAt = now;
      dirty[difficulty] = true;
      save(prefs, now);
    }
    break;
  }
  return false;
}

void WaterSortGame::draw(Arduino_GFX &gfx, int left, uint16_t accent, uint32_t now) const {
  gfx.setFont(nullptr);
  const int edge = left - 8;
  const int width = hw::Width - edge;
  gfx.fillRect(edge, 0, width, hw::Height, Background);
  text(gfx, left, 8, "Kipp & Kork", accent);
  gfx.fillRect(edge, 124, width, hw::Height - 124, Panel);
  if (dirty[difficulty])
    text(gfx, hw::Width - 82, 129, "Speichern...", Muted);
  else if (screen != Screen::Pause && screen != Screen::Restart)
    text(gfx, hw::Width - 82, 129, "L OK: zurück", Muted);

  char label[48];
  if (screen == Screen::Difficulty) {
    for (int i = 0; i < DifficultyCount; ++i) {
      const auto &run = progress[i];
      if (run.round == RoundsPerDifficulty)
        snprintf(label, sizeof(label), "%s  |  Alle %d Runden geschafft", Names[i], RoundsPerDifficulty);
      else
        snprintf(label, sizeof(label), "%s  |  Runde %d / %d", Names[i], run.round + 1, RoundsPerDifficulty);
      tile(gfx, left, 29 + i * 26, 242, label, i == difficulty, accent);
    }
    text(gfx, left, 129, "R Hoch/Runter: wählen   R OK: spielen");
    return;
  }
  if (screen == Screen::Finished) {
    snprintf(label, sizeof(label), "Alle %d Runden geschafft!", RoundsPerDifficulty);
    text(gfx, left, 52, label);
    text(gfx, left, 129, "R OK: Schwierigkeit wählen");
    return;
  }
  if (screen == Screen::Pause) {
    for (int i = 0; i < 4; ++i)
      tile(gfx, left, 24 + i * 24, 180, Actions[i], i == option, accent);
    if (!current().undoCount && option == 1)
      text(gfx, left + 192, 54, "Kein Zug zum Zurücknehmen", Muted);
    text(gfx, left, 129, "R Hoch/Runter: wählen   R OK: bestätigen");
    return;
  }
  if (screen == Screen::Restart) {
    text(gfx, left, 34, "Diese Runde von vorn beginnen?");
    tile(gfx, left, 60, 90, "Nein", option == 0, accent);
    tile(gfx, left + 100, 60, 90, "Ja", option == 1, accent);
    text(gfx, left, 129, "R Links/Rechts: wählen   R OK: bestätigen");
    return;
  }

  const bool success = screen == Screen::Solved;
  const bool finishing = success || (animatingPour && wonRound);
  const int displayedRound = finishing ? current().round : current().round + 1;
  snprintf(label, sizeof(label), "%s  |  Runde %d/%d", Names[difficulty], displayedRound, RoundsPerDifficulty);
  text(gfx, hw::Width - 153, 8, label, Muted);

  if (!animatingPour && !success && difficulty == 0 && !current().round && !current().undoCount)
    text(gfx, left, 24, source < 0 ? "Hebe eine gefüllte Flasche an."
                                   : "Wähle eine der leeren Flaschen.", Muted);

  const uint32_t animationMs = now - pourAt;
  const bool moving = animatingPour && animationMs < PourMs;
  const Board &board = (animatingPour || success) ? after : current().board;
  const int spacing = std::min(65, (width - 16) / board.count);
  const auto bottleX = [&](int index) { return edge + (width - spacing * (board.count - 1)) / 2 + index * spacing; };
  const int targetX = bottleX(to);
  const int transferred = moving
      ? int(amount * LayerPixels * std::clamp(float(int(animationMs) - int(ApproachMs)) / (FillMs - ApproachMs), 0.0f, 1.0f))
      : 0;

  for (int i = 0; i < board.count; ++i) {
    const int x = bottleX(i);
    gfx.fillRoundRect(x - 19, 116, 39, 4, 2, Panel);
    if (!success && i == focus)
      gfx.drawFastHLine(x - 15, 120, 31, Light);
    if (moving && i == from)
      continue;

    const bool lifted = !animatingPour && i == source;
    const int selectedY = BaseY - (lifted ? 9 : 0);
    const int wobble = invalid && i == focus ? ((now - invalidAt) / 40 % 2 ? 3 : -3) : 0;
    const uint16_t layers = board.bottles[i];
    int pixels = height(layers) * LayerPixels;
    const bool settling = animatingPour && i == to;
    if (moving && settling)
      pixels = height(before.bottles[i]) * LayerPixels + transferred;
    uint16_t rim = Glass;
    if (lifted || (!animatingPour && pourAmount(board, source, i)))
      rim = accent;
    if (invalid && i == focus)
      rim = Error;
    bottle(gfx, {float(x + wobble), float(selectedY)}, layers, pixels, rim);

    if (corked(layers) && !(settling && moving)) {
      const int bounce = settling && animationMs < CorkMs
          ? int((CorkMs - animationMs) * 17 / (CorkMs - PourMs)) : 0;
      stopper(gfx, x + wobble, BaseMouthY - bounce);
    }
  }

  if (moving) {
    const float raised = animationMs < ApproachMs ? float(animationMs) / ApproachMs
                         : animationMs <= FillMs ? 1.0f
                         : float(PourMs - animationMs) / (PourMs - FillMs);
    const float angle = (to > from ? 1.15f : -1.15f) * raised;
    const float sine = std::sin(angle), cosine = std::cos(angle);
    const float mouthX = bottleX(from) + (targetX - bottleX(from)) * raised;
    const float mouthY = BaseMouthY - (animationMs < ApproachMs ? 9.0f + 17.0f * raised : 26.0f * raised);
    const Pose held{mouthX - 34 * sine, mouthY + 34 * cosine, sine, cosine};
    const uint16_t layers = before.bottles[from];
    if (animationMs >= ApproachMs && animationMs < FillMs) {
      const uint16_t stream = WaterColors[layer(layers, height(layers) - 1)];
      gfx.drawLine(targetX - 1, int(mouthY), targetX, BaseMouthY + 5, stream);
      gfx.drawLine(targetX, int(mouthY), targetX + 1, BaseMouthY + 5, stream);
    }
    bottle(gfx, held, layers, height(layers) * LayerPixels - transferred, accent);
  }

  const char *hint = "Hoch: Flasche anheben   R OK: Menü";
  if (success)
    hint = "Geschafft!  R OK: weiter";
  else if (animatingPour)
    hint = madeCork && !moving ? "Korken drauf!" : "Wasser fließt...";
  else if (invalid)
    hint = "Hier passt das Wasser nicht hinein";
  else if (source >= 0)
    hint = "Links/Rechts: Ziel   Runter: gießen";
  text(gfx, left, 129, hint);
}
} // namespace leap
