#include "DisplayText.h"
#include "Audio.h"
#include "Games.h"
#include "DeviceConfig.h"
#include "AccentColor.h"
#include "Motion.h"
#include "CrabJourneyDraw.h"
#include <cassert>
#include <iostream>
using namespace leap;
namespace leap {
bool startRouletteNetwork() { return false; }
void closeRouletteNetwork() {}
bool pollRouletteNetwork(RouletteSnapshot &) { return false; }
void sendRouletteCommand(RouletteAction, uint32_t, uint8_t, uint8_t) {}

DeviceSettings deviceSettings;
FourMultiplayer fourMultiplayer;
static bool fourQueued=false, fourStarted=false;
static FourSnapshot fourFrame;
static int fourClosed=0, fourCommands=0;
static bool fourRematch=false;
bool FourMultiplayer::start() { fourStarted=true; return true; }
void FourMultiplayer::close() { ++fourClosed; }
void FourMultiplayer::command(uint8_t, uint32_t, uint32_t, bool rematch) { ++fourCommands; fourRematch=rematch; }
bool FourMultiplayer::poll(FourSnapshot &out) { if (!fourQueued) return false; out=fourFrame; fourQueued=false; return true; }
PondMultiplayer pondMultiplayer;
static bool pondQueued = false, pondOpened = false;
static PondFrame pondFrame;
static std::vector<PondAction> pondActions;
bool PondMultiplayer::start() { pondOpened = true; return true; }
void PondMultiplayer::close() { pondOpened = false; online = false; }
bool PondMultiplayer::action(PondAction action, uint32_t) {
  if (!online) return false;
  pondActions.push_back(action);
  return true;
}
bool PondMultiplayer::poll(PondFrame &out) {
  if (!pondQueued) return false;
  pondQueued = false;
  out = pondFrame;
  return true;
}
RangierwerkMultiplayer rangierwerkMultiplayer;
static int onlineYards = 0;
bool RangierwerkMultiplayer::start() { ++onlineYards; return false; }
void RangierwerkMultiplayer::close() {}
bool RangierwerkMultiplayer::poll(RangierFrame &) { return false; }
void RangierwerkMultiplayer::action(RangierAction, uint32_t, uint32_t, uint32_t) {}
SnakeMultiplayer snakeMultiplayer;
static bool coopStarted=false, coopQueued=false;
static SnakeSnapshot coopFrame;
static int coopClosed=0, coopDirection=-1;
bool SnakeMultiplayer::start() { coopStarted=true; return true; }
void SnakeMultiplayer::close() { ++coopClosed; }
void SnakeMultiplayer::turn(uint8_t d, uint32_t) { coopDirection=d; }
bool SnakeMultiplayer::poll(SnakeSnapshot &out) {
  if (!coopQueued) return false;
  out=coopFrame; coopQueued=false; return true;
}
RamAllocator jsonRam;
void *RamAllocator::allocate(size_t n) {
  return malloc(n);
}
void RamAllocator::deallocate(void *p) {
  free(p);
}
void *RamAllocator::reallocate(void *p, size_t n) {
  return realloc(p, n);
}
Storage storage;
Audio audio;
Motion motion;
void Audio::tone(uint16_t, uint16_t) {}
int Motion::direction(bool) {
  return -1;
}
bool Motion::shake() {
  return false;
}
Media::~Media() {}
// Record the actual rendering request, avoiding any fake image decoding claim.
std::vector<std::string> drawn;
struct DrawRequest {
  String blob, path;
  int x, y, w, h;
  bool transparent;
};
std::vector<DrawRequest> requests;
bool imagesAvailable = true;
bool Media::draw(Arduino_GFX &, const String &blob, const String &path, int x, int y, int w, int h,
                 bool, uint16_t, bool, bool, bool transparent) {
  drawn.push_back(path);
  requests.push_back({blob, path, x, y, w, h, transparent});
  return imagesAvailable;
}
} // namespace leap
static PetState savedPet() {
  PetState p;
  auto &data = Preferences::bytes["leap-gamespet"];
  assert(data.size() == sizeof(p));
  memcpy(&p, data.data(), sizeof(p));
  return p;
}
static CrabJourneyProgress savedCrab() {
  CrabJourneyProgress progress;
  const auto &bytes = Preferences::bytes["leap-gamescrab"];
  assert(progress.decode(bytes.data(), bytes.size()));
  return progress;
}
static void testPondPost() {
  Games game;
  Arduino_GFX gfx;
  gfx.recordAll = gfx.recordTextBounds = true;
  const uint16_t color = accentColor("#000000");
  auto draw = [&] {
    gfx.rects.clear();
    gfx.text.clear();
    game.draw(gfx, 94, 10, color);
    for (const auto &r : gfx.rects)
      assert(r.x >= 86 && r.x + r.w <= 428 && r.y >= 0 && r.y + r.h <= 142);
    return gfx.text;
  };
  game.start("pfuetzenpost");
  assert(draw().find("Allein spielen") != std::string::npos);
  fakeRandom = 0;
  game.input(Key::Center);
  assert(draw().find("Du bist dran") != std::string::npos);
  fakeRandom = 0;
  game.input(Key::Center);
  assert(game.pondAnimating() && draw().find("stoppt") != std::string::npos);
  game.input(Key::Center);
  fakeNow += 700;
  game.tick();
  assert(draw().find("rollen aus") != std::string::npos);
  fakeNow += 424;
  game.tick();
  assert(draw().find("Pasch") != std::string::npos);
  game.close();
  game.start("pfuetzenpost");
  game.input(Key::Down);
  game.input(Key::Center);
  assert(pondOpened && draw().find("Homeserver") != std::string::npos);
  pondFrame.phase = PondPhase::Ready;
  std::strcpy(pondFrame.session, "0123456789abcdef0123456789abcdef");
  pondFrame.self = pondFrame.turn = 0;
  for (uint8_t i = 0; i < PondLanes; ++i)
    pondFrame.frogs[i].color = i < 2 ? color : accentColor(PondColors[i]);
  std::strcpy(pondFrame.frogs[0].name, "LangerNameMitUmlautÖ");
  pondFrame.frogs[0].human = pondFrame.frogs[1].human = true;
  pondFrame.frogs[0].connected = pondFrame.frogs[1].connected = true;
  pondQueued = pondMultiplayer.online = true;
  game.tick();
  draw();
  int darkFrogs = 0;
  for (const auto &r : gfx.rects)
    if (r.w == 15 && r.h == 8 && r.color == color)
      ++darkFrogs;
  assert(darkFrogs == 2);
  game.input(Key::Center);
  game.input(Key::Center); // Stop also works before the network round-trip completes.
  game.input(Key::Center);
  assert(pondActions == (std::vector<PondAction>{PondAction::Roll, PondAction::Stop}));
  pondMultiplayer.online = false;
  game.tick();
  assert(draw().find("WLAN") != std::string::npos);
  game.input(Key::Center);
  assert(pondActions.size() == 2);
  game.close();
  assert(!pondOpened);
}
static void testDiceGame() {
  Games game;
  Arduino_GFX gfx;
  gfx.recordAll = gfx.recordTextBounds = true;
  game.begin();
  game.start("dice");
  assert(game.isDiceGame() && game.active());
  auto press = [&](Key key, bool right = true, bool repeated = false) {
    InputEvent event{right, key, false};
    event.repeated = repeated;
    return game.diceInput(event);
  };
  auto draw = [&] {
    gfx.rects.clear();
    gfx.text.clear();
    game.draw(gfx, 94, 10, 0x0000);
    for (const auto &rect : gfx.rects)
      assert(rect.x >= 86 && rect.x + rect.w <= hw::Width &&
             rect.y >= 0 && rect.y + rect.h <= hw::Height);
    return gfx.text;
  };
  auto centeredFaces = [&] {
    std::vector<int> positions;
    for (const auto &rect : gfx.rects)
      if (rect.w == 44 && rect.h == 44)
        positions.push_back(rect.x);
    return positions;
  };
  auto pipCount = [&] {
    return std::count_if(gfx.rects.begin(), gfx.rects.end(),
                         [](const auto &rect) { return rect.w == 7 && rect.h == 7; });
  };
  assert(draw().find("W20") != std::string::npos);
  press(Key::Center);
  assert(draw().find("Wie viele W6?") != std::string::npos);
  for (int i = 0; i < 6; ++i)
    press(Key::Right);
  press(Key::Center);
  assert(draw().find("5 x W6") != std::string::npos && !game.diceAnimating());
  fakeRandom = 6;
  press(Key::Center);
  assert(game.diceAnimating() && fakeRandom == 11);
  press(Key::Center);
  assert(fakeRandom == 11);
  const uint32_t firstRoll = fakeNow;
  fakeNow = firstRoll + 800;
  game.tick();
  assert(draw().find("Summe") == std::string::npos);
  assert(centeredFaces() == std::vector<int>{107});
  fakeNow = firstRoll + 955;
  game.tick();
  draw();
  assert((centeredFaces() == std::vector<int>{107, 171}));
  fakeNow = firstRoll + 1420;
  game.tick();
  assert(!game.diceAnimating() && draw().find("Summe: 15") != std::string::npos);

  press(Key::Up);
  press(Key::Up, true, true); // Holding the direction must not toggle it again.
  press(Key::Right);
  press(Key::Right);
  press(Key::Up);
  assert(draw().find("FestFest") != std::string::npos);
  press(Key::Center);
  assert(game.diceAnimating() && fakeRandom == 14);
  draw();
  assert((centeredFaces() == std::vector<int>{107, 235}));
  fakeNow += 1110;
  game.tick();
  assert(!game.diceAnimating() && draw().find("Summe: 13") != std::string::npos);
  press(Key::Left);
  press(Key::Up);
  press(Key::Right);
  press(Key::Right);
  press(Key::Up);
  press(Key::Right);
  press(Key::Up);
  assert(draw().find("Alle fest") != std::string::npos);
  press(Key::Center);
  assert(!game.diceAnimating() && fakeRandom == 14);
  press(Key::Up);
  press(Key::Center);
  assert(game.diceAnimating() && fakeRandom == 15);
  assert(!press(Key::Center, false) && !game.diceAnimating());
  assert(draw().find("Lotti Karotti") != std::string::npos);
  assert(press(Key::Center, false));
  game.close();
  assert(!game.diceAnimating());

  DiceGame lotti;
  uint32_t now = UINT32_MAX - 400; // The first throw finishes after millis() wraps.
  lotti.input({true, Key::Down, false}, now);
  lotti.input({true, Key::Center, false}, now);
  std::array<int, 4> faces{};
  for (uint32_t card = 0; card < 48; ++card) {
    fakeRandom = 48 + card;
    lotti.input({true, Key::Center, false}, now);
    now += 800;
    lotti.tick(now);
    assert(!lotti.animating());
    gfx.rects.clear();
    gfx.text.clear();
    lotti.draw(gfx, 94, 0x06b8, now);
    const bool carrot = gfx.text.find("Karotte") != std::string::npos;
    const auto pips = pipCount();
    assert(carrot ? pips == 0 : pips >= 1 && pips <= 3);
    ++faces[carrot ? 3 : pips - 1];
  }
  assert((faces == std::array<int, 4>{24, 8, 4, 12}));
}
static void testFallBlocks() {
  Games game;
  Arduino_GFX gfx;
  gfx.recordAll = gfx.recordTextBounds = true;
  game.begin();
  game.start("fall_blocks");
  auto draw = [&] {
    gfx.rects.clear();
    gfx.text.clear();
    game.drawFallBlocks(gfx, 0x06b8);
    for (const auto &r : gfx.rects) {
      assert(r.x >= 0 && r.x + r.w <= hw::NativeWidth);
      assert(r.y >= 112 && r.y + r.h <= hw::NativeHeight);
    }
  };
  auto tileAt = [&](int x, int y) {
    return std::any_of(gfx.rects.begin(), gfx.rects.end(), [&](const auto &r) {
      return r.w == 11 && r.h == 11 && r.x == x && r.y == y;
    });
  };
  draw();
  assert(gfx.text.find("Unten Mitte: Start") != std::string::npos);
  assert(!game.fallBlocksInput({false, Key::Center, false}));
  fakeNow = 10000;
  game.tick();
  draw();
  assert(!tileAt(48, 173));

  fakeRandom = 3; // A bar makes the visible rotation and direction unambiguous.
  assert(game.fallBlocksInput({true, Key::Center, false}));
  draw();
  assert(tileAt(48, 173));
  assert(game.fallBlocksInput({true, Key::Down, false}));
  draw();
  assert(tileAt(36, 173) && !tileAt(84, 173));
  assert(game.fallBlocksInput({true, Key::Up, false}));
  draw();
  assert(tileAt(48, 173) && !tileAt(36, 173));
  assert(game.fallBlocksInput({true, Key::Left, false}));
  InputEvent repeat{true, Key::Left, false};
  repeat.repeated = true;
  assert(game.fallBlocksInput(repeat));
  draw();
  assert(tileAt(72, 161) && tileAt(72, 197));
  assert(game.fallBlocksInput({true, Key::Right, false}));
  draw();
  assert(!tileAt(72, 161) && tileAt(72, 209));
  game.heldDirections(1u << int(Key::Right));
  fakeNow += FallBlocks::SoftDropMs;
  game.tick();
  game.heldDirections(0);
  draw();
  assert(tileAt(72, 221) && !tileAt(72, 173));

  assert(game.fallBlocksInput({true, Key::Center, false}));
  draw();
  assert(tileAt(72, 389)); // Hard drop locked the bar on the bottom row.
  assert(Preferences::writes["leap-gamesfall-best"] == 0);
  Preferences::failWrites = true;
  game.close();
  assert(!game.active() && !game.fallBlocksInput({true, Key::Center, false}));
  assert(Preferences::ints["leap-gamesfall-best"] == 0);
  Preferences::failWrites = false;
  fakeNow += 5000;
  game.tick();
  assert(Preferences::ints["leap-gamesfall-best"] == 30);

  game.start("fall_blocks");
  game.fallBlocksInput({true, Key::Center, false});
  for (int i = 0; i < 20 && game.active(); ++i)
    game.fallBlocksInput({true, Key::Center, false});
  draw();
  assert(!game.active() && gfx.text.find("Spielende") != std::string::npos);
  game.fallBlocksInput({true, Key::Center, false});
  draw();
  assert(game.active() && gfx.text.find("Spielende") == std::string::npos);
  game.close();
  fakeNow = 0;
}
static void testOfflineRangierwerk() {
  Games game;
  Arduino_GFX gfx;
  gfx.recordAll = gfx.recordTextBounds = true;
  game.begin();
  game.start("rangierwerk");
  auto draw = [&] {
    gfx.rects.clear();
    gfx.text.clear();
    game.draw(gfx, 94, 10, 0x9520);
    for (const auto &r : gfx.rects) {
      assert(r.x >= 86 && r.x + r.w <= hw::Width);
      assert(r.y >= 0 && r.y + r.h <= hw::Height);
    }
  };
  draw();
  assert(gfx.text.find("10 Minuten") != std::string::npos);
  assert(gfx.text.find("Kleiner Bahnhof") != std::string::npos);
  assert(!game.rangierwerkInput({true, Key::Center, false}));
  assert(onlineYards == 0);
  game.heldDirections(0);
  game.tick();
  draw();
  assert(gfx.text.find("Geliefert 0") != std::string::npos);
  assert(!game.rangierwerkInput({false, Key::Center, false}));
  game.heldDirections(1);
  fakeNow += 250;
  game.tick();
  game.heldDirections(0);
  assert(!game.rangierwerkInput({true, Key::Center, false}));
  draw();
  assert(gfx.text.find("Kupplungen") != std::string::npos);
  assert(!game.rangierwerkInput({true, Key::Down, false}));
  game.heldDirections(0);
  fakeNow += 600000;
  game.tick();
  draw();
  assert(gfx.text.find("Feierabend!") != std::string::npos);
  assert(!game.rangierwerkInput({true, Key::Center, false}));
  game.tick();
  draw();
  assert(gfx.text.find("10:00") != std::string::npos);
  assert(!game.rangierwerkInput({false, Key::Center, true, Debouncer::LongPressMs}));
  for (int i = 0; i < 3; ++i)
    assert(!game.rangierwerkInput({true, Key::Down, false}));
  assert(game.rangierwerkInput({true, Key::Center, false}));
  game.close();
}

static void testLocalArcade() {
  Games game;
  Arduino_GFX gfx;
  gfx.recordAll = gfx.recordTextBounds = true;
  auto draw = [&] {
    gfx.rects.clear();
    gfx.text.clear();
    game.draw(gfx, 94, 10, 0x06b8);
    for (const auto &r : gfx.rects)
      assert(r.x >= 94 && r.x + r.w <= 420 && r.y >= 10 && r.y + r.h <= 132);
  };
  game.start("minesweeper");
  draw();
  assert(gfx.text.find("Minesweeper") != std::string::npos);
  game.arcadeInput({true, Key::Down, false});
  game.arcadeInput({true, Key::Center, false});
  game.arcadeInput({false, Key::Up, false});
  InputEvent repeat{false, Key::Up, false};
  repeat.repeated = true;
  game.arcadeInput(repeat);
  draw();
  assert(gfx.text.find("Minen 24") != std::string::npos);
  assert(gfx.text.find("Fahnen 1") != std::string::npos);

  game.start("breakout");
  draw();
  assert(gfx.text.find("Ball bereit") != std::string::npos);
  game.arcadeInput({true, Key::Center, false});
  game.suspendBreakout();
  draw();
  assert(gfx.text.find("Pause") != std::string::npos);
  game.arcadeInput({true, Key::Center, false});
  draw();
  assert(gfx.text.find("Pause") == std::string::npos);
  game.close();
  assert(!game.active());
}

static void testWaterSort() {
  constexpr const char *key = "leap-gameswater-easy";
  Games game;
  game.begin();
  game.start("water_sort");
  assert(game.active() && game.isWaterSort());
  auto press = [&](Key key, bool right = true, bool repeat = false) {
    InputEvent event{right, key, false};
    event.repeated = repeat;
    return game.waterSortInput(event);
  };
  auto saved = [&] {
    water_sort::Progress progress;
    const auto &bytes = Preferences::bytes[key];
    assert(progress.decode(0, bytes.data(), bytes.size()));
    return progress;
  };
  press(Key::Center); // Leicht, Runde 1.
  press(Key::Up);
  press(Key::Up, true, true);
  press(Key::Down); // Pour into self.
  assert(!Preferences::writes[key]);
  press(Key::Right);
  press(Key::Down); // Full destination.
  assert(!Preferences::writes[key]);
  press(Key::Right);
  press(Key::Down);
  assert(game.waterSortAnimating() && saved().board.bottles[2] == 0x22);
  press(Key::Down); // Animation locks the right controls.
  assert(Preferences::writes[key] == 1);
  for (int i = 0; i < 15; ++i) {
    Arduino_GFX gfx;
    gfx.recordAll = gfx.recordTextBounds = true;
    game.draw(gfx, 94, 10);
    for (const auto &rect : gfx.rects)
      assert(rect.x >= 86 && rect.x + rect.w <= 428 && rect.y >= 0 && rect.y + rect.h <= 142);
    fakeNow += 40;
    game.tick();
  }
  assert(!game.waterSortAnimating());
  press(Key::Center);
  press(Key::Down);
  press(Key::Center); // Undo.
  assert(saved().undoCount == 0 && saved().board.bottles[2] == 0);

  // A missed NVS write is retried with the current board.
  press(Key::Left);
  press(Key::Left);
  press(Key::Up);
  press(Key::Right);
  press(Key::Right);
  Preferences::failWrites = true;
  press(Key::Down);
  assert(saved().undoCount == 0);
  Preferences::failWrites = false;
  fakeNow += 5000;
  game.tick();
  assert(saved().undoCount == 1);

  // Resume in a fresh instance from the move that was written.
  game.close();
  Games reboot;
  reboot.begin();
  reboot.start("water_sort");
  auto move = [&](Key next) { reboot.waterSortInput({true, next, false}); };
  move(Key::Center);
  move(Key::Right);
  move(Key::Up);
  move(Key::Left);
  move(Key::Down); // Cork the first bottle.
  assert(saved().board.bottles[0] == 0x1111);
  fakeNow += 740;
  reboot.tick();
  move(Key::Right);
  move(Key::Right);
  move(Key::Up);
  move(Key::Left);
  move(Key::Down);
  assert(saved().round == 1 && saved().undoCount == 0);
  assert(reboot.waterSortAnimating());
  assert(!reboot.waterSortInput({false, Key::Center, false})); // Leave mid-animation.
  move(Key::Center);
  Arduino_GFX gfx;
  reboot.draw(gfx, 94, 10);
  assert(gfx.text.find("Runde 2/30") != std::string::npos);

  move(Key::Center);
  move(Key::Down);
  move(Key::Down);
  move(Key::Center); // Ask before restarting this round.
  const auto writes = Preferences::writes[key];
  move(Key::Center); // Default is "Nein".
  assert(Preferences::writes[key] == writes);
  move(Key::Center);
  move(Key::Right);
  move(Key::Center);
  assert(Preferences::writes[key] == writes + 1 && saved().round == 1);

  assert(!reboot.waterSortInput({false, Key::Center, false}));
  move(Key::Down); // Switch to Mittel without losing the Leicht checkpoint.
  move(Key::Center);
  gfx.text.clear();
  reboot.draw(gfx, 94, 10);
  assert(gfx.text.find("Mittel  |  Runde 1/30") != std::string::npos && saved().round == 1);
  assert(!reboot.waterSortInput({false, Key::Center, false}));
  assert(reboot.waterSortInput({false, Key::Center, false}));
  reboot.close();
  fakeNow = 0;
}
int main() {
  testWaterSort();
  testLocalArcade();
  testPondPost();
  testDiceGame();
  testFallBlocks();
  testOfflineRangierwerk();
  Arduino_GFX gfx;
  Games lab;
  lab.begin(); lab.start("math_lab");
  assert(lab.active() && lab.isMathLab());
  assert(!lab.mathLabInput({true, Key::Center, false}));
  assert(!lab.mathLabInput({true, Key::Center, false}));
  lab.tick(); lab.draw(gfx, 94, 10);
  assert(gfx.text.find("Wie viele?") != std::string::npos);
  assert(!lab.mathLabInput({false, Key::Center, false}));
  assert(!lab.mathLabInput({false, Key::Center, false}));
  assert(lab.mathLabInput({false, Key::Center, false}));
  lab.close(); assert(!lab.active());
  lab.start("snake"); assert(lab.isSnake() && !lab.isMathLab());
  lab.close(); gfx.text.clear();

  Games maze; maze.begin(); maze.start("tilt_maze");
  gfx.recordAll = true; maze.draw(gfx, 94, 10);
  int cells = 0;
  for (const auto &rect : gfx.rects) {
    assert(rect.x >= 94 && rect.x + rect.w <= 428);
    assert(rect.y >= 10 && rect.y + rect.h <= 132);
    if (rect.w == 11 && rect.h == 11 && (rect.color == 0x18c3 || rect.color == 0x4a69)) ++cells;
  }
  assert(cells == 189);
  gfx.rects.clear(); gfx.text.clear(); gfx.recordAll = false; maze.close();
  // Dragon Run consumes only the right switch and keeps its game-over screen active.
  Games runner;
  runner.begin(); runner.start("dragon_run");
  assert(runner.active() && runner.isDragonRun());
  assert(!runner.dragonInput({false, Key::Up, false}));
  assert(runner.dragonInput({true, Key::Up, false}));
  assert(runner.dragonInput({true, Key::Center, false}));
  fakeNow += 33; runner.tick();
  assert(Preferences::writes["leap-gamesdragon-best"] == 0);
  for (int i = 0; i < 1500 && runner.active(); ++i) { fakeNow += 33; runner.tick(); }
  assert(!runner.active());
  int dragonRecord = Preferences::ints["leap-gamesdragon-best"];
  assert(dragonRecord > 0 && Preferences::writes["leap-gamesdragon-best"] == 1);
  runner.dragonInput({true, Key::Center, false}); assert(!runner.active());
  for (int i = 0; i < 8; ++i) { fakeNow += 100; runner.tick(); }
  runner.dragonInput({true, Key::Center, false}); assert(runner.active());
  runner.close(); fakeNow += 10000; runner.tick(); assert(!runner.active());
  Games runnerReboot; runnerReboot.begin(); runnerReboot.start("dragon_run");
  gfx.text.clear(); runnerReboot.draw(gfx, 94, 10);
  char recordText[32]; snprintf(recordText, sizeof(recordText), "Best %06d", dragonRecord);
  assert(gfx.text.find(recordText) != std::string::npos);
  assert(gfx.text.find("Drachenrennen") != std::string::npos);
  runnerReboot.close();
  Preferences::ints["leap-gamesdragon-best"] = 0;
  Games runnerRetry; runnerRetry.begin(); runnerRetry.start("dragon_run");
  Preferences::failWrites = true;
  for (int i = 0; i < 1500 && runnerRetry.active(); ++i) { fakeNow += 33; runnerRetry.tick(); }
  assert(!runnerRetry.active() && Preferences::ints["leap-gamesdragon-best"] == 0);
  Preferences::failWrites = false; fakeNow += 5000; runnerRetry.tick();
  assert(Preferences::ints["leap-gamesdragon-best"] > 0);
  runnerRetry.close();
  fakeNow = 0;
  // Real integration: continuous held input, safe exit/re-entry and full-height viewport.
  fakeRandom = 42;
  Games journey;
  journey.begin();
  journey.start("crab_journey");
  CrabJourney witness;
  witness.start(1, 42);
  assert(journey.active() && journey.isCrabJourney());
  for (int i = 0; i < 1000 && !witness.complete; ++i) {
    float yy = witness.routeY(witness.x + 4);
    uint8_t mask = 8 | (witness.y < yy - 1.5f ? 2 : witness.y > yy + 1.5f ? 1 : 0);
    journey.heldDirections(mask);
    fakeNow += 40;
    journey.tick();
    witness.update(.04f, mask);
  }
  assert(witness.complete);
  assert(savedCrab().level == 2); // Persist success before the celebration finishes.
  unsigned checkpointWrites = Preferences::writes["leap-gamescrab"];
  assert(checkpointWrites == 2); // First map + next level; no writes during movement.
  Games powerCycle;
  powerCycle.begin();
  powerCycle.start("crab_journey");
  Arduino_GFX restored;
  restored.recordAll = true;
  powerCycle.draw(restored, 94, 10);
  assert(restored.text.find("Krabbenreise 2") != std::string::npos);
  CrabJourney expectedMap;
  expectedMap.start(savedCrab().level, savedCrab().seed);
  Arduino_GFX expectedFrame;
  expectedFrame.recordAll = true;
  drawCrabJourney(expectedFrame, expectedMap, 86);
  assert(restored.rects.size() == expectedFrame.rects.size());
  for (size_t i = 0; i < restored.rects.size(); ++i) {
    auto actual = restored.rects[i], expected = expectedFrame.rects[i];
    assert(actual.x == expected.x && actual.y == expected.y && actual.w == expected.w &&
           actual.h == expected.h && actual.color == expected.color);
  }
  powerCycle.close();
  Arduino_GFX journeyGfx;
  journeyGfx.recordAll = true;
  journey.draw(journeyGfx, 94, 10);
  assert(journeyGfx.text.find("Krabbenreise 1") != std::string::npos);
  // Opening the reset dialog pauses even the success timer; default confirmation cancels.
  auto checkpoint = Preferences::bytes["leap-gamescrab"];
  assert(journey.crabInput({true, Key::Center, false}));
  fakeNow += 5000;
  journey.tick();
  journeyGfx.text.clear();
  journey.draw(journeyGfx, 94, 10);
  assert(journeyGfx.text.find("Krabbenreise 1") != std::string::npos);
  assert(journeyGfx.text.find("> Nein") != std::string::npos);
  assert(journey.crabInput({true, Key::Center, false}));
  assert(Preferences::bytes["leap-gamescrab"] == checkpoint);
  for (int i = 0; i < 65; ++i) {
    fakeNow += 40;
    journey.tick();
  }
  journeyGfx.text.clear();
  journey.draw(journeyGfx, 94, 10);
  assert(journeyGfx.text.find("Krabbenreise 2") != std::string::npos);
  assert(Preferences::writes["leap-gamescrab"] == checkpointWrites);
  journey.close();
  assert(!journey.active());
  fakeNow += 5000;
  journey.tick();
  journey.start("crab_journey");
  // Reopening in the same session preserves both level and the exact generated map seed.
  assert(savedCrab().level == 2);
  journeyGfx.text.clear();
  journey.draw(journeyGfx, 94, 10);
  assert(journeyGfx.text.find("Krabbenreise 2") != std::string::npos);
  assert(journey.crabInput({true, Key::Center, false}));
  assert(journey.crabInput({true, Key::Right, false}));
  assert(journey.crabInput({false, Key::Center, false})); // Cancel after choosing Yes.
  assert(Preferences::bytes["leap-gamescrab"] == checkpoint);
  assert(!journey.crabInput({false, Key::Center, true, 900})); // Global lock still owns this.
  assert(!journey.crabInput({false, Key::Right, false})); // Sidebar navigation still owns this.
  assert(journey.crabInput({true, Key::Center, false}));
  assert(journey.crabInput({true, Key::Down, false}));
  assert(journey.crabInput({true, Key::Center, false}));
  assert(savedCrab().level == 1 && savedCrab().seed != CrabJourneyProgress::read(checkpoint.data() + 8));
  Games resetReboot;
  resetReboot.begin();
  resetReboot.start("crab_journey");
  restored.text.clear();
  resetReboot.draw(restored, 94, 10);
  assert(restored.text.find("Krabbenreise 1") != std::string::npos);
  resetReboot.close();
  // Invalid/truncated/unknown-version data and invalid semantic fields fall back safely.
  for (int corruption = 0; corruption < 6; ++corruption) {
    auto damaged = checkpoint;
    if (corruption == 0) damaged.pop_back();
    if (corruption == 1) damaged[2] = 2;
    if (corruption == 2) damaged[8] ^= 1;
    if (corruption >= 3) {
      CrabJourneyProgress invalid;
      invalid.level = corruption == 3 ? 0 : corruption == 4 ? 70000 : 1;
      invalid.seed = corruption == 5 ? 0 : 42;
      invalid.encode(damaged.data());
    }
    Preferences::bytes["leap-gamescrab"] = damaged;
    Games invalidSave;
    invalidSave.begin();
    invalidSave.start("crab_journey");
    assert(savedCrab().level == 1);
    invalidSave.close();
  }
  // Failed reset writes retain the old flash save, then retry even after closing the game.
  Preferences::bytes["leap-gamescrab"] = checkpoint;
  Games retry;
  retry.begin();
  retry.start("crab_journey");
  Preferences::failWrites = true;
  retry.crabInput({true, Key::Center, false});
  retry.crabInput({true, Key::Right, false});
  retry.crabInput({true, Key::Center, false});
  assert(Preferences::bytes["leap-gamescrab"] == checkpoint);
  restored.text.clear();
  retry.draw(restored, 94, 10);
  assert(restored.text.find("Krabbenreise 1") != std::string::npos);
  assert(restored.text.find("Speichern...") != std::string::npos);
  retry.close();
  Preferences::failWrites = false;
  fakeNow += 5000;
  retry.tick();
  assert(savedCrab().level == 1);
  Preferences::bytes["leap-gamescrab"].clear();
  Preferences::failWrites = true;
  Games freshRetry;
  freshRetry.begin();
  freshRetry.start("crab_journey");
  assert(Preferences::bytes["leap-gamescrab"].empty());
  Preferences::failWrites = false;
  fakeNow += 5000;
  freshRetry.tick();
  assert(savedCrab().level == 1 && savedCrab().seed != 0);
  freshRetry.close();
  std::cout << "PASS: crab checkpoint, reboot, confirmed reset, pause, invalid saves and NVS retry\n";
  // Exercise every sprite and camera clipping with the real renderer.
  for (unsigned level : {1u, 2u, 3u, 4u, 5u, 6u, 7u, 12u, 31u, 100u, 300u}) {
    CrabJourney world;
    world.start(level, level * 723);
    world.update(.04f, 0);
    for (float camera : {0.0f, 48.0f, -16.0f, world.worldWidth - world.ViewWidth}) {
      world.cameraX = camera;
      journeyGfx.rects.clear();
      drawCrabJourney(journeyGfx, world, 86);
      for (auto r : journeyGfx.rects)
        assert(r.x >= 86 && r.y >= 0 && r.x + r.w <= 428 && r.y + r.h <= 142);
    }
  }
  // The waypoint is drawn at the former goal and moves with the world, not the HUD.
  CrabJourney signs;
  signs.start(16, 734);
  signs.count = 0;
  for (auto &shell : signs.shells)
    shell.collected = true;
  auto pixelAt = [&](int x, int y) {
    uint16_t color = 0;
    for (auto r : journeyGfx.rects)
      if (x >= r.x && x < r.x + r.w && y >= r.y && y < r.y + r.h)
        color = r.color;
    return color;
  };
  for (float camera : {0.0f, 48.0f, signs.worldWidth - signs.ViewWidth}) {
    signs.cameraX = camera;
    journeyGfx.rects.clear();
    drawCrabJourney(journeyGfx, signs, 86);
    for (unsigned i = 0; i < signs.signCount(); ++i) {
      int xx = 86 + int(signs.signX(i) - camera) - 11;
      if (xx >= 86 && xx < 428)
        assert(pixelAt(xx, 109) == 0xff79);
    }
  }
  // Pixels in the overlap of two camera views must describe the same world scenery.
  auto frame = [&](float camera) {
    signs.cameraX = camera;
    journeyGfx.rects.clear();
    drawCrabJourney(journeyGfx, signs, 86);
    std::vector<uint16_t> pixels(signs.ViewWidth * signs.ViewHeight);
    for (auto r : journeyGfx.rects)
      for (int yy = r.y; yy < r.y + r.h; ++yy)
        for (int xx = r.x; xx < r.x + r.w; ++xx)
          pixels[yy * signs.ViewWidth + xx - 86] = r.color;
    return pixels;
  };
  auto beforeScroll = frame(0), afterScroll = frame(48);
  for (int yy = 43; yy < signs.ViewHeight; ++yy)
    for (int xx = 70; xx < 330; ++xx)
      assert(beforeScroll[yy * signs.ViewWidth + xx] ==
             afterScroll[yy * signs.ViewWidth + xx - 48]);
  journey.close();
  Games kitchenGame;
  kitchenGame.begin();
  kitchenGame.start("kitchen");
  assert(kitchenGame.active() && kitchenGame.isKitchen());
  assert(Preferences::bytes["leap-gameskitchen"].empty());
  kitchenGame.kitchenInput({true, Key::Center, false});
  auto savedKitchen = Preferences::bytes["leap-gameskitchen"];
  KitchenState loadedKitchen;
  assert(loadedKitchen.decode(savedKitchen.data(), savedKitchen.size()));
  assert(loadedKitchen.count == 1 && loadedKitchen.objects[0].type == KitchenType::Cabinet);
  kitchenGame.kitchenInput({false, Key::Down, false}); // Move mode.
  kitchenGame.kitchenInput({true, Key::Center, false});
  kitchenGame.kitchenInput({true, Key::Right, false});
  kitchenGame.close(); // An unconfirmed move must never persist.
  assert(Preferences::bytes["leap-gameskitchen"] == savedKitchen);
  Games kitchenReboot;
  kitchenReboot.begin();
  kitchenReboot.start("kitchen");
  kitchenReboot.kitchenInput({false, Key::Right, false}); // Select drawers.
  kitchenReboot.kitchenInput({true, Key::Center, false});
  savedKitchen = Preferences::bytes["leap-gameskitchen"];
  assert(loadedKitchen.decode(savedKitchen.data(), savedKitchen.size()));
  assert(loadedKitchen.count == 1 && loadedKitchen.objects[0].type == KitchenType::Drawers);
  kitchenReboot.close();
  Preferences::failWrites = true;
  kitchenReboot.start("kitchen");
  kitchenReboot.kitchenInput({true, Key::Right, false});
  kitchenReboot.kitchenInput({true, Key::Center, false});
  assert(Preferences::bytes["leap-gameskitchen"] == savedKitchen);
  gfx.text.clear();
  kitchenReboot.draw(gfx, 94, 10);
  assert(gfx.text.find("Speichern...") != std::string::npos);
  Preferences::failWrites = false;
  fakeNow += 5000;
  kitchenReboot.tick();
  savedKitchen = Preferences::bytes["leap-gameskitchen"];
  assert(loadedKitchen.decode(savedKitchen.data(), savedKitchen.size()));
  assert(loadedKitchen.count == 2);
  kitchenReboot.close();
  kitchenReboot.start("kitchen");
  assert(!kitchenReboot.kitchenInput({false, Key::Center, false}));
  assert(!kitchenReboot.kitchenInput({false, Key::Center, true, 900}));
  assert(kitchenReboot.kitchenInput({false, Key::Center, true, 2000}));
  kitchenReboot.close();
  assert(Preferences::bytes["leap-gameskitchen"] == savedKitchen);
  kitchenReboot.start("kitchen");
  for (int i = 0; i < 4; ++i) kitchenReboot.kitchenInput({false, Key::Down, false}); // Menu.
  kitchenReboot.kitchenInput({true, Key::Right, false}); // Kueche leeren.
  kitchenReboot.kitchenInput({true, Key::Center, false});
  assert(Preferences::bytes["leap-gameskitchen"] == savedKitchen);
  kitchenReboot.kitchenInput({true, Key::Down, false});
  kitchenReboot.kitchenInput({true, Key::Center, false});
  savedKitchen = Preferences::bytes["leap-gameskitchen"];
  assert(loadedKitchen.decode(savedKitchen.data(), savedKitchen.size()));
  assert(loadedKitchen.count == 0);
  kitchenReboot.close();
  Games emptyReboot;
  emptyReboot.begin(); emptyReboot.start("kitchen");
  for (int i = 0; i < 4; ++i) emptyReboot.kitchenInput({false, Key::Down, false});
  emptyReboot.kitchenInput({true, Key::Right, false}); // Reset again.
  emptyReboot.kitchenInput({true, Key::Center, false});
  emptyReboot.kitchenInput({true, Key::Down, false});
  emptyReboot.kitchenInput({true, Key::Center, false});
  assert(Preferences::bytes["leap-gameskitchen"] == savedKitchen);
  emptyReboot.kitchenInput({true, Key::Left, false}); // Zurueck.
  assert(emptyReboot.kitchenInput({true, Key::Center, false}));
  emptyReboot.close();
  // The real Preferences loader accepts v1 and migrates only after a confirmed edit.
  uint8_t legacyKitchen[KitchenState::LegacySaveSize]{};
  legacyKitchen[0] = 'K'; legacyKitchen[1] = 'T'; legacyKitchen[2] = 1; legacyKitchen[3] = 1;
  legacyKitchen[4] = uint8_t(KitchenType::Cabinet); legacyKitchen[5] = 11; legacyKitchen[7] = 1; legacyKitchen[8] = 2;
  uint32_t hash = KitchenState::checksum(legacyKitchen, sizeof(legacyKitchen) - 4);
  for (int i = 0; i < 4; ++i) legacyKitchen[sizeof(legacyKitchen) - 4 + i] = uint8_t(hash >> (i * 8));
  Preferences::bytes["leap-gameskitchen"] = std::vector<uint8_t>(legacyKitchen, legacyKitchen + sizeof(legacyKitchen));
  Games legacyReboot;
  legacyReboot.begin(); legacyReboot.start("kitchen");
  gfx.text.clear(); legacyReboot.draw(gfx, 94, 0);
  assert(Preferences::bytes["leap-gameskitchen"].size() == sizeof(legacyKitchen));
  for (int i = 0; i < 23; ++i) legacyReboot.kitchenInput({true, Key::Right, false});
  legacyReboot.kitchenInput({true, Key::Center, false});
  auto migratedBytes = Preferences::bytes["leap-gameskitchen"];
  assert(loadedKitchen.decode(migratedBytes.data(), migratedBytes.size()));
  assert(loadedKitchen.count == 2 && loadedKitchen.at(KitchenLayer::Floor, 11) >= 0 &&
         loadedKitchen.at(KitchenLayer::Floor, 23) >= 0);
  assert(loadedKitchen.objects[0].variant == 2);
  legacyReboot.close();
  Games wideReboot;
  wideReboot.begin(); wideReboot.start("kitchen");
  for (int i = 0; i < 23; ++i) wideReboot.kitchenInput({true, Key::Right, false});
  wideReboot.kitchenInput({true, Key::Center, false}); // Same cabinet: unchanged after reboot.
  assert(Preferences::bytes["leap-gameskitchen"] == migratedBytes);
  wideReboot.close();
  fakeNow = 0; // Preserve the existing pet timing regression below.
  Games game;
  game.begin();
  game.start("tamagotchi");
  assert(game.active());
  fakeNow = PetState::DecayIntervalMs;
  game.tick();
  game.close(); // Leaving saves even a partial persistence interval.
  assert(savedPet().food == 83);
  game.start("tamagotchi");
  game.input(Key::Center);
  assert(savedPet().food == 100);
  JsonDocument manifest;
  auto idle = manifest["definition"]["tamagotchi"]["animations"]["idle"]["frames"].to<JsonArray>();
  idle.add("idle.png");
  auto happy =
      manifest["definition"]["tamagotchi"]["animations"]["happy"]["frames"].to<JsonArray>();
  happy.add("happy.png");
  auto eating =
      manifest["definition"]["tamagotchi"]["animations"]["eating"]["frames"].to<JsonArray>();
  for (int i = 0; i < 4; ++i)
    eating.add("eating" + std::to_string(i) + ".png");
  game.avatarPackage("avatar-test", 2, manifest);
  game.draw(gfx, 94, 10);
  assert(drawn.back() == "eating0.png");
  fakeNow += 400;
  game.draw(gfx, 94, 10);
  assert(drawn.back() == "eating1.png");
  fakeNow += 400;
  game.draw(gfx, 94, 10);
  assert(drawn.back() == "eating2.png");
  fakeNow += 400;
  game.draw(gfx, 94, 10);
  assert(drawn.back() == "eating3.png");
  fakeNow += 2000;
  game.tick();
  game.draw(gfx, 94, 10);
  assert(drawn.back() == "happy.png");
  JsonDocument legacy;
  legacy["definition"]["preview"] = "preview.svg";
  legacy["files"].to<JsonArray>().add<JsonObject>()["path"] = "data/pet/idle/frame_01.png";
  game.avatarPackage("avatar-legacy", 3, legacy);
  game.draw(gfx, 94, 10);
  assert(drawn.back() == "data/pet/idle/frame_01.png");
  JsonDocument oldUpload;
  auto oldFiles = oldUpload["files"].to<JsonArray>();
  for (int i = 4; i > 0; --i) {
    auto file = oldFiles.add<JsonObject>();
    file["path"] = "Example/data/pet/idle/frame_0" + std::to_string(i) + ".png";
    file["sha256"] = std::string(64, 'a');
  }
  for (const char *period : {"day", "night"}) {
    auto file = oldFiles.add<JsonObject>();
    file["path"] = "background_" + std::string(period) + ".png";
    file["sha256"] = std::string(64, 'b');
  }
  game.avatarPackage("avatar-old-upload", 4, oldUpload);
  drawn.clear();
  fakeNow = ((fakeNow + 1599) / 1600) * 1600;
  game.draw(gfx, 94, 10);
  assert(drawn.size() == 2);
  assert(drawn[0] == "background_day.png" || drawn[0] == "background_night.png");
  assert(drawn[1] == "Example/data/pet/idle/frame_01.png");
  fakeNow += 400;
  game.draw(gfx, 94, 10);
  assert(drawn.back() == "Example/data/pet/idle/frame_02.png");
  game.close();
  assert(!game.active());
  Games reboot;
  reboot.begin();
  reboot.start("tamagotchi");
  fakeNow += PetState::DecayIntervalMs;
  reboot.tick();
  reboot.close();
  reboot.start("tamagotchi");
  assert(savedPet().food == 98); // Restored 100, not defaults.
  reboot.input(Key::Down);
  reboot.input(Key::Center);
  assert(savedPet().joy == 100);
  reboot.input(Key::Down);
  reboot.input(Key::Center);
  assert(savedPet().clean == 100);
  reboot.input(Key::Down);
  reboot.input(Key::Center);
  assert(savedPet().energy == 100);
  reboot.close();
  PetState corrupt;
  corrupt.version = 0;
  auto p = reinterpret_cast<const uint8_t *>(&corrupt);
  Preferences::bytes["leap-gamespet"] = {p, p + sizeof(corrupt)};
  Games recovered;
  recovered.begin();
  recovered.start("tamagotchi");
  fakeNow += PetState::DecayIntervalMs;
  recovered.tick();
  recovered.close();
  assert(savedPet().food == 83);
  recovered.start("snake");
  assert(recovered.active());
  for (int i=0;i<3;++i) recovered.input(Key::Down);
  recovered.input(Key::Center);
  assert(coopStarted);
  gfx.text.clear(); recovered.draw(gfx,94,10);
  assert(gfx.text.find("Homeserver")!=std::string::npos);
  JsonDocument lobbyAssets;
  lobbyAssets["definition"]["avatarSources"]["avatar-dragon"]["image"]="avatar-dragon.png";
  auto portrait=lobbyAssets["files"].to<JsonArray>().add<JsonObject>();
  portrait["path"]="avatar-dragon.png"; portrait["sha256"]="portrait-blob";
  recovered.multiplayerAssets(lobbyAssets);
  coopFrame=SnakeSnapshot{}; coopFrame.phase=SnakePhase::Lobby;
  coopFrame.count=4; coopFrame.remainingMs=10000;
  for (auto &player:coopFrame.players) {
    strcpy(player.avatar,"avatar-dragon"); strcpy(player.accent,"#ff9933");
  }
  coopQueued=true; recovered.tick();
  requests.clear(); recovered.draw(gfx,94,10);
  assert(requests.size()==4);
  for (auto r:requests) assert(r.w==80 && r.h==80 && r.x>=86 && r.x+r.w<=428 && r.y+r.h<=142 && r.transparent);
  coopFrame.phase=SnakePhase::Playing; coopFrame.target=40;
  for (unsigned i=0;i<4;++i) {
    coopFrame.players[i].offset=i; coopFrame.players[i].length=1;
    coopFrame.cells[i]={uint8_t(SnakeGrid::Columns-1-i),uint8_t(SnakeGrid::Rows-1)};
    coopFrame.players[i].protectedSpawn=true;
  }
  coopQueued=true; recovered.tick();
  gfx.rects.clear(); gfx.recordAll=true; recovered.draw(gfx,94,10);
  for (auto r:gfx.rects) assert(r.x>=86 && r.x+r.w<=428 && r.y>=0 && r.y+r.h<=142);
  recovered.input(Key::Up); assert(coopDirection==0);
  gfx.recordAll=false;
  recovered.close(); assert(coopClosed>0);
  recovered.start("snake");
  gfx.text.clear();
  recovered.draw(gfx, 94, 10);
  assert(gfx.text.find("Geschwindigkeit") != std::string::npos);
  // Snake mode selection uses the same configured accent/contrast as other menus.
  gfx.recordAll=true;
  for (uint16_t accent : {uint16_t(0xfd20), uint16_t(0x0010), uint16_t(0xf81f)}) {
    for (int mode=0;mode<4;++mode) {
      gfx.rects.clear(); gfx.textColors.clear();
      recovered.draw(gfx,94,10,accent);
      bool highlighted=false;
      for (auto r:gfx.rects) if (r.w==150 && r.h==19 && r.color==accent) highlighted=true;
      assert(highlighted && gfx.textColors.size()>=5);
      assert(gfx.textColors[mode+1]==contrastInk(accent));
      recovered.input(mode==3 ? Key::Up : Key::Down);
    }
    recovered.start("snake");
  }
  gfx.recordAll=false;

  // The square directly ahead, accounting for the three occupied body cells.
  recovered.start("snake");
  fakeRandom = SnakeState::Rows / 2 * SnakeState::Columns + SnakeState::Columns / 2 + 1 - 3;
  recovered.input(Key::Center);
  fakeNow += 450;
  recovered.tick();
  assert(Preferences::ints["leap-gamessnake-best"] == 1);
  recovered.close();
  fakeNow += 5000;
  recovered.tick();
  assert(!recovered.active());
  Games newSession;
  newSession.begin();
  newSession.start("snake");
  newSession.input(Key::Center);
  gfx.text.clear();
  newSession.draw(gfx, 94, 10);
  assert(gfx.text.find("Rekord 1") != std::string::npos);
  for (int i = 0; i < 40; ++i) {
    fakeNow += 450;
    newSession.tick();
  }
  assert(!newSession.active());
  newSession.start("snake");
  assert(newSession.active());
  newSession.close();
  assert(!newSession.active());
  for (int speed = 0; speed < 3; ++speed) {
    Games paced;
    paced.begin();
    paced.start("snake");
    fakeNow += 5000;
    paced.tick();
    gfx.text.clear();
    paced.draw(gfx, 94, 10);
    assert(gfx.text.find("Geschwindigkeit") != std::string::npos);
    for (int i = 0; i < speed; ++i) paced.input(Key::Down);
    paced.input(Key::Center);
    auto headX = [&] {
      gfx.rects.clear();
      paced.draw(gfx, 94, 10);
      for (auto r : gfx.rects) if (r.color == 0x07ff && r.w == SnakeGrid::CellSize - 1) return r.x;
      return -1;
    };
    int before = headX();
    const int intervals[] = {450, 300, 220};
    fakeNow += intervals[speed] - 1;
    paced.tick();
    assert(headX() == before);
    ++fakeNow;
    paced.tick();
    assert(headX() == before + SnakeGrid::CellSize);
    paced.close();
    fakeNow += 2000;
    paced.tick();
    assert(!paced.active());
  }
  // Exact v6 path layout and all nine states supplied by the dragon manifest.
  JsonDocument dragon;
  dragon["definition"]["tamagotchi"]["backgrounds"]["day"] = "data/background/background_day.png";
  dragon["definition"]["tamagotchi"]["backgrounds"]["night"] =
      "data/background/background_night.png";
  auto dragonFiles = dragon["files"].to<JsonArray>();
  for (const char *period : {"day", "night"}) {
    auto file = dragonFiles.add<JsonObject>();
    file["path"] = "data/background/background_" + std::string(period) + ".png";
    file["sha256"] = std::string(64, 'b');
  }
  for (const char *state :
       {"idle", "happy", "hungry", "tired", "dirty", "sad", "eating", "playing", "sleeping"}) {
    auto animation = dragon["definition"]["tamagotchi"]["animations"][state];
    animation["frameDurationMs"] = 400;
    auto frames = animation["frames"].to<JsonArray>();
    for (int frame = 1; frame <= 4; ++frame) {
      std::string path =
          "data/pet/" + std::string(state) + "/frame_0" + std::to_string(frame) + ".png";
      frames.add(path);
      auto file = dragonFiles.add<JsonObject>();
      file["path"] = path;
      file["sha256"] = std::string(64, 'a');
    }
  }
  auto installPet = [](PetState value) {
    auto ptr = reinterpret_cast<const uint8_t *>(&value);
    Preferences::bytes["leap-gamespet"] = {ptr, ptr + sizeof(value)};
  };
  auto render = [&](Games &petGame) {
    requests.clear();
    gfx.text.clear();
    gfx.rects.clear();
    petGame.draw(gfx, 94, 10);
    assert(requests.size() == 2);
    assert(requests[0].blob == storage.blob(String(std::string(64, 'b'))));
    assert(requests[0].x == 86 && requests[0].w == 256 && requests[0].h == 142);
    assert(requests[1].transparent);
    assert(gfx.text.find(leap::displayGlyphs("SattSpaßSauberKraft")) != std::string::npos);
  };
  const char *moods[] = {"hungry", "sad", "dirty", "tired", "idle", "happy"};
  const char *messages[] = {"Hunger", "Spiel mit mir", "wasch mich", "müde", "gut", "glücklich"};
  for (int i = 0; i < 6; ++i) {
    PetState needs;
    if (i == 0)
      needs.food = 40;
    if (i == 1)
      needs.joy = 40;
    if (i == 2)
      needs.clean = 40;
    if (i == 3)
      needs.energy = 40;
    if (i == 4)
      needs.food = 70;
    installPet(needs);
    Games petGame;
    petGame.begin();
    petGame.avatarPackage("avatar-dragon", 6, dragon);
    petGame.start("tamagotchi");
    render(petGame);
    assert(requests[1].path.find("/" + std::string(moods[i]) + "/") != std::string::npos);
    assert(gfx.text.find(leap::displayGlyphs(messages[i])) != std::string::npos);
    if (i < 4) {
      bool warningBar = false;
      for (auto r : gfx.rects)
        warningBar |= r.x == 90 + i * 63 && r.y == 132 && r.w == 22 && r.color == 0xf9a0;
      assert(warningBar);
    }
  }
  installPet(PetState{});
  Games petGame;
  petGame.begin();
  petGame.avatarPackage("avatar-dragon", 6, dragon);
  petGame.start("tamagotchi");
  const char *actions[] = {"eating", "playing", "happy", "sleeping"};
  for (int action = 0; action < 4; ++action) {
    if (action)
      petGame.input(Key::Down);
    petGame.input(Key::Center);
    for (int frame = 1; frame <= 4; ++frame) {
      render(petGame);
      assert(requests[1].path == "data/pet/" + std::string(actions[action]) + "/frame_0" +
                                     std::to_string(frame) + ".png");
      if (action == 3)
        assert(requests[0].path == "data/background/background_night.png");
      fakeNow += 400;
    }
    fakeNow += 1400;
    petGame.tick();
    render(petGame);
    assert(requests[1].path.find("/happy/") != std::string::npos);
  }
  // Missing/failed images still produce a landscape and usable needs/actions.
  imagesAvailable = false;
  render(petGame);
  bool ground = false;
  for (auto r : gfx.rects)
    ground |= r.x == 86 && r.y == 113 && r.w == 256 && r.h == 29;
  assert(ground && gfx.text.find(leap::displayGlyphs("Füttern")) != std::string::npos);
  imagesAvailable = true;
  Games four;
  four.begin();
  four.start("connect_four");
  auto fourText = [&]() {
    gfx.text.clear();
    four.draw(gfx, 94, 10);
    return gfx.text;
  };
  assert(four.active() && four.isConnectFour());
  assert(fourText().find("Spielmodus") != std::string::npos);
  four.input(Key::Down);
  four.input(Key::Down);
  four.input(Key::Center);
  assert(fourText().find("Stufe: Schwer") != std::string::npos);
  four.input(Key::Center);
  assert(fourText().find("LEAP denkt") != std::string::npos);
  four.input(Key::Center); // No second human move while the device is thinking.
  four.close();
  fakeNow += 500;
  four.tick();
  assert(!four.active());
  four.start("connect_four");
  four.input(Key::Center); // Easy.
  fakeRandom = 0; // Device always takes the first legal column.
  for (int i = 0; i < 3; ++i)
    four.input(Key::Right);
  for (int turn = 0; turn < 4; ++turn) {
    four.input(Key::Center);
    if (turn < 3) {
      four.input(Key::Center);
      fakeNow += 299;
      four.tick();
      assert(fourText().find("LEAP denkt") != std::string::npos);
      fakeNow += 1;
      fakeRandom = 0;
      four.tick();
      assert(fourText().find("Du bist dran") != std::string::npos);
    }
  }
  assert(!four.active() && fourText().find("Du gewinnst!") != std::string::npos);
  four.input(Key::Center);
  assert(four.active() && fourText().find("Spielmodus") != std::string::npos);
  four.input(Key::Center);
  // Alternate both players in the selected column until it is full.
  for (int turn = 0; turn < 3; ++turn) {
    four.input(Key::Center);
    fakeNow += 300;
    fakeRandom = 3;
    four.tick();
  }
  four.input(Key::Center);
  assert(fourText().find("Spalte voll!") != std::string::npos);
  fakeNow += 300;
  four.tick();
  assert(fourText().find("Spalte voll!") != std::string::npos);
  four.input(Key::Left);
  four.input(Key::Center);
  assert(fourText().find("LEAP denkt") != std::string::npos);
  four.close();
  // Multiplayer must never enter the local AI path or predict a drop.
  strcpy(deviceSettings.deviceId,"local");
  four.start("connect_four");
  for (int i=0;i<3;++i) four.input(Key::Down);
  four.input(Key::Center);
  assert(fourStarted && fourText().find("Verbinde")!=std::string::npos);
  fourFrame=FourSnapshot{}; fourFrame.phase=FourPhase::Playing;
  fourFrame.count=2; fourFrame.turn=1; fourFrame.round=1; fourFrame.remainingMs=30000;
  strcpy(fourFrame.players[0].id,"local"); strcpy(fourFrame.players[1].id,"remote");
  strcpy(fourFrame.players[1].name,"Mitspieler");
  strcpy(fourFrame.players[0].accent,"#ff9933"); strcpy(fourFrame.players[1].accent,"#ff9933");
  fourFrame.players[0].connected=fourFrame.players[1].connected=true;
  fourFrame.board[5][0]=1; fourFrame.board[5][1]=2;
  fourQueued=true; fourMultiplayer.online=true; four.tick();
  gfx.recordAll=true; gfx.rects.clear(); fourText();
  int colored=0, darkMarks=0;
  for (auto r:gfx.rects) {
    assert(r.x>=94 && r.x+r.w<=414 && r.y>=10 && r.y+r.h<=142);
    if (r.color==accentColor("#ff9933") && r.w==15) ++colored;
    if (r.color==contrastInk(accentColor("#ff9933"))) ++darkMarks;
  }
  assert(colored==4 && darkMarks>=6); // Both stones plus both legend symbols.
  gfx.recordAll=false;
  four.input(Key::Center); assert(fourCommands==1 && !fourRematch);
  assert(fourText().find("Dein Zug: 30s")!=std::string::npos);
  fourFrame.turn=2; fourQueued=true; four.tick();
  four.input(Key::Center); assert(fourCommands==1);
  fakeNow+=1000; four.tick(); assert(fourCommands==1); // No local AI.
  fourFrame.phase=FourPhase::Paused; fourQueued=true; four.tick();
  four.input(Key::Center); assert(fourCommands==1 && fourText().find("Pause")!=std::string::npos);
  fourFrame.phase=FourPhase::Finished; fourFrame.winner=1;
  strcpy(fourFrame.reason,"four"); fourQueued=true; four.tick();
  assert(!four.active() && fourText().find("Du gewinnst")!=std::string::npos);
  four.input(Key::Center); assert(fourCommands==2 && fourRematch);
  int closedBefore=fourClosed; four.close(); assert(fourClosed==closedBefore+1);
  four.start("connect_four"); for (int i=0;i<3;++i) four.input(Key::Down); four.input(Key::Center);
  fourFrame=FourSnapshot{}; fourFrame.phase=FourPhase::Finished;
  strcpy(fourFrame.reason,"no_opponent"); fourQueued=true; four.tick();
  assert(four.takeMultiplayerTimeout() && !four.takeMultiplayerTimeout());
  four.close();
  // Minutes, not hours: hunger becomes visible; exit persists the latest decay.
  fakeNow += 24 * PetState::DecayIntervalMs;
  petGame.tick();
  render(petGame);
  assert(gfx.text.find("Hunger") != std::string::npos);
  petGame.close();
  assert(savedPet().food < 55);
  // Solo commits only settled rounds, survives reboot, and resets explicitly.
  Games roulette;
  const char *soloKey = "leap-gamesroulette-solo";
  Preferences::ints[soloKey] = 125;
  roulette.begin();
  roulette.start("roulette");
  auto drawRoulette = [&](Games &game) {
    gfx.text.clear();
    gfx.recordAll = gfx.recordTextBounds = true;
    gfx.rects.clear();
    game.draw(gfx, 94, 10);
    for (auto r : gfx.rects)
      assert(r.x >= 86 && r.y >= 0 && r.x + r.w <= 428 && r.y + r.h <= 142);
    gfx.recordAll = gfx.recordTextBounds = false;
  };
  drawRoulette(roulette);
  roulette.rouletteInput({true, Key::Center, false}); // Solo.
  roulette.rouletteInput({true, Key::Center, false}); // Ten on 3.
  assert(Preferences::ints[soloKey] == 125);
  fakeRandom = 3;
  Preferences::failWrites = true;
  roulette.rouletteInput({false, Key::Up, false});
  assert(Preferences::ints[soloKey] == 125);
  Preferences::failWrites = false;
  fakeRandom = 3;
  roulette.rouletteInput({false, Key::Up, false});
  assert(Preferences::ints[soloKey] == 475);
  fakeNow += 650;
  roulette.tick();
  drawRoulette(roulette); // Wheel, rail and ball stay outside the sidebar.
  fakeNow += 1550;
  roulette.tick();
  drawRoulette(roulette);
  assert(gfx.text.find("Auszahlung 360") != std::string::npos);
  roulette.close();
  Games reopened;
  reopened.begin();
  reopened.start("roulette");
  gfx.text.clear();
  reopened.draw(gfx, 0, 0);
  assert(gfx.text.find("475") != std::string::npos);
  reopened.rouletteInput({true, Key::Down, false});
  reopened.rouletteInput({true, Key::Down, false});
  reopened.rouletteInput({true, Key::Center, false}); // Confirm screen.
  drawRoulette(reopened);
  reopened.rouletteInput({true, Key::Center, false}); // Default: no.
  assert(Preferences::ints[soloKey] == 475);
  reopened.rouletteInput({true, Key::Center, false});
  reopened.rouletteInput({true, Key::Right, false});
  reopened.rouletteInput({true, Key::Center, false});
  assert(Preferences::ints[soloKey] == 1000);
  std::cout << "PASS: real Games actions, four animation frames, timed reset, Preferences "
               "restart/corruption, Snake exit and highscore\n";
}
