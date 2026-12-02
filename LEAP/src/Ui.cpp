#include "Ui.h"
#include "DisplayText.h"
#include "HeadingText.h"
#include "AccentColor.h"
#include "NotificationNavigation.h"
#include "ChillAssets.h"
#include "IdlePolicy.h"
#include "AircraftMap.h"
#include "WeatherIcon.h"
#include "Audio.h"
#include "Radio.h"
#include "AudioControls.h"
#include "Hardware.h"
#include "Motion.h"
#include "MemoryUsage.h"
#include "Network.h"
#include "Protocol.h"
#include "GameSelection.h"
#include "LearningSelection.h"
#include "Communication.h"
#include "ChatSymbols.h"
#include "ChatAvatar.h"
#include <algorithm>
#include <time.h>
namespace leap {
Ui ui;
constexpr uint16_t Background = 0x10e5, Panel = 0x18e7, Muted = 0x9d35;
static uint16_t Accent = 0x06b8;
static constexpr const char *DiagnosticKeys[] = {"Ob", "Un", "Li", "Re", "Mi"};
static String displayText(const String &s) {
  return String(displayGlyphs(s.c_str()).c_str());
}
static String gameTitle(const String &id) {
  if (id == "syllable_trainer")
    return "SilbenTrainer";
  if (id == "math_lab")
    return "Mathe-Labor";
  if (id == "dragon_run")
    return "Drachenrennen";
  if (id == "crab_journey")
    return "Krabbenreise";
  if (id == "kitchen")
    return "Meine Küche";
  if (id == "roulette")
    return "Roulette";
  if (id == "connect_four")
    return "Vier Gewinnt";
  if (id == "tamagotchi")
    return "Mein Haustier";
  if (id == "snake")
    return "Snake";
  if (id == "rangierwerk")
    return "Rangierwerk";
  if (id == "fall_blocks")
    return "Fallblöcke";
  if (id == "minesweeper")
    return "Minesweeper";
  if (id == "breakout")
    return "Breakout";
  if (id == "pfuetzenpost")
    return "Pfützenpost";
  if (id == "water_sort")
    return "Kipp & Kork";
  if (id == "dice")
    return "Würfeln";
  if (id == "hot_potato")
    return "Heiße Kartoffel";
  if (id == "simon_motion")
    return "Simon";
  if (id == "tilt_maze")
    return "Kipp-Labyrinth";
  return "Unbekanntes Spiel";
}
bool Ui::beginDisplay() {
  ledcAttach(hw::Backlight, hw::BacklightHz, 8);
  ledcWrite(hw::Backlight, 0);
  bus = new Arduino_ESP32SPI(hw::Dc, hw::Cs, hw::Sck, hw::Mosi, GFX_NOT_DEFINED);
  // Match the working 2.79" hardware test, including inversion and panel-specific init.
  panel = new Arduino_NV3007(bus, hw::Reset, hw::Rotation, false, hw::NativeWidth, hw::NativeHeight,
                             hw::ColumnOffset1, 0, hw::ColumnOffset2, 0,
                             nv3007_279_init_operations, sizeof(nv3007_279_init_operations));
  canvas = new Arduino_Canvas(hw::Width, hw::Height, panel);
  healthy = canvas && canvas->begin(hw::SpiHz);
  if (!healthy) {
    log("DISPLAY", "Initialization failed");
    return false;
  }
  canvas->setTextWrap(false);
  if (!Media::beginWorker()) {
    healthy = false;
    log("DISPLAY", "Media worker initialization failed");
    return false;
  }
  canvas->fillScreen(0x0000);
  canvas->setTextColor(0xffff);
  canvas->setTextSize(4);
  canvas->setCursor(166, 47);
  canvas->print("LEAP");
  canvas->setTextSize(1);
  canvas->setCursor(184, 87);
  canvas->print("Startet...");
  canvas->flush();
  ledcWrite(hw::Backlight, brightness);
  log("DISPLAY", "Early LEAP screen visible before storage and communication initialization");
  return true;
}
bool Ui::begin(JsonDocument *bootState) {
  if (!healthy && !beginDisplay()) return false;
  prefs.begin("leap-ui", false);
  syllableTrainer.loadMarks(prefs.getString("syllable-repeat", "").c_str());
  game.begin();
  chill.begin();
  brightness = constrain(prefs.getInt("brightness", 170), 20, 255);
  audio.volume = std::min(uint8_t(AudioControls::MaxVolume), prefs.getUChar("volume", 35));
  radioStation = prefs.getInt("radio-station", 0);
  if (bootState) state = std::move(*bootState);
  else storage.load(state);
  lastInput = millis();
  // Resolve only the active, locally installed common asset; no network at boot.
  int systemVersion = state["assets"]["system"] | 0;
  JsonDocument systemDefinition(&jsonRam);
  if (systemVersion > 0 && assets.definition("system", systemVersion, systemDefinition) &&
      systemDefinition["type"] == "common") {
    const char *logo = "bootscreen/leap-boot.png";
    Media bootImage;
    canvas->fillScreen(0x0000);
    bootLogoVisible = bootImage.draw(*canvas, assets.resolve("system", systemVersion, logo),
                                     logo, 0, 0, hw::Width, hw::Height, true, 0x0000, false);
  }
  if (bootLogoVisible) {
    canvas->flush();
    ledcWrite(hw::Backlight, brightness);
    bootLogoAt = millis();
    log("DISPLAY", "System boot logo visible for at least 2000 ms; preparing UI");
  }
  reload(true);
  updateParentalControls();
  if (!bootLogoVisible) render();
  ledcWrite(hw::Backlight, brightness);
  if (!bootLogoVisible)
    log("DISPLAY", "System boot logo unavailable; starting normal UI");
  log("DISPLAY", "428x142 landscape ready");
  return true;
}
bool Ui::reload(bool initial) {
  uint32_t loadedGeneration = storage.generation.load();
  JsonDocument next(&jsonRam);
  bool busy = false;
  std::shared_ptr<const JsonDocument> nextManifests;
  if (initial) {
    next = std::move(state);
    nextManifests = storage.manifestView();
  } else
    storage.load(next, 0, &busy, nullptr, &nextManifests);
  if (busy || next.overflowed())
    return false; // Keep current UI and retry next loop instead of waiting on flash writes.
  int oldPage = page, oldSelection = selection, oldItem = item, oldScroll = scroll,
      oldKnowledge = knowledgeMode;
  String oldPageId = pages.empty() ? "" : pages[page].id;
  bool oldAnswered = answered, oldGame = gameOpen;
  int oldOrder[4];
  for (int i = 0; i < 4; i++)
    oldOrder[i] = answerOrder[i];
  bool same = !initial &&
      state["config"].as<JsonVariantConst>() == next["config"].as<JsonVariantConst>() &&
      state["assets"].as<JsonVariantConst>() == next["assets"].as<JsonVariantConst>() &&
      state["content"]["quiz"].as<JsonVariantConst>() == next["content"]["quiz"].as<JsonVariantConst>();
  state = std::move(next);
  Accent = accentColor(state["config"]["accentColor"] | "");
  aircraftFrame.clear();
  generation = loadedGeneration;
  manifests = std::move(nextManifests);
  String avatarId = state["config"]["avatar"] | "dragon";
  if (!avatarId.startsWith("avatar-"))
    avatarId = "avatar-" + avatarId;
  game.multiplayerAssets(manifestFor("game-avatars"));
  game.avatarPackage(avatarId, state["assets"][avatarId] | 0, manifestFor(avatarId));
  if (!same || generation == 0)
    communication.configure(state);
  bool keepParentalHome = parentalHomeAdded && !pages.empty() && pages[page].id == "home";
  parentalHomeAdded = false;
  pages.clear();
  JsonArray configuredPages = state["config"]["pages"].as<JsonArray>();
  for (JsonObject p : configuredPages) {
    String id = p["id"] | "";
    if (!(p["enabled"] | false))
      continue;
    if (id == "communication" && state["config"]["communicationEnabled"] != true)
      continue;
    if (id == "home" || id == "news" || id == "weather" || id == "aircraft" || id == "quiz" ||
        id == "podcasts" || id == "radio" || id == "room" || id == "finance" || id == "time" || id == "games" || id == "learning" || id == "communication" || id == "knowledge" || id == "settings")
      pages.push_back({id, p["title"] | id, p["order"] | 0});
  }
  if (legacyMathLab(state["config"]))
    pages.push_back({"learning", "Lernwelt", 999});
  std::stable_sort(pages.begin(), pages.end(),
                   [](const Page &a, const Page &b) { return a.order < b.order; });
  if (assetOfType("chill").length())
    pages.push_back({"chill", "Ruhezeit", 1000});
  if (pages.empty()) {
    pages.push_back({"home", "LEAP", 0});
    if (unsyncedGames(state["config"]))
      pages.push_back({"games", "Spiele", 1});
  }
  observeNews(initial);
  lastNewsRevision = 0;
  page = std::min(page, int(pages.size()) - 1);
  selection = item = scroll = 0;
  if (!same) {
    syllableOpen = false;
    roomControls.cancel();
    roomFrame.clear();
    inputDiagnostics = false;
    calibrationVisible = false;
    motion.calibrationActive = false;
  }
  if (!same) quizDetail = 0;
  answered = false;
  gameOpen = false;
  knowledgeMode = 0;
  if (!same || !quizLoaded) {
    quiz.clear();
    auto catalogs = quiz["catalogs"].to<JsonArray>();
    // Keep metadata here; load at most 200 questions from the chosen catalog.
    for (JsonPair p : state["assets"].as<JsonObject>()) {
      JsonObjectConst manifest = manifestFor(p.key().c_str()).as<JsonObjectConst>();
      if (manifest["definition"]["type"] != "quiz")
        continue;
      auto entry = catalogs.add<JsonObject>();
      entry["package"] = String(p.key().c_str());
      entry["name"] = String(manifest["definition"]["name"] | p.key().c_str());
    }
    if (!catalogs.size()) {
      for (JsonObjectConst c : state["content"]["quiz"]["catalogs"].as<JsonArrayConst>()) {
        auto entry = catalogs.add<JsonObject>();
        entry["id"] = c["id"];
        entry["name"] = c["name"];
      }
      // Older servers did not expose catalog IDs or names.
      if (!catalogs.size() && state["content"]["quiz"]["questions"].size())
        catalogs.add<JsonObject>()["name"] = "Quiz-Katalog";
    }
    catalogs.add<JsonObject>()["name"] = "Mathe-Quiz";
    quizLoaded = true;
    startQuiz();
  }
  if (same) {
    page = std::min(oldPage, int(pages.size()) - 1);
    selection = oldSelection;
    item = oldItem;
    scroll = oldScroll;
    knowledgeMode = oldKnowledge;
    answered = oldAnswered;
    for (int i = 0; i < 4; i++)
      answerOrder[i] = oldOrder[i];
    gameOpen = oldGame;
  }
  // Keep the actual page identity when a configuration removes/reorders pages.
  for (size_t i = 0; i < pages.size(); ++i)
    if (pages[i].id == oldPageId) { page = int(i); break; }
  if (keepParentalHome) showHome();
  syncAudio();
  frameRequested = true;
  if (!gameOpen)
    game.close();
  return true;
}
void Ui::text(const String &s, int x, int y, int size, uint16_t color) {
  glyphText(displayText(s), x, y, size, color);
}
void Ui::glyphText(const String &s, int x, int y, int size, uint16_t color) {
  canvas->setCursor(x, y);
  canvas->setTextSize(size);
  canvas->setTextColor(color);
  canvas->print(s);
}
void Ui::body(const String &raw, int x, int y, int width, int height, const String &heading, uint16_t color, bool headingFont) {
  auto title = displayGlyphs(heading.c_str());
  auto s = title + (!title.empty() && raw.length() ? "\n\n" : "") + displayGlyphs(raw.c_str());
  int line = 0, drawn = 0, used = 0;
  size_t pos = 0;
  while (pos < s.size()) {
    bool emphasized = pos < title.size();
    bool large = headingFont && (title.empty() || emphasized);
    int lineHeight = large ? HeadingLineHeight : emphasized ? 12 : 10;
    int inkHeight = large ? HeadingHeight : lineHeight;
    if (line >= scroll && used + inkHeight > height) break;
    // Keep a separate margin for the scroll marker, including on quiz questions.
    auto row = fitDisplayLine(s, pos, width - (headingFont ? 8 : 0), large);
    if (line++ >= scroll) {
      auto glyphs = s.substr(pos, row.end - pos);
      if (large)
        printHeadingLine(*canvas, glyphs, x, y + used, row.bounds.left, emphasized ? Accent : color);
      else
        glyphText(glyphs.c_str(), x, y + used, 1, emphasized ? Accent : color);
      used += lineHeight;
      drawn++;
    }
    pos = row.next;
  }
  if (!drawn && scroll > 0) scroll = std::max(0, scroll - 1);
  if (pos < s.size()) text("v", x + width - 6, y + height - 8, 1, Accent);
}
void Ui::list(const std::vector<String> &labels, int x, int y, int width) {
  if (labels.empty()) {
    text("Noch keine Inhalte", x, y, 1, Muted);
    return;
  }
  selection = constrain(selection, 0, int(labels.size()) - 1);
  int start = (selection / 4) * 4;
  for (int i = start; i < int(labels.size()) && i < start + 4; i++) {
    int yy = y + (i - start) * (y > 60 ? 14 : 19);
    if (i == selection)
      canvas->fillRoundRect(x - 4, yy - 3, width, y > 60 ? 13 : 18, 4, Accent);
    String label = displayText(labels[i]);
    int max = width / 6 - 2;
    if (label.length() > unsigned(max))
      label = label.substring(0, max - 2) + "..";
    glyphText(label, x, yy, 1, i == selection ? Background : 0xffff);
  }
}
String Ui::assetOfType(const char *type) {
  if (!manifests) return "";
  for (JsonPairConst p : manifests->as<JsonObjectConst>()) {
    if (p.value()["definition"]["type"] == type &&
        (String(type) != "chill" || validChill(p.value()["definition"], p.value()["files"])))
      return p.key().c_str();
  }
  return "";
}
bool Ui::drawSidebarAvatar(const String &pageId, int x, int y) {
  String id = state["config"]["avatar"] | "dragon";
  if (!id.startsWith("avatar-"))
    id = "avatar-" + id;
  int version = state["assets"][id] | 0;
  if (!version)
    return false;
  JsonVariantConst manifest = manifestFor(id);
  JsonObjectConst def = manifest["definition"];
  if (def.isNull() || def["type"] != "avatar")
    return false;
  auto resolve = [&](const String &path) {
    for (JsonObjectConst file : manifest["files"].as<JsonArrayConst>())
      if (file["path"] == path)
        return storage.blob(file["sha256"].as<String>());
    return String();
  };
  String path = avatarPageImage(manifest, pageId.c_str()).c_str();
  if (!path.length())
    return false;
  // Do not retain an image from the previous page or avatar while decoding.
  return avatar.draw(*canvas, resolve(path), path, x, y, 80, 80, false, Panel, true, false);
}
// Seven-pixel page glyphs; a moving window keeps the active page visible.
static const uint8_t pageIcons[][7] = {
    {8, 28, 62, 127, 34, 42, 62},     // home
    {127, 65, 93, 65, 93, 65, 127},   // news
    {8, 42, 28, 127, 28, 42, 8},     // weather
    {8, 8, 28, 127, 28, 28, 42},     // aircraft
    {28, 34, 2, 12, 8, 0, 8},        // quiz
    {0, 62, 65, 93, 73, 65, 34},     // games
    {62, 65, 85, 65, 62, 16, 32},    // communication
    {54, 73, 73, 73, 73, 73, 62},    // knowledge
    {8, 42, 28, 99, 28, 42, 8},      // settings
    {2, 6, 14, 30, 62, 60, 24},
    {28, 34, 73, 77, 65, 34, 28},
    {65, 67, 69, 73, 81, 97, 127},
    {8, 28, 62, 127, 65, 93, 127},
    {2, 12, 62, 65, 93, 85, 62},       // radio
    {54, 73, 73, 127, 73, 73, 62}};   // learning: open book
static const char *pageIds[] = {"home", "news", "weather", "aircraft", "quiz", "games",
                                "communication", "knowledge", "settings", "chill", "time", "finance", "room", "radio", "learning"};
void Ui::observeNews(bool initial) {
  auto news = state["content"]["news"];
  int64_t bootEpoch = news["notificationBootEpoch"] | int64_t(0);
  if (initial || !bootEpoch || bootEpoch != network.newsBootEpoch.load()) return; // Offline snapshots never notify at startup.
  unsigned count = 0;
  String title;
  String newestPublished, target;
  // Process IDs in ascending order so an entire newly fetched batch is counted.
  std::vector<JsonObjectConst> articles;
  for (JsonObjectConst row : news["articles"].as<JsonArrayConst>()) articles.push_back(row);
  std::sort(articles.begin(), articles.end(), [](JsonObjectConst a, JsonObjectConst b) {
    String left = a["id"] | "", right = b["id"] | "";
    return strtoull(left.substring(5).c_str(), nullptr, 10) < strtoull(right.substring(5).c_str(), nullptr, 10);
  });
  for (auto row : articles) {
    const char *id = row["id"] | "";
    if (strncmp(id, "news_", 5)) continue;
    uint64_t number = strtoull(id + 5, nullptr, 10);
    if (newsNotifications.observe(number, row["fetchedEpoch"] | int64_t(0), bootEpoch)) {
      ++count;
      String published = row["published"] | "";
      if (!title.length() || published > newestPublished) { newestPublished = published; title = row["title"] | "News"; target = id; }
    }
  }
  bool enabled = std::any_of(pages.begin(), pages.end(), [](const Page &p) { return p.id == "news"; });
  if (count && enabled) notifications.submit({"news", "News", title.c_str(), "", Accent, NotificationSound::Plong, count, target.c_str()}, true);
}
void Ui::observeAircraft() {
  if (!network.copyAircraft(notificationAircraft)) return;
  auto snapshot = notificationAircraft.as<JsonObjectConst>();
  if (snapshot["stale"] == true || !snapshot["receivedMillis"].is<uint32_t>() ||
      !snapshot["center"]["latitude"].is<double>() || !snapshot["center"]["longitude"].is<double>()) return;
  double age = (snapshot["ageSeconds"] | 121.0) + uint32_t(millis() - snapshot["receivedMillis"].as<uint32_t>()) / 1000.0;
  if (!std::isfinite(age) || age < 0 || age > AircraftMaxPredictionSeconds) return;
  double homeLat = snapshot["center"]["latitude"], homeLon = snapshot["center"]["longitude"];
  double altitude = snapshot["center"]["altitudeMeters"] | 0.0;
  for (JsonObjectConst plane : snapshot["aircraft"].as<JsonArrayConst>()) {
    if (!plane["latitude"].is<double>() || !plane["longitude"].is<double>() || !plane["altitudeFeet"].is<double>()) continue;
    double lat = plane["latitude"], lon = plane["longitude"], feet = plane["altitudeFeet"];
    if (std::abs(homeLat) > 90 || std::abs(homeLon) > 180 || std::abs(lat) > 90 || std::abs(lon) > 180) continue;
    double observedAge = age + (plane["positionAgeSeconds"] | 0.0);
    if (!std::isfinite(observedAge) || observedAge < 0 || observedAge > AircraftMaxPredictionSeconds) continue;
    if (observedAge > 0 && !predictAircraft(lat, lon, plane["groundSpeedKnots"] | -1.0, plane["trackDegrees"] | NAN, observedAge)) {
      if (observedAge > 15) continue; // Fresh observations remain useful without course/speed.
    }
    double horizontal = aircraftDistanceKm(homeLat, homeLon, lat, lon);
    if (!aircraftProximity.observe(plane["hex"] | "", horizontal, feet, altitude, millis(), !aircraftBaseline)) continue;
    String identity = plane["registration"] | "";
    if (!identity.length()) identity = plane["callsign"] | "";
    if (!identity.length()) identity = plane["hex"] | "Flugzeug";
    String type = plane["type"] | "Typ unbekannt";
    String details = type + "\n";
    if (plane["groundSpeedKnots"].is<double>()) details += String(int(std::lround(plane["groundSpeedKnots"].as<double>() * 1.852))) + " km/h\n";
    else details += "Tempo ?\n";
    details += String(std::hypot(horizontal, (feet * 0.3048 - altitude) / 1000), 1) + " km";
    notifications.submit({"aircraft", identity.c_str(), details.c_str(), "", Accent, NotificationSound::Swish, 1, plane["hex"] | ""});
  }
  aircraftBaseline = true;
}
void Ui::openNotification(const Notification &message) {
  for (size_t i = 0; i < pages.size(); ++i) {
    if (pages[i].id != message.service.c_str()) continue;
    game.close(); gameOpen = false;
    chill.close();
    locked = menu = false;
    page = int(i); selection = item = scroll = 0;
    notice = "";
    selectedNewsId.clear(); selectedAircraftHex.clear();
    if (message.service == "time") { stopwatchView = false; timeEditing = false; }
    if (message.service == "news") selectedNewsId = message.target;
    if (message.service == "aircraft") { selectedAircraftHex = message.target; aircraftFrame.clear(); }
    if (message.service == "communication") {
      for (size_t row = 0; row < communication.count; ++row)
        if (std::to_string(communication.history[row].id) == message.target) item = int(communication.count - 1 - row);
    }
    return;
  }
}
void Ui::drawNotification(const Notification &message, int left, int top) {
  canvas->fillRect(left, top, 80, 80, Panel);
  auto heading = displayText(message.title.c_str());
  if (heading.length() > 13) heading = heading.substring(0, 11) + "..";
  glyphText(heading, left + 1, top + 2, 1, message.color);
  int bottom = top + (message.count > 1 ? 66 : 79);
  if (!message.symbol.empty() && message.text.empty()) {
    uint16_t ownAccent = Accent; Accent = message.color;
    chatSymbol(message.symbol.c_str(), left + 16, top + 22, 4);
    Accent = ownAccent;
  } else {
    String content = displayText(message.text.c_str());
    int y = top + 15;
    while (content.length() && y + 8 <= bottom) {
      int length = std::min(13, int(content.length()));
      int newline = content.indexOf('\n');
      if (newline >= 0 && newline < length) length = newline;
      else if (length < int(content.length())) {
        int space = content.lastIndexOf(' ', length);
        if (space > 0) length = space;
      }
      String row = content.substring(0, length);
      if (y + 18 > bottom && int(content.length()) > length) row = row.substring(0, 11) + "..";
      glyphText(row, left + 1, y, 1, message.color);
      content = content.substring(length);
      while (content.length() && (content[0] == ' ' || content[0] == '\n')) content = content.substring(1);
      y += 10;
    }
  }
  if (message.count > 1) text("+" + String(message.count - 1) + " weitere", left + 1, top + 69, 1, message.color);
}

void Ui::drawClock(int left, int y) {
  time_t now = time(nullptr);
  tm local{};
  localtime_r(&now, &local);
  char clock[8];
  if (now > 1700000000)
    strftime(clock, sizeof(clock), "%H:%M", &local);
  else
    strlcpy(clock, "--:--", sizeof(clock));
  // 22px high clock, larger than the old 16px font and still within 86px.
  const uint8_t segments[] = {0x3f, 0x06, 0x5b, 0x4f, 0x66, 0x6d, 0x7d, 0x07, 0x7f, 0x6f};
  for (int i = 0; i < 5; ++i) {
    int x = left + i * 16 - (i > 2 ? 8 : 0);
    if (i == 2) {
      canvas->fillRect(x + 1, y + 6, 2, 2, 0xffff);
      canvas->fillRect(x + 1, y + 15, 2, 2, 0xffff);
      continue;
    }
    uint8_t mask = clock[i] == '-' ? 0x40 : segments[clock[i] - '0'];
    if (mask & 1) canvas->fillRect(x + 2, y, 9, 2, 0xffff);
    if (mask & 2) canvas->fillRect(x + 11, y + 2, 2, 8, 0xffff);
    if (mask & 4) canvas->fillRect(x + 11, y + 12, 2, 8, 0xffff);
    if (mask & 8) canvas->fillRect(x + 2, y + 20, 9, 2, 0xffff);
    if (mask & 16) canvas->fillRect(x, y + 12, 2, 8, 0xffff);
    if (mask & 32) canvas->fillRect(x, y + 2, 2, 8, 0xffff);
    if (mask & 64) canvas->fillRect(x + 2, y + 10, 9, 2, 0xffff);
  }
  if (!network.timeSynced)
    canvas->drawPixel(left + 75, y + 20, Muted);
}
void Ui::sidebar() {
  canvas->fillRect(0, 0, 86, 142, Panel);
  for (int i = 0; i < 3; i++)
    canvas->drawFastVLine(7 + i * 3, 9 - i * 2, 2 + i * 2,
                          network.connected ? Accent : Muted);
  // No wired battery ADC: outline and dash explicitly mean unknown.
  canvas->drawRect(48, 4, 12, 7, Muted);
  canvas->drawFastVLine(60, 6, 3, Muted);
  canvas->drawFastHLine(52, 7, 4, Muted);
  if (network.busy)
    canvas->drawCircle(77, 7, 2, Accent);
  drawClock(7, 15);
  String avatarPage = locked || menu || pages.empty() ? "home" : pages[page].id;
  if (parentalStatus.warningMinutes) drawNotification(parentalWarning);
  else if (const auto *message = notifications.visible()) drawNotification(*message);
  else if (avatarPage != "chill" && !drawSidebarAvatar(avatarPage)) {
    text("Avatar", 25, 67, 1, Muted);
    text("wartet auf", 13, 80, 1, Muted);
    text("Sync", 31, 93, 1, Muted);
  }
  int active = menu ? constrain(selection, 0, int(pages.size()) - 1) : page;
  int count = std::min(10, int(pages.size()));
  int start = std::max(0, active - count + 1);
  int left = (86 - count * 8) / 2;
  for (int i = 0; i < count; ++i) {
    int index = start + i, glyph = 0, x = left + i * 8;
    for (size_t j = 0; j < sizeof(pageIds)/sizeof(pageIds[0]); ++j)
      if (pages[index].id == pageIds[j]) glyph = j;
    bool selected = !locked && index == active;
    bool unread = notifications.unread(pages[index].id.c_str());
    if (selected) canvas->fillRect(x, 119, 8, 11, Accent);
    else if (unread) canvas->drawRect(x, 119, 8, 11, Accent);
    for (int row = 0; row < 7; ++row)
      for (int col = 0; col < 7; ++col)
        if (pageIcons[glyph][row] & (1 << (6 - col)))
          canvas->drawPixel(x + col, 121 + row, selected ? Background : unread ? Accent : Muted);
  }
  String title = locked ? "Gesperrt" : menu ? "Menü" : pages[page].title;
  title = displayText(title);
  if (title.length() > 13) title = title.substring(0, 11) + "..";
  glyphText(title, (86 - title.length() * 6) / 2, 133, 1, Muted);
}
void Ui::startQuiz() {
  quizCatalog = -1;
  mathAnswer.reset();
  selection = item = scroll = quizDetail = 0;
  answered = false;
}
void Ui::chooseQuizCatalog(int index) {
  quizCatalog = index;
  auto questions = quiz["questions"].to<JsonArray>();
  JsonObjectConst chosen = quiz["catalogs"][index];
  if (index != int(quiz["catalogs"].size()) - 1) {
    JsonDocument catalog(&jsonRam);
    String package = chosen["package"] | "";
    JsonArrayConst rows;
    if (package.length()) {
      JsonObjectConst def = manifestFor(package)["definition"];
      storage.readJson(assets.resolve(package, state["assets"][package],
                                     def["questionsFile"] | "questions.json"), catalog, CatalogJsonLimit);
      rows = catalog["questions"].as<JsonArrayConst>();
    } else
      rows = state["content"]["quiz"]["questions"].as<JsonArrayConst>();
    collectQuizCatalog(questions, rows, state["config"]["age"] | 0,
                       package.length() ? JsonVariantConst() : chosen["id"].as<JsonVariantConst>(),
                       [] { return esp_random(); });
  }
  shuffleQuizQuestions(questionOrder, questions.size(), [] { return esp_random(); });
  item = 0;
  nextQuestion(0);
}
void Ui::nextQuestion(int delta) {
  quizTimer.reset();
  mathAnswer.reset();
  quizTrackingFailed = false;
  if (quizCatalog == int(quiz["catalogs"].size()) - 1) {
    auto math = generateMathQuestion(state["config"]["mathQuiz"]["operation"] | "add",
                                    state["config"]["mathQuiz"]["limit"] | 20,
                                    [] { return esp_random(); });
    auto rows = quiz["questions"].to<JsonArray>();
    auto q = rows.add<JsonObject>();
    q["q"] = math.question;
    q["explanation"] = math.explanation;
    q["result"] = math.result;
    questionOrder = {0};
  }
  int count = quiz["questions"].size();
  if (count && delta > 0 && item + delta >= count)
    shuffleQuizQuestions(questionOrder, count, [] { return esp_random(); });
  item = count ? (item + delta + count) % count : 0;
  selection = scroll = 0;
  answered = false;
  quizDetail = 0;
  for (int i = 0; i < 4; i++)
    answerOrder[i] = i;
  for (int i = 3; i > 0; i--)
    std::swap(answerOrder[i], answerOrder[esp_random() % (i + 1)]);
}
void Ui::recordQuizAnswer(uint32_t clickedAt) {
  JsonDocument attempt(&jsonRam);
  char eventId[33];
  snprintf(eventId, sizeof(eventId), "%08lx%08lx%08lx%08lx",
           (unsigned long)esp_random(), (unsigned long)esp_random(),
           (unsigned long)esp_random(), (unsigned long)esp_random());
  attempt["eventId"] = eventId;
  int index = questionOrder[item % questionOrder.size()];
  bool math = quizCatalog == int(quiz["catalogs"].size()) - 1;
  if (math)
    mathAnswerSnapshot(attempt, quiz["questions"][index], mathAnswer.value,
                       quizTimer.duration(clickedAt));
  else
    quizAnswerSnapshot(attempt, quiz["questions"][index], answerOrder, selection,
                       quizTimer.duration(clickedAt));
  JsonObjectConst catalog = quiz["catalogs"][quizCatalog];
  String package = catalog["package"] | "";
  attempt["kind"] = math ? "math" : "catalog";
  attempt["quizSetName"] = catalog["name"];
  attempt["questionIndex"] = index;
  attempt["firmwareVersion"] = FirmwareVersion;
  if (math) {
    attempt["quizSetId"] = "math";
    attempt["quizSetVersion"] = state["config"]["configVersion"];
    attempt["mathOperation"] = state["config"]["mathQuiz"]["operation"] | "add";
    attempt["mathLimit"] = state["config"]["mathQuiz"]["limit"] | 20;
  } else if (package.length()) {
    attempt["quizSetId"] = package;
    attempt["quizSetVersion"] = state["assets"][package];
  } else {
    attempt["quizSetId"] = catalog["id"].isNull() ? String("legacy")
                          : String("catalog-") + catalog["id"].as<String>();
    attempt["quizSetVersion"] = state["versions"]["quizVersion"];
  }
  if (network.timeSynced) {
    time_t now = time(nullptr);
    tm utc{};
    gmtime_r(&now, &utc);
    char timestamp[24];
    strftime(timestamp, sizeof(timestamp), "%Y-%m-%dT%H:%M:%SZ", &utc);
    attempt["answeredAt"] = timestamp;
  }
  quizTrackingFailed = !quizTracking.enqueue(attempt);
  if (quizTrackingFailed) log("QUIZ", "Answer could not be saved; queue full or storage unavailable");
}
static String timeLabel(uint64_t ms, bool hundredths = false) {
  char value[32];
  unsigned long seconds = ms / 1000;
  snprintf(value, sizeof(value), "%02lu:%02lu", seconds / 60, seconds % 60);
  return String(value) + (hundredths ? String(".") + (ms / 10 % 100 < 10 ? "0" : "") + String(unsigned(ms / 10 % 100)) : "");
}
void Ui::drawTime() {
  text(stopwatchView ? "Timer     [Stoppuhr]" : "[Timer]     Stoppuhr", 100, 8, 1, Accent);
  if (stopwatchView) {
    text(timeLabel(timeModule.elapsedMs(), true), 100, 30, 3, Accent);
    text(timeModule.measuring() ? "Läuft" : "Bereit / Pause", 100, 59, 1, Muted);
    text(String(timeModule.lapCount) + "/20 Runden", 280, 59, 1, Muted);
    int first = std::max(0, int(timeModule.lapCount) - 3 - lapScroll);
    for (int row = 0; row < 3 && first + row < int(timeModule.lapCount); ++row) {
      int i = first + row;
      text(String(i + 1) + ". " + timeLabel(timeModule.laps[i], true) + "  +" +
           timeLabel(timeModule.laps[i] - (i ? timeModule.laps[i - 1] : 0), true), 100, 78 + row * 16);
    }
    notice = timeModule.measuring() ? "OK Pause  R Runde  L ältere" : "OK Start  R ältere  L Reset";
    return;
  }
  // A ring of 60 beads empties clockwise, using the device accent throughout.
  unsigned beads = (uint64_t(timeModule.leftMs()) * 60 + timeModule.totalMs() - 1) / timeModule.totalMs();
  for (unsigned i = 0; i < 60; ++i) {
    float angle = i * 6.2831853f / 60 - 1.5707963f;
    canvas->fillCircle(151 + std::cos(angle) * 43, 77 + std::sin(angle) * 43, 2, i < beads ? Accent : Panel);
  }
  text(timeLabel(uint64_t(timeModule.secondsLeft()) * 1000), 122, 73, 2, Accent);
  const char *presets[] = {"1 Minute", "3 Minuten", "10 Minuten", "60 Minuten", "Eigene Zeit"};
  text(presets[timePreset], 217, 35, 2, Accent);
  if (timeEditing) {
    text(timeLabel(uint64_t(customSeconds) * 1000), 217, 61, 3);
    text(editSeconds ? "Sekunden ändern" : "Minuten ändern", 217, 92, 1, Muted);
    notice = "L/R Feld  Ob/Un ändern  OK starten";
  } else {
    text(timeModule.done() ? "Geschafft!" : timeModule.running() ? "Läuft auch im Hintergrund" : "Bereit / Pause", 217, 71);
    text("Ob/Un: Timer / Stoppuhr", 217, 103, 1, Muted);
    notice = "OK Start/Pause  L Zeitwahl  R Reset/Zeitwahl";
  }
}
void Ui::timeAction(const InputEvent &e) {
  if (timeEditing) {
    if (e.key == Key::Left || e.key == Key::Right) editSeconds = !editSeconds;
    int delta = (e.key == Key::Up) - (e.key == Key::Down);
    customSeconds = std::clamp(customSeconds + delta * (editSeconds ? 1 : 60), 1, int(TimeModule::MaxSeconds));
    if (e.key == Key::Center) {
      timeModule.setSeconds(customSeconds); timeModule.toggleTimer(millis()); timeEditing = false;
    }
    return;
  }
  if (e.key == Key::Up || e.key == Key::Down) { stopwatchView = !stopwatchView; return; }
  if (stopwatchView) {
    if (e.key == Key::Center) timeModule.toggleStopwatch(millis());
    if (e.key == Key::Right) {
      if (timeModule.measuring()) { timeModule.lap(millis()); lapScroll = 0; }
      else lapScroll = (lapScroll + 3) % std::max(1, int(timeModule.lapCount));
    }
    if (e.key == Key::Left) {
      if (timeModule.measuring()) lapScroll = (lapScroll + 3) % std::max(1, int(timeModule.lapCount));
      else { timeModule.resetStopwatch(); lapScroll = 0; }
    }
    return;
  }
  if (e.key == Key::Center) {
    if (timePreset == 4 && !timeModule.running() && timeModule.leftMs() == timeModule.totalMs()) timeEditing = true;
    else timeModule.toggleTimer(millis());
  }
  if (e.key == Key::Right && (timeModule.running() || timeModule.leftMs() != timeModule.totalMs())) {
    timeModule.resetTimer(); return;
  }
  if ((e.key == Key::Left || e.key == Key::Right) && !timeModule.running() && timeModule.leftMs() == timeModule.totalMs()) {
    timePreset = (timePreset + (e.key == Key::Right ? 1 : 4)) % 5;
    const uint32_t seconds[] = {60, 180, 600, 3600, uint32_t(customSeconds)};
    timeModule.setSeconds(seconds[timePreset]);
  }
}
void Ui::drawPage(const String &id) {
  if (id == "radio") { drawRadio(); return; }
  if (id == "podcasts") { drawPodcasts(); return; }
  if (id == "time") { drawTime(); return; }
  auto content = state["content"].as<JsonObject>();
  if (id == "home") {
    String child = state["config"]["childName"] | "";
    if (!child.length())
      child = state["config"]["name"] | "du";
    glyphText("Hallo " + displayText(child).substring(0, 18) + "!", 94, 12, 2, Accent);
    int row = 0;
    JsonObject slots = state["config"]["homeSlots"].as<JsonObject>();
    for (JsonPair slot : slots) {
      String kind = slot.value().as<String>(), label;
      if (kind == "weather" && !content["weather"]["current"].isNull())
        label = "Wetter: " + String(content["weather"]["current"]["temperature"].as<float>(), 0) +
                " Grad";
      if (kind == "news_count")
        label = "News: " + String(content["news"]["articles"].size());
      if (kind == "question_of_day")
        label = "Quiz: Katalog wählen";
      if (label.length())
        text(label, 94, 44 + (row++) * 14);
    }
    if (state["config"]["deviceId"].isNull())
      body("Willkommen! WLAN und Geräte-ID in LocalConfig.h einrichten. Danach hier offline "
           "weiter nutzen.",
           94, 46, 290, 55);
  } else if (id == "news") {
    auto rows = content["news"]["articles"].as<JsonArray>();
    if (!selectedNewsId.empty()) {
      int index = notificationTargetIndex(rows, "id", selectedNewsId);
      if (index < 0) { body("Der gemeldete Artikel ist nicht mehr verfügbar."); return; }
      item = index;
    }
    if (!rows.size()) {
      body("Noch keine Nachrichten gespeichert.");
      return;
    }
    item = (item + rows.size()) % rows.size();
    auto a = rows[item];
    String image = a["image"] | "", hash = state["images"][image] | "";
    bool shown = hash.length() && picture.draw(*canvas, storage.blob(hash), image, 320, 12, 96, 80);
    body(String(a["summary"] | "") + "\n" +
             String(a["source"] | "") + " | " + String(a["published"] | ""),
         94, 12, shown ? 216 : 326, 112, a["title"] | "", 0xffff, true);
  } else if (id == "room") {
    drawRoom();
  } else if (id == "finance") {
    drawFinance();
  } else if (id == "weather") {
    auto w = content["weather"];
    if (w["current"].isNull()) {
      body("Wetter wartet auf den ersten Sync.");
      return;
    }
    auto current = w["current"];
    int code = current["weatherCode"] | -1;
    bool day = current["isDay"] | true;
    String unit = w["unit"] | "C";
    auto number = [](JsonVariantConst value) -> String {
      return value.is<double>() && std::isfinite(value.as<double>()) ? String(value.as<double>(), 0) : String("?");
    };
    glyphText("JETZT | " + displayText(String(w["location"] | "")).substring(0, 25), 94, 8, 1, Accent);
    drawWeatherIcon(*canvas, code, day, 94, 20, 48, Background);
    String temperature = number(current["temperature"]);
    text(temperature, 150, 25, 2);
    int degreeX = 150 + temperature.length() * 12 + 4;
    canvas->drawCircle(degreeX, 29, 2, 0xffff);
    text(unit, degreeX + 8, 25, 2);
    text(weatherLabel(code, day), 150, 47, 1, Muted);
    text("Wind " + number(current["windSpeed"]) + " km/h", 94, 67, 1, Muted);
    text("Regen " + number(w["today"]["precipitationProbability"]) + "%", 210, 67, 1, Muted);
    canvas->fillRoundRect(94, 79, 204, 43, 5, Panel);
    auto tomorrow = w["tomorrow"];
    String forecastDate = tomorrow["date"] | "";
    text("MORGEN" + (forecastDate.length() == 10 ? " " + forecastDate.substring(8, 10) + "." + forecastDate.substring(5, 7) + "." : ""),
         139, 82, 1, Accent);
    if (!tomorrow.isNull()) {
      int tomorrowCode = tomorrow["weatherCode"] | -1;
      drawWeatherIcon(*canvas, tomorrowCode, true, 98, 84, 35, Panel);
      text(weatherLabel(tomorrowCode), 139, 92, 1);
      text(number(tomorrow["min"]) + " bis " + number(tomorrow["max"]) + " " + unit, 139, 102, 1);
      text("Regen " + number(tomorrow["precipitationProbability"]) + "%", 139, 112, 1, Muted);
    } else {
      drawWeatherIcon(*canvas, -1, true, 98, 84, 35, Panel);
      text("Vorhersage fehlt", 139, 101, 1, Muted);
    }
    String weatherUpdated = w["updated"] | "";
    auto radar = content["weatherRadar"];
    String hash = radar["hash"] | "";
    bool shown = radar["mapWidthKm"] == RadarWidthKm && digestValid(hash.c_str()) &&
                 picture.draw(*canvas, "/radar/" + hash, "radar.png", 308, 8, 112, 112);
    bool radarStale = radar["stale"] == true || !network.connected;
    if (!shown) {
      canvas->drawRect(308, 8, 112, 112, Muted);
      text("Regenradar", 314, 43, 1, Muted);
      text(hash.length() && radar["mapWidthKm"] != RadarWidthKm ? "Server-Update" : "nicht verfügbar", 314, 58, 1, Muted);
    } else {
      String updated = radar["updated"] | "";
      tm observed{};
      if (strptime(updated.c_str(), "%Y-%m-%dT%H:%M:%S", &observed)) {
        time_t stamp = utcTimestamp(observed.tm_year + 1900, observed.tm_mon + 1,
                                    observed.tm_mday, observed.tm_hour, observed.tm_min, observed.tm_sec);
        radarStale = radarStale || !network.timeSynced || time(nullptr) - stamp > 1800;
      }
    }
    canvas->fillRect(360, 8, 9, 9, Panel);
    text("N", 362, 8, 1, Muted);
    text(String("Stand ") + weatherUpdated.substring(11, 16) +
         (w["stale"] == true || !network.connected ? " alt" : "") +
         (shown ? " | Radar " + String(radar["updated"] | "").substring(11, 16) + (radarStale ? " alt" : "") : "") + " UTC",
         94, 124, 1, Muted);
  } else if (id == "aircraft") {
    if (aircraftFrame.isNull() || elapsed(millis(), lastAircraftFrame, 2000)) {
      if (!network.copyAircraft(aircraftFrame)) aircraftFrame.set(content["aircraft"]);
      lastAircraftFrame = millis();
      double age = aircraftFrame["ageSeconds"] | 0.0;
      if (aircraftFrame["receivedMillis"].is<uint32_t>())
        age += uint32_t(millis() - aircraftFrame["receivedMillis"].as<uint32_t>()) / 1000.0;
      else age = AircraftMaxPredictionSeconds + 1; // An offline snapshot has no monotonic time anchor.
      for (JsonObject plane : aircraftFrame["aircraft"].as<JsonArray>()) {
        double lat = plane["latitude"] | 999.0, lon = plane["longitude"] | 999.0;
        double observedAge = age + (plane["positionAgeSeconds"] | 0.0);
        bool predicted = aircraftFrame["receivedMillis"].is<uint32_t>() && predictAircraft(lat, lon, plane["groundSpeedKnots"] | -1.0,
                                          plane["trackDegrees"] | NAN, std::min(observedAge, AircraftMaxPredictionSeconds));
        plane["predicted"] = predicted;
        plane["oldPosition"] = observedAge > AircraftMaxPredictionSeconds;
        plane["latitude"] = lat;
        plane["longitude"] = lon;
        if (aircraftFrame["center"]["latitude"].is<double>() &&
            aircraftFrame["center"]["longitude"].is<double>())
          plane["distanceKm"] = aircraftDistanceKm(aircraftFrame["center"]["latitude"],
              aircraftFrame["center"]["longitude"], lat, lon);
      }
    }
    auto snapshot = aircraftFrame.as<JsonObject>();
    auto rows = snapshot["aircraft"].as<JsonArray>();
    if (!selectedAircraftHex.empty()) {
      int index = notificationTargetIndex(rows, "hex", selectedAircraftHex);
      if (index < 0) { body("Das gemeldete Flugzeug ist nicht mehr im Radar verfügbar."); return; }
      item = index;
    }
    bool centered = snapshot["center"]["latitude"].is<double>() &&
                    snapshot["center"]["longitude"].is<double>();
    double lat = snapshot["center"]["latitude"] | 0.0;
    double lon = snapshot["center"]["longitude"] | 0.0;
    centered = centered && std::isfinite(lat) && std::isfinite(lon) && std::abs(lat) <= 85 &&
               std::abs(lon) <= 180;
    constexpr int cx = 364, cy = 64, pixels = 55;
    canvas->fillRect(308, 8, 112, 112, Panel);
    if (centered) {
      for (int km = RadarRingStepKm; km <= RadarWidthKm / 2; km += RadarRingStepKm)
        canvas->drawCircle(cx, cy, radarRingPixels(km, pixels), Muted);
      canvas->drawFastVLine(cx, cy - pixels, 2 * pixels + 1, Muted);
      canvas->drawFastHLine(cx - pixels, cy, 2 * pixels + 1, Muted);
      canvas->fillCircle(cx, cy, 2, 0xffff);
      if (rows.size()) item = (item + rows.size()) % rows.size();
      int index = 0;
      for (JsonObject plane : rows) {
        int dx, dy;
        bool selected = index++ == item;
        if (!plane["latitude"].is<double>() || !plane["longitude"].is<double>() ||
            !radarOffset(lat, lon, plane["latitude"], plane["longitude"], pixels, dx, dy))
          continue;
        int x = cx + dx, y = cy + dy;
        int mark = std::min(6, std::min(55 - std::abs(dx), 55 - std::abs(dy)));
        uint16_t color = selected ? 0xffe0 : Accent;
        if (plane["trackDegrees"].is<double>() && std::isfinite(plane["trackDegrees"].as<double>())) {
          double heading = plane["trackDegrees"].as<double>() * 3.141592653589793 / 180;
          int hx = std::lround(std::min(4, mark) * std::sin(heading)), hy = -std::lround(std::min(4, mark) * std::cos(heading));
          canvas->drawLine(x - hx, y - hy, x + hx, y + hy, color);
          canvas->drawLine(x - hy, y + hx, x + hy, y - hx, color);
          canvas->drawPixel(x + hx, y + hy, color);
        } else
          canvas->fillCircle(x, y, std::min(2, mark), color);
        if (selected) canvas->drawCircle(x, y, mark, color);
      }
    } else {
      text("Standort fehlt", 314, 52, 1, Muted);
      text("Server-Sync", 320, 66, 1, Muted);
    }
    canvas->fillRect(cx - 4, 8, 9, 9, Panel);
    text("N", cx - 2, 8, 1, Muted);
    if (!rows.size()) {
      body("Keine Flugzeuge im gespeicherten Umkreis.", 94, 12, 204, 100);
      return;
    }
    item = (item + rows.size()) % rows.size();
    auto a = rows[item];
    String route;
    if (!a["originName"].isNull()) route += "\nStart: " + String(a["originName"].as<const char *>());
    if (!a["destinationName"].isNull()) route += "\nZiel: " + String(a["destinationName"].as<const char *>());
    String altitude = a["altitudeFeet"].isNull() ? String("?") : String(a["altitudeFeet"].as<double>() * 0.3048, 0);
    String speed = a["groundSpeedKnots"].isNull() ? String("?") : String(a["groundSpeedKnots"].as<double>() * 1.852, 0);
    body(String(a["typeName"] | "Unbekannter Flugzeugtyp") +
         "\nEntfernung: " + String(a["distanceKm"].isNull() ? a["distanceNm"].as<double>() * 1.852 : a["distanceKm"].as<double>(), 1) +
         " km\nHöhe: " + altitude + " m\nTempo: " + speed + " km/h" + route,
         94, 8, 204, 110, a["callsign"] | a["registration"] | a["hex"] | "Flugzeug", 0xffff, true);
    text(a["oldPosition"] == true ? "Alte Position" : a["predicted"] == true ? "Position geschätzt" : "Gemeldete Position",
         94, 124, 1, Muted);
  } else if (id == "quiz") {
    if (quizCatalog < 0) {
      text("Katalog auswählen", 94, 12, 1, Accent);
      std::vector<String> labels;
      for (JsonObjectConst c : quiz["catalogs"].as<JsonArrayConst>())
        labels.push_back(c["name"] | "Quiz");
      list(labels, 94, 35, 326);
      notice = "Oben/Unten: Auswahl | Mitte: starten";
      return;
    }
    auto rows = quiz["questions"].as<JsonArray>();
    if (!rows.size()) {
      body("Noch keine passenden Quizfragen.\nMitte: Katalogauswahl");
      return;
    }
    auto q = rows[questionOrder[item % questionOrder.size()]];
    bool math = quizCatalog == int(quiz["catalogs"].size()) - 1;
    if (quizDetail) {
      body(quizDetail == 1 ? String(q["q"] | "") : String(q["a"][answerOrder[selection]] | ""), 94,
           12, 326, 110, "", 0xffff, quizDetail == 1);
      notice = "Oben/Unten: lesen | Mitte: zurück";
      return;
    }
    if (answered) {
      notice = "Hoch/Runter: lesen | Rechts: weiter | OK: Kataloge";
      if (quizTrackingFailed) notice = "Tracking: Antwort konnte nicht gespeichert werden";
      bool correct = math ? mathAnswer.correct(q["result"].as<int>()) : answerOrder[selection] == 0;
      body(String(correct ? "Richtig!\n" : "Gute Idee! Richtig ist:\n") +
           (math ? String(q["result"].as<int>()) : String(q["a"][0] | "")) + "\n" + String(q["explanation"] | "") +
           "\nRechts: weiter | Mitte: Kataloge");
    } else if (math) {
      body(q["q"] | "", 94, 12, 326, HeadingHeight, "", 0xffff, true);
      text(mathAnswer.value.empty() ? "_" : mathAnswer.value.c_str(), 94, 42, 2, Accent);
      text(String("< ") + char('0' + mathAnswer.digit) + " >", 94, 72, 2);
      text("Oben: + | Unten: löschen", 94, 102);
      notice = "Links/Rechts: Ziffer | Mitte: bestätigen";
    } else {
      body(q["q"] | "", 94, QuizQuestionTop, 326, HeadingLineHeight + HeadingHeight, "", 0xffff, true);
      std::vector<String> labels;
      for (int i : answerOrder)
        labels.push_back(q["a"][i] | "");
      list(labels, 94, QuizAnswersTop, 326);
    }
  } else if (id == "games" || id == "learning") {
    if (syllableOpen && id == "learning")
      syllableTrainer.draw(*canvas, Accent);
    else if (gameOpen) {
      game.draw(*canvas, 94, 10, Accent);
      if (game.isLocalArcade())
        notice = game.arcadeHint();
    } else {
      std::vector<String> labels;
      auto available = id == "learning" ? enabledLearningApps(state["config"]) : enabledGames(state["config"], true);
      for (const auto &id : available)
        labels.push_back(gameTitle(id.c_str()));
      if (labels.empty())
        body(id == "learning" ? "Keine Lernanwendungen freigegeben." : "Keine Spiele freigegeben.");
      else {
        list(labels);
        const int first = (selection / 4) * 4;
        for (int i = first; i < int(available.size()) && i < first + 4; ++i)
          if (available[i] == "rangierwerk")
            drawRangierwerkIcon(*canvas, 403, 21 + (i - first) * 19, i == selection ? 0xffff : Accent);
      }
    }
  } else if (id == "communication") {
    if (!communication.enabled) {
      body("Gruppenchat ist ausgeschaltet.");
      return;
    }
    auto messages = communication.messages();
    if (!messages.size()) chatChoice.icons = true;
    if (chatChoice.icons) {
      for (size_t i = 0; i < ChatIconCount; ++i) {
        int x = 94 + (i % ChatIconColumns) * 20;
        int y = 66 + (i / ChatIconColumns) * 18;
        if (int(i) == chatChoice.icon) canvas->drawRect(x, y, 20, 18, Accent);
        chatSymbol(ChatIcons[i].symbol, x + 4, y + 3);
      }
      text(String(ChatIcons[chatChoice.icon].label) + " | Mitte: senden", 94, 123, 1, Accent);
    } else {
      chatChoice.text = constrain(chatChoice.text, 0, int(messages.size()) - 1);
      chatSymbol(messages[chatChoice.text]["symbol"] | "", 94, 72);
      body(messages[chatChoice.text]["text"] | "", 112, 72, 308, 35);
      text("Hoch/Runter: Texte + Icons | Mitte: senden", 94, 123, 1, Muted);
    }
    if (communication.count) {
      auto &last =
          communication.history[communication.count - 1 - std::min(size_t(std::max(0, item)), communication.count - 1)];
      uint16_t senderColor = accentColor(last.accent);
      glyphText(displayText(last.mine ? "Ich (gesendet)" : last.name).substring(0, 40), 94, 10, 1, senderColor);
      int old = scroll;
      scroll = 0;
      uint16_t ownAccent = Accent; Accent = senderColor;
      chatSymbol(last.symbol, 94, 26, last.text[0] ? 1 : 2);
      body(last.text, 112, 26, 252, 28, "", senderColor);
      auto portrait = chatAvatarBlob(manifestFor("communication-avatars"), last.avatarImage);
      bool shown = !portrait.empty() && senderAvatar.draw(*canvas, storage.blob(portrait.c_str()),
          "sender.png", 372, 6, 48, 48, true, Background, true, false, true);
      if (!shown) {
        canvas->fillCircle(396, 20, 7, senderColor);
        canvas->fillRoundRect(383, 31, 26, 18, 6, senderColor);
      }
      Accent = ownAccent;
      scroll = old;
    } else
      text("Gemeinsamer Gruppenchat", 94, 15, 1, Muted);
    switch (communication.sendStatus.load()) {
    case RelaySendStatus::Queued: notice = network.connected ? "Wird an Homeserver gesendet..." : "Nachricht wartet auf WLAN"; break;
    case RelaySendStatus::Sent: notice = "Vom Homeserver bestätigt"; break;
    case RelaySendStatus::Retrying: notice = "Senden wird erneut versucht..."; break;
    case RelaySendStatus::LocalBlocked: notice = "Kurz warten / Sendewarteschlange voll"; break;
    case RelaySendStatus::Rejected: notice = "Server abgelehnt: Update / Vorlagen prüfen"; break;
    default: notice = communication.online ? "Homeserver-Relay verbunden" : "Warte auf Homeserver"; break;
    }
  } else if (id == "knowledge") {
    auto k = content["knowledge"];
    if (knowledgeMode == 0)
      list({"Gespeicherten Artikel lesen", "Suchen", "Zufälligen Artikel laden",
            "Weiterführende Artikel"});
    if (knowledgeMode == 1) {
      String image = k["image"] | "", hash = state["images"][image] | "";
      bool shown = hash.length() &&
                   picture.draw(*canvas, storage.blob(hash), image, 308, 12, 112, 100, true);
      body(String(k["text"] | "") +
           "\n\nQuelle: " + String(k["sourceName"] | k["source"] | "") + "\n" +
           String(k["originalUrl"] | "") + "\n" + String(k["license"] | ""),
           94, 12, shown ? 204 : 326, 110, k["title"] | "Noch kein Artikel");
    }
    if (knowledgeMode == 2) {
      text(query, 94, 20, 2, Accent);
      const char *alphabet = "abcdefghijklmnopqrstuvwxyz ";
      text(String("< ") + alphabet[character] + " >", 94, 55, 2);
      text("Oben: + | Unten: löschen", 94, 86);
    }
    if (knowledgeMode == 3 || knowledgeMode == 4) {
      auto rows =
          (knowledgeMode == 3 ? content["knowledgeSearch"]["results"] : k["links"]).as<JsonArray>();
      std::vector<String> labels;
      for (JsonObject row : rows)
        labels.push_back(row["title"] | "");
      list(labels);
    }
  } else if (id == "settings") {
    if (wifiVisible) { drawWifi(); return; }
    if (calibrationVisible) {
      drawCalibration();
    } else if (diagnosticsVisible()) {
      drawInputDiagnostics();
    } else if (selection == 4) {
      const auto memory = memorySnapshot();
      text("Speicher (belegt / gesamt)", 122, 12, 1, Accent);
      text("Flash (Firmware): " + memoryLabel(memory.flash), 122, 38);
      text("LittleFS: " + memoryLabel(memory.littlefs), 122, 62);
      text("PSRAM: " + memoryLabel(memory.psram), 122, 86);
      notice = "Hoch: Einstellungen | Runter: Taster / MPU";
    } else {
      list({"Licht: " + String(brightness * 100 / 255) + "%",
            "Lautstärke: " + String(audio.volume.load()) + "%", "Jetzt synchronisieren",
            "Info / Geräte-ID", "Speicher", "Taster / MPU (Mitte öffnet)", "MPU kalibrieren", "WLAN einrichten"});
      text("Runter: Speicher / Taster / MPU", 94, 104, 1, Muted);
    }
    if (selection == 3)
      notice = String(deviceSettings.deviceId) + " | " + FirmwareVersion +
               (motion.available ? " | IMU OK" : " | IMU fehlt");
  }
}
void Ui::chatSymbol(const String &symbol, int x, int y, int scale) {
  const uint16_t *rows = chatSymbolRows(symbol.c_str());
  if (!rows) return;
  for (int yy = 0; yy < 12; ++yy)
    for (int xx = 0; xx < 12; ++xx)
      if (rows[yy] & (1 << (11 - xx)))
        canvas->fillRect(x + xx * scale, y + yy * scale, scale, scale, Accent);
}
void Ui::drawCalibration() {
  text("MPU kalibrieren", 94, 10, 1, Accent);
  if (!motion.available) { body("MPU nicht erreichbar (I2C).", 94, 35); }
  else if (motion.calibration.step == 3) {
    body(motion.calibrationSaved ? "Ausrichtung im NVS gespeichert.\nAuch nach Neustart und OTA aktiv." :
        "Speichern fehlgeschlagen.\nMitte: erneut speichern.", 94, 35);
  } else {
    static const char *poses[] = {
      "Gerät flach ablegen, Display oben.",
      "Rechte Gerätekante nach unten.\nLinke Kante senkrecht darüber.",
      "Untere Gerätekante nach unten.\nObere Kante senkrecht darüber."};
    text("Position " + String(motion.calibration.step + 1) + " / 3", 94, 28, 1, Accent);
    body(poses[motion.calibration.step], 94, 46, 326, 44);
    text(motion.calibration.collecting ? "Ruhig halten: misst automatisch..." :
         motion.calibration.rejected ? "Position passt nicht. Mitte: erneut." :
         "Mitte: messen (1 Sekunde ruhig halten)", 94, 98, 1, Muted);
  }
  notice = "Links Mitte: zurück";
}
void Ui::drawInputDiagnostics() {
  text("Taster / MPU", 94, 8, 1, Accent);
  if (diagnosticLastKey.length())
    text("Zuletzt: " + diagnosticLastKey, 184, 8, 1, Muted);
  text(motion.available ? "IMU OK" : "IMU fehlt", 348, 8, 1,
       motion.available ? Accent : Muted);
  for (int side = 0; side < 2; ++side) {
    int y = 28 + side * 18;
    text(side ? "R:" : "L:", 94, y);
    for (int key = 0; key < 5; ++key) {
      bool held = heldButtons & (uint16_t(1) << (side * 5 + key));
      int x = 116 + key * 60;
      if (held)
        canvas->fillRoundRect(x - 2, y - 3, 56, 15, 3, Accent);
      int pin = side ? deviceSettings.rightKeys[key] : deviceSettings.leftKeys[key];
      text(String(DiagnosticKeys[key]) + ":" + String(pin), x, y, 1, held ? Background : 0xffff);
    }
  }
  auto axes = [&](const char *label, float x, float y, float z, int yPos) {
    char line[56];
    snprintf(line, sizeof(line), "%s X%+.2f Y%+.2f Z%+.2f", label, double(x), double(y), double(z));
    text(line, 94, yPos);
  };
  if (motion.available) {
    axes("A roh g:", motion.rawX, motion.rawY, motion.rawZ, 64);
    axes("A cfg g:", motion.x, motion.y, motion.z, 77);
    axes("G roh d/s:", motion.rawGx, motion.rawGy, motion.rawGz, 90);
    axes("G cfg d/s:", motion.gx, motion.gy, motion.gz, 103);
  } else {
    text("MPU nicht erreichbar (I2C)", 94, 70, 1, Muted);
    text("Taster bleiben prüfbar.", 94, 88, 1, Muted);
  }
  char mounting[48];
  snprintf(mounting, sizeof(mounting), "XY-Tausch:%u XYZ:%+d,%+d,%+d",
           unsigned(deviceSettings.swapXY), int(deviceSettings.xSign), int(deviceSettings.ySign),
           int(deviceSettings.zSign));
  text(motion.hasCalibration() ? "Ausrichtung: Kalibrierung aus NVS" : mounting, 94, 119, 1, Muted);
  notice = "Mitte 2s halten: zurück";
}
void Ui::showHome() {
  auto home = std::find_if(pages.begin(), pages.end(), [](const Page &p) { return p.id == "home"; });
  if (home != pages.end()) {
    page = int(home - pages.begin());
  } else {
    page = int(pages.size());
    pages.push_back({"home", "Home", 0});
    parentalHomeAdded = true;
  }
}

void Ui::updateParentalControls() {
  uint32_t policy = network.parentalControls();
  time_t now = network.timeSynced ? time(nullptr) : 0;
  if (policy == lastParentalPolicy && now == lastParentalTime) return;
  lastParentalPolicy = policy;
  lastParentalTime = now;
  auto next = evaluateParentalControls(ParentalControlsSettings::unpack(policy), now);
  if (next.warningMinutes != parentalStatus.warningMinutes) {
    if (next.warningMinutes > 0) {
      parentalWarning.title = "Ruhezeit";
      parentalWarning.text = "Wechsel in den Chill-Modus in " + std::to_string(next.warningMinutes) +
                             (next.warningMinutes == 1 ? " Minute." : " Minuten.");
      parentalWarning.color = Accent;
    }
    frameRequested = true;
  }
  bool changed = parentalStatus.locked != next.locked;
  bool wasChill = chillVisible();
  parentalStatus = next;
  if (!changed) return;

  locked = menu = false;
  selection = item = scroll = 0;
  game.close();
  gameOpen = syllableOpen = false;
  roomControls.cancel();
  wifiVisible = inputDiagnostics = calibrationVisible = false;
  wifiEditor = {};
  motion.calibrationActive = false;
  notice = "";
  lastInput = millis();
  frameRequested = true;
  if (!wasChill) audio.stop();
  if (!parentalStatus.locked) {
    chill.close();
    showHome();
  }
}

void Ui::render() {
  if (!healthy)
    return;
  bool portrait = fallBlocksVisible();
  // Rotate drawing coordinates in the shared canvas. The panel keeps its
  // landscape transfer and offsets, so the physical left edge becomes the top.
  uint8_t rotation = portrait ? 3 : 0;
  if (canvas->getRotation() != rotation)
    canvas->setRotation(rotation);
  if (portrait) {
    canvas->fillScreen(Background);
    canvas->fillRect(0, 0, hw::NativeWidth, 112, Panel);
    drawClock(36, 5);
    int avatarLeft = (hw::NativeWidth - 80) / 2;
    if (parentalStatus.warningMinutes)
      drawNotification(parentalWarning, avatarLeft, 30);
    else if (!drawSidebarAvatar("games", avatarLeft, 30))
      text("Avatar wartet auf Sync", 5, 66, 1, Muted);
    game.drawFallBlocks(*canvas, Accent);
    canvas->flush();
    return;
  }
  if (chillVisible()) {
    String id = assetOfType("chill");
    chill.start(id, state["assets"][id] | 0, manifestFor(id), millis(), parentalStatus.locked);
    chill.draw(*canvas, millis(), !parentalStatus.locked);
    if (!parentalStatus.locked && (parentalStatus.warningMinutes || notifications.visible()))
      sidebar();
    canvas->flush();
    return;
  }
  chill.close();
  if (!locked && !menu && !pages.empty() && pages[page].id == "communication")
    communication.markRead();
  canvas->fillScreen(Background);
  sidebar();
  if (locked) {
    text("LEAP", 135, 40, 4, Accent);
    text("Mitte drücken zum Starten", 122, 99);
  } else if (menu) {
    std::vector<String> labels;
    for (auto &p : pages)
      labels.push_back(p.title);
    list(labels);
  } else {
    // Current page title lives below the sidebar navigation.
    drawPage(pages[page].id);
  }
  if (!locked && !menu && syllableOpen && !pages.empty() && pages[page].id == "learning") {
    canvas->flush();
    return;
  }
  if (!locked && !menu && gameOpen &&
      (game.isPet() || game.isSnakeMultiplayer() || game.isConnectFour() || game.isKitchen() || game.isCrabJourney() ||
       game.isDragonRun() || game.isMathLab() || game.isRoulette() || game.isRangierwerk() || game.isDiceGame() || game.isWaterSort())) {
    canvas->flush();
    return;
  }
  canvas->fillRect(86, 132, 342, 10, Panel);
  glyphText(notice.length() ? displayText(notice).substring(0, 52)
                       : displayText("L: Seiten / Menü   R: Wählen / OK"),
       94, 134, 1, Muted);
  canvas->flush();
  if (!locked && !menu && !pages.empty() && pages[page].id == "quiz" &&
      quizCatalog >= 0 && quiz["questions"].size() && !answered)
    quizTimer.shown(millis());
}
void Ui::saveSyllableMarks() {
  auto saved = syllableTrainer.saveMarks();
  prefs.putString("syllable-repeat", saved.c_str());
  if (prefs.getString("syllable-repeat", "!") == saved.c_str()) syllableTrainer.marksChanged = false;
  syllableSavedAt = millis();
}
void Ui::input(const InputEvent &e) {
  handleInput(e);
  syncAudio();
}
void Ui::handleInput(const InputEvent &e) {
  if (!healthy || bootLogoVisible)
    return; // A boot-time key press must not shorten the logo or unlock the UI.
  bool wasParentallyLocked = parentalStatus.locked;
  updateParentalControls();
  if (wasParentallyLocked && !parentalStatus.locked) return;
  lastInput = millis();
  radioIdle.input(lastInput);
  frameRequested = true;
  notice = "";
  if (parentalStatus.locked) {
    chill.input(e, millis(), false);
    return;
  }
  if (wifiVisible && !locked && !menu && !pages.empty() && pages[page].id == "settings" && !e.longPress) {
    wifiAction(e);
    return;
  }
  if (calibrationVisible && !locked && !menu) {
    if (!e.right && e.key == Key::Center) {
      calibrationVisible = false;
      motion.calibrationActive = false;
      selection = 6;
    } else if (e.right && e.key == Key::Center && !e.longPress && motion.available) {
      if (motion.calibration.step == 3) {
        if (!motion.calibrationSaved) motion.calibrationSaved = motion.saveCalibration();
      } else if (!motion.calibration.collecting) motion.calibration.capture();
    }
    return;
  }
  if (diagnosticsVisible()) {
    // Directions and short/900-ms centre presses are diagnostic input, not
    // navigation. Handle the explicit exit before the global long-press lock.
    if (e.key == Key::Center && e.longPress && e.heldMs >= Input::ExtendedCenterHoldMs) {
      inputDiagnostics = false;
      selection = 5;
    } else {
      int key = int(e.key);
      int pin = e.right ? deviceSettings.rightKeys[key] : deviceSettings.leftKeys[key];
      diagnosticLastKey = String(e.right ? "R " : "L ") + DiagnosticKeys[key] + ":" + String(pin);
    }
    return;
  }
  if (!locked && !menu && gameOpen && game.isRoulette() && !e.longPress) {
    if (game.rouletteInput(e)) {
      game.close();
      gameOpen = false;
    }
    return;
  }
  if (!locked && !menu && gameOpen && game.isKitchen()) {
    // Kitchen consumes both the regular hold and the two-second hold, so the
    // global lock handler cannot swallow its exit or act on the first 900 ms.
    if (game.kitchenInput(e)) {
      game.close();
      gameOpen = false;
      selection = scroll = 0;
    }
    return;
  }
  if (!locked && !menu && gameOpen && game.isDragonRun() && game.dragonInput(e))
    return;
  if (fallBlocksVisible() && game.fallBlocksInput(e))
    return;
  if (!locked && !menu && gameOpen && game.isLocalArcade() && !e.longPress &&
      (e.right || (game.isMinesweeper() && e.key == Key::Up))) {
    game.arcadeInput(e);
    return;
  }
  if (rangierwerkVisible()) {
    const bool lock = e.longPress && !e.right && e.key == Key::Center && e.heldMs >= Input::ExtendedCenterHoldMs;
    if (lock || game.rangierwerkInput(e)) {
      game.close();
      gameOpen = false;
      selection = scroll = 0;
      locked = lock;
      audio.stop();
    }
    return;
  }
  if (!locked && !menu && gameOpen && game.isCrabJourney() && game.crabInput(e))
    return;
  if (!locked && !menu && gameOpen && game.isWaterSort() && !e.longPress &&
      (e.right || e.key == Key::Center)) {
    if (game.waterSortInput(e)) {
      game.close();
      gameOpen = false;
    }
    return;
  }
  if (!locked && !menu && gameOpen && game.isDiceGame() && !e.longPress &&
      (e.right || e.key == Key::Center)) {
    if (game.diceInput(e)) {
      game.close();
      gameOpen = false;
    }
    return;
  }
  if (!locked && !menu && gameOpen && game.isMathLab() && !e.longPress &&
      (e.right || (e.key != Key::Left && e.key != Key::Right))) {
    if (game.mathLabInput(e)) {
      game.close();
      gameOpen = false;
      selection = scroll = 0;
    }
    return;
  }
  if (!locked && !menu && syllableOpen && e.right) {
    syllableTrainer.input(e, millis());
    if (syllableTrainer.marksChanged && e.longPress && e.key == Key::Center &&
        e.heldMs < Input::ExtendedCenterHoldMs) saveSyllableMarks();
    return;
  }
  // Only the kitchen uses the additional hold; other pages keep one long action.
  if (e.longPress && e.heldMs >= Input::ExtendedCenterHoldMs)
    return;
  if (e.longPress && e.right && podcastVisible()) {
    podcasts.action(e); return;
  }
  if (e.longPress) {
    if (!e.right && e.key == Key::Center) {
      locked = true;
      syllableOpen = false;
      wifiVisible=false; wifiEditor={};
      game.close();
      gameOpen = false;
      menu = false;
      audio.stop();
    }
    return;
  }
  if (locked) {
    if (e.key == Key::Center) {
      locked = false;
      menu = true;
      selection = page;
    }
    return;
  }
  if (!menu && !pages.empty() && pages[page].id == "chill") {
    if (!chill.active()) {
      String id = assetOfType("chill");
      chill.start(id, state["assets"][id] | 0, manifestFor(id), millis());
    }
    if (chill.input(e, millis())) {
      menu = true;
      selection = page;
      scroll = 0;
    }
    return;
  }
  if (menu) {
    if (e.key == Key::Up)
      selection--;
    if (e.key == Key::Down)
      selection++;
    selection = constrain(selection, 0, int(pages.size()) - 1);
    if (e.key == Key::Center) {
      page = selection;
      selection = item = scroll = 0;
      if (pages[page].id == "quiz")
        startQuiz();
      menu = false;
    }
    return;
  }
  if (!e.right && (radioVisible() || podcastVisible())) {
    int delta=AudioControls::volumeDelta(e.right,int(e.key));
    if (delta) {
      audio.volume=AudioControls::adjustVolume(audio.volume.load(),delta);
      dirtySettings=true; return;
    }
  }
  if (!e.right) {
    if (e.key == Key::Center) {
      if (syllableOpen) {
        syllableOpen = false;
        selection = scroll = 0;
        return;
      }
      if (gameOpen) {
        gameOpen = false;
        game.close();
        audio.stop();
        return;
      }
      menu = !menu;
      selection = page;
      scroll = 0;
      return;
    }
    if (e.key == Key::Left || e.key == Key::Right) {
      page = (page + pages.size() + (e.key == Key::Right ? 1 : -1)) % pages.size();
      selection = item = scroll = 0;
      answered = gameOpen = syllableOpen = false;
      if (pages[page].id == "quiz")
        startQuiz();
      game.close();
      knowledgeMode = 0;
      menu = false;
      audio.stop();
      return;
    }
  }
  if (e.right)
    action(e);
}
void Ui::action(const InputEvent &e) {
  String id = pages[page].id;
  int direction = (e.key == Key::Down) - (e.key == Key::Up);
  if (id == "radio") { radioAction(e); return; }
  if (id == "podcasts") { podcasts.action(e); return; }
  if (id == "room") { roomAction(e); return; }
  if (id == "time") { timeAction(e); return; }
  if (id == "quiz") {
    if (quizCatalog < 0) {
      selection = constrain(selection + direction, 0, int(quiz["catalogs"].size()) - 1);
      if (e.key == Key::Center) chooseQuizCatalog(selection);
      return;
    }
    if (!quiz["questions"].size()) {
      if (e.key == Key::Center) startQuiz();
      return;
    }
    if (quizDetail) {
      scroll = std::max(0, scroll + direction);
      if (e.key == Key::Center) {
        quizDetail = 0;
        scroll = 0;
      }
      return;
    }
    if (answered) {
      scroll = std::max(0, scroll + direction);
      if (e.key == Key::Center) startQuiz();
      else if (e.key == Key::Left || e.key == Key::Right)
        nextQuestion(e.key == Key::Left ? -1 : 1);
    } else if (quizCatalog == int(quiz["catalogs"].size()) - 1) {
      if (e.key == Key::Left) mathAnswer.left();
      if (e.key == Key::Right) mathAnswer.right();
      if (e.key == Key::Up) mathAnswer.append();
      if (e.key == Key::Down) mathAnswer.erase();
      uint32_t clickedAt = e.timestamped ? e.atMs : millis();
      if (e.key == Key::Center && !mathAnswer.value.empty() && quizTimer.accepts(clickedAt)) {
        recordQuizAnswer(clickedAt);
        answered = true;
        scroll = 0;
        auto q = quiz["questions"][questionOrder[item % questionOrder.size()]];
        audio.tone(mathAnswer.correct(q["result"].as<int>()) ? 880 : 220);
      }
    } else {
      selection = constrain(selection + direction, 0, 3);
      if (e.key == Key::Left || e.key == Key::Right) {
        quizDetail = e.key == Key::Left ? 1 : 2;
        scroll = 0;
      }
      uint32_t clickedAt = e.timestamped ? e.atMs : millis();
      if (e.key == Key::Center && quiz["questions"].size() && quizTimer.accepts(clickedAt)) {
        recordQuizAnswer(clickedAt);
        answered = true;
        scroll = 0;
        audio.tone(answerOrder[selection] == 0 ? 880 : 220);
      }
    }
  } else if (id == "games" || id == "learning") {
    if (gameOpen) {
      if (e.key == Key::Center && !game.active() && !game.isConnectFour()) {
        if (game.isSnake())
          game.start("snake");
        else {
          gameOpen = false;
          game.close();
        }
      } else
        game.input(e.key);
    } else {
      auto available = id == "learning" ? enabledLearningApps(state["config"]) : enabledGames(state["config"], true);
      selection = constrain(selection + direction, 0, std::max(0, int(available.size()) - 1));
      if (e.key == Key::Center && selection < int(available.size())) {
        if (available[selection] == "syllable_trainer") {
          syllableTrainer.configure(learningSettings(state["config"])["syllableTrainer"]);
          syllableOpen = true;
        } else {
          game.start(available[selection].c_str());
          // Existing target configuration is deliberately unchanged by the move.
          game.mathLabTargets(state["config"]["mathLab"]);
          gameOpen = true;
        }
      }
    }
  } else if (id == "communication") {
    if (!communication.enabled) return;
    if (e.key == Key::Left || e.key == Key::Right) {
      if (chatChoice.icons) chatChoice.horizontal(e.key == Key::Right ? 1 : -1);
      else item = constrain(item + (e.key == Key::Left ? 1 : -1), 0,
                            std::max(0, int(communication.count) - 1));
    }
    chatChoice.vertical(direction, int(communication.messages().size()));
    if (e.key == Key::Center) {
      bool sent = chatChoice.icons ? communication.sendIcon(chatChoice.icon)
                                   : communication.send(chatChoice.text);
      notice = sent ? "Wird an Homeserver gesendet..." : "Senden derzeit nicht möglich";
    }
  } else if (id == "knowledge") {
    if (knowledgeMode == 0) {
      selection = constrain(selection + direction, 0, 3);
      if (e.key == Key::Center) {
        scroll = 0;
        if (selection == 0)
          knowledgeMode = 1;
        if (selection == 1)
          knowledgeMode = 2;
        if (selection == 2) {
          notice = network.connected && network.knowledge("/knowledge/random")
                       ? "Artikel wird geladen"
                       : "Offline: letzter Artikel";
          knowledgeMode = 1;
        }
        if (selection == 3)
          knowledgeMode = 4;
        selection = 0;
      }
    } else if (knowledgeMode == 1) {
      scroll = std::max(0, scroll + direction);
      if (e.key == Key::Center) {
        knowledgeMode = 0;
        selection = 0;
      }
    } else if (knowledgeMode == 2) {
      if (e.key == Key::Left)
        character = (character + 26) % 27;
      if (e.key == Key::Right)
        character = (character + 1) % 27;
      if (e.key == Key::Up && query.length() < 40)
        query += "abcdefghijklmnopqrstuvwxyz "[character];
      if (e.key == Key::Down && query.length())
        query.remove(query.length() - 1);
      if (e.key == Key::Center && query.length() >= 2) {
        notice = network.connected && network.knowledge("/knowledge/search?q=" +
                                                        Transport::encode(query) + "&limit=8")
                     ? "Suche läuft"
                     : "Offline: letzte Suchergebnisse";
        knowledgeMode = 3;
        selection = 0;
      }
    } else {
      auto rows = (knowledgeMode == 3 ? state["content"]["knowledgeSearch"]["results"]
                                      : state["content"]["knowledge"]["links"])
                      .as<JsonArray>();
      selection = constrain(selection + direction, 0, std::max(0, int(rows.size()) - 1));
      if (e.key == Key::Center && rows.size()) {
        String ref = rows[selection]["articleRef"] | rows[selection]["ref"] | "";
        if (ref.length() && network.connected)
          network.knowledge("/knowledge/article/" + ref);
        else
          notice = "Offline: letzter Artikel";
        knowledgeMode = 1;
        scroll = 0;
      }
    }
  } else if (id == "finance") {
    size_t count = state["content"]["finance"]["securities"].size();
    auto &nav = financeNavigation;
    if (nav.detail) {
      if (e.key == Key::Up || e.key == Key::Down) nav.move(e.key == Key::Up ? -1 : 1, count, millis());
      if (e.key == Key::Left || e.key == Key::Center) nav.back(millis());
    } else {
      if (e.key == Key::Left || e.key == Key::Right) nav.move(e.key == Key::Left ? -1 : 1, count, millis());
      if (e.key == Key::Center) nav.center(count, millis());
    }
  } else if (id == "settings") {
    selection = constrain(selection + direction, 0, 7);
    if (selection == 7 && e.key == Key::Center) { wifiVisible=true; wifiEditor={}; }
    if (selection == 5 && e.key == Key::Center) {
      inputDiagnostics = true;
      diagnosticLastKey = "";
    }
    if (selection == 6 && e.key == Key::Center) {
      motion.startCalibration();
      calibrationVisible = true;
    }
    int delta = (e.key == Key::Right) - (e.key == Key::Left);
    if (selection == 0 && delta) {
      brightness = constrain(brightness + delta * 15, 20, 255);
      dirtySettings = true;
    }
    if (selection == 1 && delta) {
      audio.volume = AudioControls::adjustVolume(audio.volume.load(),delta*5);
      dirtySettings = true;
      audio.tone(660);
    }
    if (selection == 2 && e.key == Key::Center) {
      network.requestSync();
      notice = "Sync angefragt";
    }
  } else {
    scroll = std::max(0, scroll + direction);
    if (e.key == Key::Left || e.key == Key::Right) {
      selectedNewsId.clear(); selectedAircraftHex.clear();
      item += e.key == Key::Right ? 1 : -1;
      scroll = 0;
    }
  }
}
void Ui::tick() {
  if (!healthy)
    return;
  if (timeModule.tick(millis())) {
    notifications.submit({"time", "Zeit ist um!", "Dein Timer ist fertig.", "", Accent, NotificationSound::Alarm});
    frameRequested = true;
  }
  if (communication.poll()) {
    for (size_t i = 0; i < communication.notificationCount; ++i) {
      const auto &line = communication.notifications[i];
      notifications.submit({"communication", line.name, line.text, line.symbol, accentColor(line.accent), NotificationSound::Pling, 1, std::to_string(line.id)});
    }
    frameRequested = true;
  }
  if (bootLogoVisible) {
    if (!elapsed(millis(), bootLogoAt, 2000))
      return;
    bootLogoVisible = false;
    lastInput = millis();
    // Continue into the normal render path; watchdog and network ran throughout.
  }
  if (generation != storage.generation.load())
    reload();
  updateParentalControls();
  bool navigationVisible = normalPageVisible();
  bool roomVisible = navigationVisible && pages[page].id == "room";
  network.roomVisible=roomVisible;
  uint32_t roomRevision=network.roomRevision.load();
  if (roomRevision!=lastRoomRevision && network.copyRoom(roomFrame)) {
    lastRoomRevision=roomRevision;
    frameRequested=true;
  }
  uint32_t completed=network.roomCompleted.load();
  if(completed!=lastRoomCompletion && network.copyRoom(roomFrame)) {
    roomControls.complete(completed,network.roomSucceeded.load(),millis());
    lastRoomCompletion=completed;
    frameRequested=true;
  }
  roomControls.observe(roomFrame,network.connected,millis());
  auto roomCommand=roomControls.next(roomFrame,network.connected,millis());
  if(roomCommand.action && network.roomCommand(roomCommand)) {
    roomControls.submitted(roomCommand,millis());
    frameRequested=true;
  }
  bool financeVisible = navigationVisible && pages[page].id == "finance";
  if (financeVisible && !financeWasVisible) financeNavigation.enter(millis());
  if (financeVisible && financeNavigation.tick(state["content"]["finance"]["securities"].size(), millis())) frameRequested = true;
  financeWasVisible = financeVisible;
  bool radarVisible = navigationVisible && pages[page].id == "aircraft";
  bool radarEnabled = std::any_of(pages.begin(), pages.end(), [](const Page &p) { return p.id == "aircraft"; });
  network.aircraftVisible = radarVisible || radarEnabled;
  network.newsEnabled = std::any_of(pages.begin(), pages.end(), [](const Page &p) { return p.id == "news"; });
  uint32_t newsRevision = network.newsRevision.load();
  if (newsRevision != lastNewsRevision) {
    JsonDocument freshNews(&jsonRam);
    if (network.copyNews(freshNews)) {
      state["content"]["news"] = freshNews;
      observeNews(false);
      lastNewsRevision = newsRevision;
      frameRequested = true;
    }
  }
  if (radarEnabled && elapsed(millis(), lastProximity, 1000)) {
    lastProximity = millis(); observeAircraft();
  }
  if (notifications.tick(millis()) && !parentalStatus.locked) {
    const auto &message = *notifications.visible();
    bool chillActive = chillVisible();
    bool standby = IdlePolicy::evaluate(millis(), lastInput, chillActive,
        diagnosticsVisible() || calibrationVisible || wifiActive(), radioVisible() || podcastVisible()).openNotification;
    if (standby && !parentalStatus.warningMinutes) openNotification(message);
    auto quiet = state["config"]["notificationQuietHours"];
    tm local{};
    time_t now = time(nullptr);
    int minute = network.timeSynced && localtime_r(&now, &local) ? local.tm_hour * 60 + local.tm_min : -1;
    if ((state["config"]["notificationSounds"][message.service.c_str()] | true) &&
        !notificationQuiet(quiet["enabled"] | false, quiet["start"] | "", quiet["end"] | "", minute)) audio.notify(message.sound);
    lastInput = millis(); frameRequested = true;
  }
  if (normalPageVisible()) notifications.markRead(pages[page].id.c_str());
  if (syllableTrainer.tick(millis(), syllableOpen && normalPageVisible() &&
      pages[page].id == "learning")) frameRequested = true;
  if (notifications.visible())
    game.suspendBreakout();
  game.tick();
  if (game.takeMultiplayerTimeout()) {
    game.close();
    gameOpen=false;
    notice="Keine Mitspieler gefunden";
    frameRequested=true;
  }
  if (!chillVisible()) chill.close();
  chill.tick(millis());
  bool chillActive = chillVisible();
  bool diagnosticVisible = diagnosticsVisible() || calibrationVisible || wifiActive();
  auto idle = IdlePolicy::evaluate(millis(), lastInput, chillActive,
      diagnosticVisible || (rangierwerkVisible() && game.rangierwerkAwake()), radioVisible() || podcastVisible());
  bool dim = idle.dim && !parentalStatus.warningMinutes;
  if (radioVisible() && radioIdle.expired(millis())) {
    auto home = std::find_if(pages.begin(), pages.end(), [](const Page &p) { return p.id == "home"; });
    if (home != pages.end()) { page = int(home - pages.begin()); menu = false; }
    else { menu = true; selection = page; } // Respect a disabled Home page; still stop radio.
    item = scroll = 0;
    game.close(); gameOpen = false;
    notice = "";
    lastInput = millis();
    dim = false;
    frameRequested = true;
    // syncRadio below applies the page exit and invalidates buffered audio.
  }
  ledcWrite(hw::Backlight, dim ? 20 : brightness);
  if (idle.lock) {
    locked = true;
    syllableOpen = false;
    game.close();
    gameOpen = false;
    menu = false;
  }
  if (syllableTrainer.marksChanged && elapsed(millis(), syllableSavedAt, 5000))
    saveSyllableMarks();
  if (dirtySettings && elapsed(millis(), lastSave, 5000)) {
    prefs.putInt("brightness", brightness);
    prefs.putUChar("volume", audio.volume);
    prefs.putInt("radio-station", radioStation);
    dirtySettings = false;
    lastSave = millis();
  }
  syncAudio();
  uint32_t frameInterval = fallBlocksVisible() && game.active() ? FallBlocks::SoftDropMs
                           : gameOpen && game.isDragonRun()     ? DragonRun::FrameMs
                           : gameOpen && game.isCrabJourney()   ? CrabJourney::FrameMs
                           : gameOpen && ((game.isPondPost() && game.pondAnimating()) ||
                                          game.diceAnimating() || game.waterSortAnimating()) ? 40
                           : rangierwerkVisible()              ? 45
                                                                : 100;
  bool animatedGame = frameInterval < 100;
  if ((frameRequested && elapsed(millis(), lastFrame, 25)) ||
      elapsed(millis(), lastFrame, frameInterval)) {
    frameRequested = false;
    uint32_t frameAt = millis();
    render();
    // Animated gameplay measures cadence from frame start, including display transfer time.
    lastFrame = animatedGame ? frameAt : millis();
  }
}
void Ui::drawWifi() {
  text("WLAN einrichten",94,8,1,Accent);
  if (wifiEditor.field != WifiEditor::Field::Menu) {
    bool password=wifiEditor.field==WifiEditor::Field::Password;
    text(password ? "Passwort" : "WLAN-Name (SSID)",94,27);
    std::string visible=password ? std::string(wifiEditor.password.size(), '*') : wifiEditor.ssid;
    if (visible.size()>34) visible=visible.substr(visible.size()-34);
    text(String(visible.c_str())+"_",94,47);
    String c(wifiEditor.glyph().c_str());
    text(wifiEditor.character==32 ? "Zeichen: [Leerzeichen]" : String("Zeichen: [")+c+"]",94,69,1,Accent);
    text("L hoch: a/A   L runter: 0/!",94,87);
    text("R <> Zeichen   Hoch: anfügen",94,101);
    text("R runter: löschen   Mitte: fertig",94,115);
    return;
  }
  auto record=networkProfiles.snapshot();
  std::vector<String> rows={"Name: "+String(wifiEditor.ssid.c_str()),
      "Passwort: "+String(wifiEditor.password.empty() ? "offen" : "********"), "Speichern und verbinden"};
  for (const auto &p : record.local) if (p.ssid[0]) rows.push_back("Löschen: "+String(p.ssid));
  int first=wifiEditor.row>3 ? wifiEditor.row-3 : 0;
  for (int i=first;i<int(rows.size()) && i<first+4;++i) {
    int y=31+(i-first)*18;
    if (i==wifiEditor.row) canvas->fillRoundRect(94,y-3,326,16,3,Accent);
    text(rows[i].substring(0,39),98,y,1,i==wifiEditor.row ? contrastInk(Accent) : 0xffff);
  }
  text(network.wifiNotice(),94,105,1,Muted);
  text("R: wählen / Mitte   L Mitte: zurück",94,123,1,Muted);
}
void Ui::wifiAction(const InputEvent &e) {
  auto record=networkProfiles.snapshot();
  int count=0;
  for (const auto &p : record.local) if (p.ssid[0]) ++count;
  auto result=wifiEditor.input(e,count);
  if (result==WifiEditor::Action::Close) { wifiVisible=false; wifiEditor={}; selection=7; }
  if (result==WifiEditor::Action::Save) {
    WifiProfile p;
    strcpy(p.ssid,wifiEditor.ssid.c_str()); strcpy(p.password,wifiEditor.password.c_str());
    if (!p.ssid[0] || !p.valid()) { notice="Name oder Passwort ungültig (8-63 Zeichen)"; return; }
    if (!network.saveWifi(p)) notice="WLAN-Auftrag bereits in Bearbeitung";
    else notice="WLAN wird gespeichert und verbunden";
  }
  if (result==WifiEditor::Action::Remove) {
    network.removeWifi(wifiEditor.removeIndex);
    wifiEditor.row=0;
  }
}
} // namespace leap

namespace leap {
void Ui::syncRadio() {
  auto stations = state["config"]["radioStations"].as<JsonArrayConst>();
  bool visible = radioVisible();
  if (visible && !radioWasVisible) {
    // Fence any preceding session immediately. The worker clears/detaches its
    // buffers before starting the new generation; the UI never waits for it.
    radio.stop();audio.stop();radioRequestedUrl="";radioPaused=false;
  }
  radioWasVisible=visible;
  radioIdle.show(visible, millis());
  JsonObjectConst chosen;
  for (JsonObjectConst station : stations)
    if (station["id"] == radioStation) { chosen = station; break; }
  if (chosen.isNull() && stations.size()) chosen = stations[0];
  if (!chosen.isNull() && radioStation != chosen["id"].as<int>()) {
    radioStation = chosen["id"].as<int>(); dirtySettings = true;
  }
  String url = visible && !radio.isSuspended() && !chosen.isNull() ? chosen["url"].as<String>() : "";
  if (url != radioRequestedUrl) {
    radioRequestedUrl = url; radioPaused=false;
    if (url.length()) { audio.music(MusicProfile::Off); audio.stop(); radio.play(url); }
    else radio.stop();
    frameRequested = true;
  }
}
void Ui::radioAction(const InputEvent &event) {
  auto stations = state["config"]["radioStations"].as<JsonArrayConst>();
  int delta=AudioControls::stationDelta(event.right,int(event.key));
  if (delta && stations.size()) {
    int index=0;
    for (size_t i=0;i<stations.size();++i) if (stations[i]["id"]==radioStation) index=int(i);
    index=(index+int(stations.size())+delta)%int(stations.size());
    radioStation=stations[index]["id"].as<int>();
    dirtySettings=true; radioPaused=false; radioRequestedUrl="";
  } else if (event.key==Key::Center && stations.size()) {
    if (!radio.active()) { radioPaused=false; radioRequestedUrl=""; }
    else { radioPaused=!radioPaused; radio.pause(radioPaused); }
  }
}
void Ui::syncAudio() {
  bool podcast=podcastVisible();
  if (!podcast) podcasts.show(false,state["config"]["podcasts"].as<JsonArrayConst>());
  syncRadio();
  if (podcast) podcasts.show(true,state["config"]["podcasts"].as<JsonArrayConst>());
}
void Ui::drawVolume() {
  // Shared coordinates. Nothing touches the 0..85-pixel avatar/sidebar region.
  canvas->drawRoundRect(91,25,10,94,3,Muted);
  int height=int(audio.volume.load())*90/AudioControls::MaxVolume;
  if (height) canvas->fillRect(93,117-height,6,height,Accent);
  text(String(audio.volume.load()),90,11,1,Muted);
}
void Ui::drawRadio() {
  drawVolume();
  canvas->drawLine(402,10,412,5,Accent);
  canvas->drawRoundRect(399,11,18,13,2,Accent);
  canvas->drawCircle(404,17,3,Accent);
  canvas->drawFastHLine(410,15,4,Accent);
  canvas->drawFastHLine(410,19,4,Accent);
  auto stations=state["config"]["radioStations"].as<JsonArrayConst>();
  if (!stations.size()) body("Bitte Sender freigeben",113,38,305,64,"Noch keine Sender",Muted);
  else {
    String name;
    for (JsonObjectConst station:stations) if (station["id"]==radioStation) name=station["name"].as<String>();
    body("",113,8,276,25,name,0xffff,true);
    if (radio.trackInfo(radioTrack)) {
      const auto &track=radioTrack.track;
      auto lines=[&](const char *value,int y,int rows,uint16_t color) {
        auto glyphs=displayGlyphs(value);size_t pos=0;
        for (int row=0;row<rows && pos<glyphs.size();++row) {
          auto line=fitDisplayLine(glyphs,pos,282,false);
          bool clipped=row==rows-1 && line.next<glyphs.size();
          if (clipped) line=fitDisplayLine(glyphs,pos,264,false);
          auto text=glyphs.substr(pos,line.end-pos)+(clipped ? "..." : "");
          glyphText(text.c_str(),132,y+row*10,1,color);pos=line.next;
        }
      };
      if (track.artist[0]) {
        canvas->drawCircle(118,40,3,Accent);
        canvas->drawRoundRect(113,45,11,7,3,Accent);
        lines(track.artist,37,2,Accent);
      }
      if (track.title[0]) {
        chatSymbol("icon:music",113,65);
        lines(track.title,65,3,0xffff);
      }
    } else text("Keine Titelinformationen",113,49,1,Muted);
    String status=Radio::label(radio.status());
    if (radio.status()==RadioStatus::HttpError) status+=" "+String(radio.httpCode());
    text(status,113,105,1,Muted);
  }
  notice="L hoch/runter: Lautstärke  R: Sender / Pause";
}
void Ui::drawPodcasts() {
  drawVolume();
  auto clipped=[&](const String &s,int x,int y,int width,uint16_t color) {
    String glyphs=displayText(s);
    if (glyphs.length()>size_t(width/6)) glyphs=glyphs.substring(0,width/6-1)+"~";
    glyphText(glyphs,x,y,1,color);
  };
  auto clock=[](uint32_t seconds) { char value[18]; snprintf(value,sizeof(value),"%lu:%02lu",(unsigned long)(seconds/60),(unsigned long)(seconds%60)); return String(value); };
  if (podcasts.view==Podcasts::View::Channels) {
    text("Podcasts",113,8,1,Accent);
    int first=std::max(0,podcasts.channel-2);
    for (int row=0;row<3 && first+row<int(podcasts.channels.size());++row) {
      auto p=podcasts.channels[first+row]; int y=30+row*29;
      if (first+row==podcasts.channel) canvas->fillRoundRect(109,y-4,310,26,3,Panel);
      clipped(p["name"].as<String>(),114,y,298,first+row==podcasts.channel ? Accent : 0xffff);
      text(String(p["episodeCount"]|0)+" Folgen",114,y+11,1,Muted);
    }
    if (!podcasts.channels.size()) text("Bitte Podcasts freigeben",113,49,1,Muted);
    notice="L: Lautstärke  R: Wählen / Öffnen";
  } else if (podcasts.view==Podcasts::View::Episodes) {
    clipped(podcasts.channelName(podcasts.channels[podcasts.channel]["id"]|0),113,8,304,Accent);
    int first=std::max(0,podcasts.selected-2), offset=podcasts.page["offset"]|0;
    if (first<offset) first=offset;
    for (int row=0;row<3;++row) {
      int local=first+row-offset;
      if (local<0 || local>=int(podcasts.page["episodes"].size())) break;
      auto e=podcasts.page["episodes"][local]; int y=33+row*28;
      if (first+row==podcasts.selected) canvas->fillRoundRect(109,y-5,310,24,3,Panel);
      bool current=e["id"]==podcasts.current["id"];
      String status=current ? podcasts.current["status"].as<String>() : e["status"].as<String>();
      if (status=="completed") { canvas->drawLine(114,y+4,117,y+7,Accent); canvas->drawLine(117,y+7,124,y-1,Accent); }
      else if (status=="partial") { canvas->drawRect(113,y,11,7,Muted); canvas->fillRect(114,y+1,5,5,Accent); }
      else canvas->drawCircle(118,y+3,4,Muted);
      clipped(e["title"].as<String>(),130,y,282,first+row==podcasts.selected ? Accent : 0xffff);
    }
    text(String(podcasts.total ? podcasts.selected+1 : 0)+" / "+String(podcasts.total),351,116,1,Muted);
    notice="R: Wählen / Start   R links: Kanäle";
  } else {
    clipped(podcasts.channelName(podcasts.current["podcastId"]|0),113,8,304,Accent);
    body("",113,28,303,37,podcasts.current["title"].as<String>(),0xffff,true);
    uint32_t pos=podcasts.position(), length=podcasts.duration();
    text(clock(pos)+" / "+(length ? clock(length) : String("?:??")),113,75,1,Muted);
    canvas->drawRect(113,91,303,9,Muted);
    if (length) canvas->fillRect(115,93,int(uint64_t(std::min(pos,length))*299/length),5,Accent);
    clipped(Radio::label(radio.status()),113,110,304,Muted);
    notice="R: -15/+30s / Pause  Links halten: Folgen";
  }
  if (podcasts.busy) notice="Laden …  "+notice;
  else if (podcasts.message.length()) notice=podcasts.message;
  if (podcastInbox.storageError) notice="Fortschritt wartet auf Speicher";
}
} // namespace leap
