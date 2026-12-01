#include "DisplayText.h"
#include "Games.h"
#include "AccentColor.h"
#include "Audio.h"
#include "CrabJourneyDraw.h"
#include "DragonRunDraw.h"
#include "Motion.h"
#include "PetAssets.h"
#include "Protocol.h"
#include "DeviceConfig.h"
#include <time.h>
namespace leap {
void Games::begin() {
  gamePrefs.begin("leap-games", false);
  roulette.begin(gamePrefs);
  waterSort.load(gamePrefs);
  uint8_t kitchenBytes[KitchenState::SaveSize];
  size_t kitchenSize = gamePrefs.getBytesLength("kitchen");
  if ((kitchenSize == sizeof(kitchenBytes) || kitchenSize == KitchenState::LegacySaveSize) &&
      gamePrefs.getBytes("kitchen", kitchenBytes, kitchenSize) == kitchenSize)
    kitchen.state.decode(kitchenBytes, kitchenSize);
  uint8_t crabBytes[CrabJourneyProgress::SaveSize];
  if (gamePrefs.getBytesLength("crab") == sizeof(crabBytes) &&
      gamePrefs.getBytes("crab", crabBytes, sizeof(crabBytes)) == sizeof(crabBytes))
    crabProgress.decode(crabBytes, sizeof(crabBytes));
  dragonBest = constrain(gamePrefs.getInt("dragon-best", 0), 0, DragonRun::MaxScore);
  fallBlocksBest = constrain(gamePrefs.getInt("fall-best", 0), 0, FallBlocks::MaxScore);
  PetState saved;
  if (gamePrefs.getBytesLength("pet") == sizeof(saved) &&
      gamePrefs.getBytes("pet", &saved, sizeof(saved)) == sizeof(saved) && saved.valid())
    pet = saved;
  highscore = constrain(gamePrefs.getInt("snake-best", 0), 0, SnakeState::Capacity - 3);
  petLast = petSavedAt = millis();
}
void Games::saveDragon() {
  dragonDirty = gamePrefs.putInt("dragon-best", dragonBest) != sizeof(int32_t);
  dragonSavedAt = millis();
}
bool Games::dragonInput(const InputEvent &e) {
  if (!opened || !isDragonRun() || !e.right)
    return false;
  if (e.longPress)
    return true;
  if (!dragon.alive) {
    if (e.key == Key::Center && dragon.restartReady()) {
      dragon.start(esp_random());
      running = true;
      dragonJumpHeld = false;
      last = millis();
    }
  } else if (e.key == Key::Up && !dragonJumpHeld) {
    dragonJumpHeld = true;
    dragon.jump();
  } else if (e.key == Key::Center)
    dragon.fire();
  return true;
}
void Games::saveFallBlocks() {
  fallBlocksDirty = gamePrefs.putInt("fall-best", fallBlocksBest) != sizeof(int32_t);
  fallBlocksSavedAt = millis();
}
void Games::updateFallBlocksRound() {
  if (fallBlocks.score() > fallBlocksBest) {
    fallBlocksBest = fallBlocks.score();
    fallBlocksDirty = true;
  }
  if (running && fallBlocks.phase() == FallBlocks::Phase::Over) {
    running = false;
    if (fallBlocksDirty)
      saveFallBlocks();
  }
}
bool Games::fallBlocksInput(const InputEvent &e) {
  if (!opened || !isFallBlocks() || !e.right)
    return false;
  if (e.longPress)
    return true;
  uint32_t now = millis();
  if (fallBlocks.phase() != FallBlocks::Phase::Playing) {
    if (e.key == Key::Center) {
      fallBlocks.start(esp_random(), now);
      running = true;
    }
    return true;
  }
  // The landscape Down direction points left when the left edge is at the top.
  switch (e.key) {
    case Key::Down: fallBlocks.shift(-1, now); break;
    case Key::Up: fallBlocks.shift(1, now); break;
    case Key::Left:
      if (!e.repeated) fallBlocks.rotate(now);
      break;
    case Key::Right:
      if (!e.repeated) fallBlocks.softDrop(now);
      break;
    case Key::Center: fallBlocks.hardDrop(now); break;
  }
  updateFallBlocksRound();
  return true;
}
void Games::saveKitchen() {
  uint8_t bytes[KitchenState::SaveSize];
  kitchen.state.encode(bytes);
  kitchenDirty = gamePrefs.putBytes("kitchen", bytes, sizeof(bytes)) != sizeof(bytes);
  kitchenSavedAt = millis();
}
bool Games::kitchenInput(const InputEvent &event) {
  if (!opened || !isKitchen())
    return false;
  if (kitchen.input(event)) {
    kitchenDirty = true;
    saveKitchen();
  }
  return kitchen.wantsExit();
}
void Games::saveCrab() {
  uint8_t bytes[CrabJourneyProgress::SaveSize];
  crabProgress.encode(bytes);
  crabDirty = gamePrefs.putBytes("crab", bytes, sizeof(bytes)) != sizeof(bytes);
  crabSavedAt = millis();
}
void Games::checkpointCrab(uint32_t level) {
  crabProgress.level = std::min(level, CrabJourneyProgress::MaxLevel);
  crabProgress.seed = esp_random();
  if (!crabProgress.seed)
    crabProgress.seed = 1;
  crabDirty = true;
  saveCrab();
}
bool Games::crabInput(const InputEvent &e) {
  if (!opened || !isCrabJourney() || e.longPress)
    return false;
  if (!crabResetOpen) {
    if (!e.right || e.key != Key::Center)
      return false;
    crabResetOpen = true;
    crabResetYes = false;
  } else if (e.key == Key::Center) {
    if (e.right && crabResetYes) {
      checkpointCrab(1);
      crab.start(crabProgress.level, crabProgress.seed);
    }
    crabResetOpen = crabResetYes = false;
  } else if (e.right) {
    if (e.key == Key::Right || e.key == Key::Down)
      crabResetYes = true;
    if (e.key == Key::Left || e.key == Key::Up)
      crabResetYes = false;
  } else {
    return false;
  }
  crabDirections = 0;
  last = millis();
  return true;
}
void Games::savePet() {
  petDirty = gamePrefs.putBytes("pet", &pet, sizeof(pet)) != sizeof(pet);
  petSavedAt = millis();
}
void Games::avatarPackage(const String &id, int version, JsonVariantConst manifest) {
  if (avatarId == id && avatarVersion == version && petManifest.as<JsonVariantConst>() == manifest)
    return;
  avatarId = id;
  avatarVersion = version;
  petManifest.set(manifest);
  petPresentation(petManifest, petAssets);
}
String Games::petBlob(const String &path) const {
  for (JsonObjectConst file : petManifest["files"].as<JsonArrayConst>())
    if (file["path"] == path)
      return storage.blob(file["sha256"].as<String>());
  return "";
}
void Games::close() {
  if (isRoulette()) roulette.close();
  if (opened && isWaterSort())
    waterSort.close(gamePrefs, millis());
  if (isPondPost())
    pondPost.close();
  if (isRangierwerk())
    rangierwerk.close();
  if (snakeCoop) snakeMultiplayer.close();
  snakeCoop = false;
  if (fourOnline) fourMultiplayer.close();
  fourOnline = false;
  if (dragonDirty)
    saveDragon();
  dragonJumpHeld = false;
  if (opened && isFallBlocks() && fallBlocksDirty)
    saveFallBlocks();
  fallBlocksSoftDrop = false;
  if (crabDirty)
    saveCrab();
  crabResetOpen = crabResetYes = false;
  if (kitchenDirty)
    saveKitchen();
  if (opened && petDirty)
    savePet();
  opened = running = false;
  crabDirections = 0;
  petAction = -1;
}
void Games::start(const String &id) {
  if (opened)
    close();
  kind = id;
  if (isRoulette()) roulette.start();
  if (isWaterSort())
    waterSort.open();
  if (isPondPost())
    pondPost.open();
  if (isDiceGame())
    diceGame = DiceGame{};
  if (isRangierwerk())
    rangierwerk.open();
  if (isMathLab())
    mathLab.start();
  if (isFallBlocks())
    fallBlocks = FallBlocks{};
  if (isMinesweeper())
    minesweeper.open();
  if (isBreakout())
    breakout.open(millis());
  if (isDragonRun()) {
    dragon.start(esp_random());
    dragonJumpHeld = false;
    crabDirections = 0;
  }
  if (isCrabJourney()) {
    if (!crabProgress.seed)
      checkpointCrab(1);
    crab.start(crabProgress.level, crabProgress.seed);
    crabResetOpen = crabResetYes = false;
    crabDirections = 0;
  }
  if (isKitchen())
    kitchen.start();
  opened = true;
  petSelection = 0;
  petAction = -1;
  if (isSnake()) {
    snakeSetup = true;
    snakeCoop = false;
    cooperative = SnakeSnapshot{};
    snakeSpeed = 0;
  }
  if (id == "tilt_maze")
    maze.start(esp_random());
  if (isConnectFour()) {
    four = ConnectFour{};
    fourOnline = fourSearchExpired = false;
    versus = FourSnapshot{};
    fourDifficulty = 0;
    fourColumn = 3;
    fourSetup = true;
    fourThinking = fourFull = false;
  }
  started = last = millis();
  score = 0;
  length = 1;
  step = show = 0;
  won = false;
  running = true;
  showing = id == "simon_motion";
  for (auto &s : sequence)
    s = esp_random() % 4;
}
void Games::input(Key key) {
  if (isPondPost() && opened) {
    pondPost.input(key, millis());
    return;
  }
  if (isMathLab() || isDiceGame() || isWaterSort())
    return;
  if (isDragonRun() || isFallBlocks() || isRangierwerk() || isLocalArcade())
    return; // These games use the full event.
  if (isCrabJourney())
    return;
  if (isKitchen())
    return;
  if (isConnectFour() && opened) {
    if (fourOnline) {
      int me=fourPlayer();
      if (versus.phase==FourPhase::Error && key==Key::Center) { start("connect_four"); return; }
      if (versus.phase==FourPhase::Finished) {
        if (key==Key::Center && me>=0 && versus.count==2 &&
            versus.players[0].connected && versus.players[1].connected &&
            !versus.players[0].left && !versus.players[1].left)
          fourMultiplayer.command(0,versus.round,versus.move,true);
        return;
      }
      if (versus.phase!=FourPhase::Playing || !fourMultiplayer.online || me<0 || versus.turn!=me+1) return;
      if (key==Key::Left || key==Key::Right)
        fourColumn=constrain(fourColumn+(key==Key::Right)-(key==Key::Left),0,6);
      if (key==Key::Center && !versus.board[0][fourColumn])
        fourMultiplayer.command(fourColumn,versus.round,versus.move);
      return;
    }
    if (!running) {
      if (key == Key::Center)
        start("connect_four");
      return;
    }
    if (fourSetup) {
      fourDifficulty = constrain(fourDifficulty + (key == Key::Down) - (key == Key::Up), 0, 3);
      if (key == Key::Center) {
        fourSetup = false;
        if (fourDifficulty==3) {
          fourOnline=true;
          versus=FourSnapshot{};
          if (!fourMultiplayer.start()) {
            versus.phase=FourPhase::Error;
            strlcpy(versus.error,"Multiplayer nicht verfügbar",sizeof(versus.error));
          }
        }
      }
    } else if (!fourThinking) {
      if (key == Key::Left || key == Key::Right) {
        fourColumn = constrain(fourColumn + (key == Key::Right) - (key == Key::Left), 0, 6);
        fourFull = false;
      }
      if (key == Key::Center) {
        fourFull = !four.drop(fourColumn, ConnectFour::Human);
        if (!fourFull) {
          running = !four.finished;
          fourThinking = running;
          last = millis();
          audio.tone(running ? 660 : 880, 80);
        }
      }
    }
    return;
  }
  if (!running)
    return;
  if (isPet()) {
    petSelection = constrain(petSelection + (key == Key::Down) - (key == Key::Up), 0, 3);
    if (key == Key::Center) {
      pet.care(petSelection);
      petAction = petSelection;
      actionAt = millis();
      savePet();
      audio.tone(660, 60);
    }
    return;
  }
  if (isSnake()) {
    if (snakeCoop) {
      if (cooperative.phase == SnakePhase::Playing)
        snakeMultiplayer.turn(uint8_t(key), cooperative.tick);
      return;
    }
    if (snakeSetup) {
      snakeSpeed = constrain(snakeSpeed + (key == Key::Down) - (key == Key::Up), 0, 3);
      if (key == Key::Center) {
        if (snakeSpeed == 3) {
          snakeCoop = true;
          snakeSetup = false;
          if (!snakeMultiplayer.start()) {
            cooperative.phase = SnakePhase::Error;
            strcpy(cooperative.error, "Netzwerk nicht bereit");
            running = false;
          }
          return;
        }
        snake.start(esp_random());
        snakeSetup = false;
        last = millis();
      }
      return;
    }
    snake.turn(int(key));
    return;
  }
  if (kind == "hot_potato") {
    if (key == Key::Center) {
      score++;
      audio.tone(400 + score * 20, 50);
    }
    return;
  }
  if (kind == "simon_motion") {
    if (showing || key == Key::Center)
      return;
    int value = int(key);
    audio.tone(350 + value * 180);
    if (value != sequence[step]) {
      running = false;
      return;
    }
    if (++step == length) {
      score++;
      if (length == 32) {
        won = true;
        running = false;
      } else {
        length++;
        step = show = 0;
        last = millis() + 400;
        showing = true;
      }
    }
    return;
  }
  if (kind == "tilt_maze") {
    maze.move(int(key));
    if (maze.won) {
      won = true;
      running = false;
      audio.tone(880, 300);
    }
  }
}
int Games::fourPlayer() const {
  for (unsigned i=0;i<versus.count;++i)
    if (!strcmp(versus.players[i].id,deviceSettings.deviceId)) return int(i);
  return -1;
}
void Games::tick() {
  waterSort.tick(gamePrefs, millis());
  uint32_t now = millis();
  if (opened && isRoulette()) {
    roulette.tick(now);
    return;
  }
  if (opened && isPondPost()) {
    pondPost.tick(now);
    return;
  }
  if (opened && isRangierwerk()) {
    rangierwerk.tick(now);
    return;
  }
  if (opened && isFallBlocks()) {
    fallBlocks.tick(now, fallBlocksSoftDrop);
    updateFallBlocksRound();
  }
  if (opened && isBreakout()) {
    int direction = bool(crabDirections & (1u << int(Key::Right))) -
                    bool(crabDirections & (1u << int(Key::Left)));
    switch (breakout.tick(now, direction)) {
    case Breakout::Event::Hit: audio.tone(660, 30); break;
    case Breakout::Event::Miss: audio.tone(220, 100); break;
    case Breakout::Event::Cleared: audio.tone(1047, 170); break;
    case Breakout::Event::None: break;
    }
  }
  if (fallBlocksDirty && (!opened || !isFallBlocks() || !running) && elapsed(now, fallBlocksSavedAt, 5000))
    saveFallBlocks();
  if (isConnectFour() && fourOnline && opened) {
    fourMultiplayer.poll(versus);
    if (versus.phase==FourPhase::Finished && !strcmp(versus.reason,"no_opponent")) {
      fourSearchExpired=true;
      fourMultiplayer.close();
      fourOnline=false;
    }
    running=versus.phase!=FourPhase::Finished && versus.phase!=FourPhase::Error;
    return;
  }
  if (isSnake() && snakeCoop && opened) {
    snakeMultiplayer.poll(cooperative);
    running = cooperative.phase != SnakePhase::Alone && cooperative.phase != SnakePhase::Finished &&
              cooperative.phase != SnakePhase::Error;
    return;
  }
  if (opened && isMathLab())
    mathLab.tick(now);
  if (opened && isDiceGame())
    diceGame.tick(now);
  if (dragonDirty && elapsed(now, dragonSavedAt, 5000))
    saveDragon();
  if (crabDirty && elapsed(now, crabSavedAt, 5000))
    saveCrab();
  if (kitchenDirty && elapsed(now, kitchenSavedAt, 5000))
    saveKitchen();
  if (uint32_t(now - petLast) >= PetState::DecayIntervalMs) {
    unsigned ticks = uint32_t(now - petLast) / PetState::DecayIntervalMs;
    petLast += ticks * PetState::DecayIntervalMs;
    PetState before = pet;
    pet.decay(ticks);
    if (before.food != pet.food || before.joy != pet.joy || before.clean != pet.clean ||
        before.energy != pet.energy)
      petDirty = true;
  }
  // Persist care immediately; batch passive decay to avoid a flash write per tick.
  if (petDirty && elapsed(now, petSavedAt, 300000))
    savePet();
  if (petAction >= 0 && elapsed(now, actionAt, 3000))
    petAction = -1;
  if (isSnake() && opened && running && !snakeSetup && elapsed(now, last, snakeIntervals[snakeSpeed])) {
    last = now;
    if (snake.move(esp_random())) {
      audio.tone(880, 40);
      if (snake.score > highscore) {
        highscore = snake.score;
        gamePrefs.putInt("snake-best", highscore);
      }
    }
    running = snake.alive;
    if (!running) {
      audio.tone(snake.won ? 880 : 220, 200);
    }
  }
  if (opened && isDragonRun()) {
    bool wasAlive = dragon.alive;
    dragon.update(uint32_t(now - last) / 1000.0f, crabDirections & 2);
    last = now;
    running = dragon.alive;
    if (wasAlive && !dragon.alive) {
      audio.tone(220, 100);
      if (dragon.score() > dragonBest) {
        dragonBest = dragon.score();
        dragonDirty = true;
        saveDragon();
      }
    }
    return;
  }
  if (!opened || !running)
    return;
  if (isCrabJourney()) {
    if (crabResetOpen) {
      last = now;
      return;
    }
    float dt = uint32_t(now - last) / 1000.0f;
    last = now;
    int event = crab.update(dt, crabDirections);
    if (event)
      audio.tone(event == 2 ? 1047 : 784, event == 2 ? 180 : 65);
    // Save success before the celebration so a power-off cannot lose the completed level.
    if (event == 2)
      checkpointCrab(crab.level + 1);
    if (crab.complete && crab.celebration >= CrabJourney::SuccessSeconds)
      crab.start(crabProgress.level, crabProgress.seed);
    return;
  }
  if (isConnectFour() && fourThinking && elapsed(now, last, 300)) {
    int column = four.choose(ConnectFour::Difficulty(fourDifficulty), esp_random());
    if (column >= 0)
      four.drop(column, ConnectFour::Device);
    fourThinking = false;
    running = !four.finished;
    audio.tone(running ? 440 : 220, 80);
  }
  if (kind == "tilt_maze" || (kind == "simon_motion" && !showing)) {
    int direction = motion.direction(kind == "simon_motion");
    if (direction >= 0)
      input(Key(direction));
  }
  if (kind == "hot_potato" && motion.shake())
    input(Key::Center);
  if (kind == "hot_potato" && elapsed(millis(), started, 15000)) {
    running = false;
    won = score > 0;
    audio.tone(220, 300);
  }
  if (kind == "simon_motion" && showing && int32_t(millis() - last) >= 650) {
    last = millis();
    if (show < length) {
      audio.tone(350 + sequence[show] * 180, 180);
      show++;
    } else {
      showing = false;
      step = 0;
    }
  }
}
void Games::draw(Arduino_GFX &gfx, int left, int top, uint16_t accent) {
  if (isRoulette()) {
    roulette.draw(gfx, accent, millis());
    return;
  }
  if (isWaterSort()) {
    waterSort.draw(gfx, left, accent, millis());
    return;
  }
  if (isPondPost()) {
    pondPost.draw(gfx, accent, millis());
    return;
  }
  if (isDiceGame()) {
    diceGame.draw(gfx, left, accent, millis());
    return;
  }
  if (isMinesweeper()) {
    drawMinesweeper(gfx, left, top, accent);
    return;
  }
  if (isBreakout()) {
    drawBreakout(gfx, left, top, accent);
    return;
  }
  if (isRangierwerk()) {
    rangierwerk.draw(gfx, accent);
    return;
  }
  if (isMathLab()) {
    mathLab.draw(gfx, accent);
    return;
  }
  if (isDragonRun()) {
    drawDragonRun(gfx, dragon, dragonBest, dragonDirty);
    return;
  }
  if (isCrabJourney()) {
    drawCrabJourney(gfx, crab, 86);
    if (crabResetOpen) {
      gfx.fillRoundRect(134, 44, 246, 60, 6, 0xff9b);
      gfx.setTextColor(0x194b);
      gfx.setTextSize(1);
      gfx.setCursor(146, 52);
      printDisplayText(gfx, "Reise ab Level 1 beginnen?");
      gfx.setCursor(146, 69);
      printDisplayText(gfx, crabResetYes ? "  Nein    > Ja" : "> Nein      Ja");
      gfx.setCursor(146, 87);
      printDisplayText(gfx, "R: wählen/OK  L OK: zurück");
    } else {
      gfx.setCursor(92, 34);
      printDisplayText(gfx, crabDirty ? "Speichern..." : "R OK: Reise zurücksetzen");
    }
    return;
  }
  if (isKitchen()) {
    kitchen.draw(gfx, left, 0, kitchenDirty);
    return;
  }
  if (isConnectFour()) {
    drawFour(gfx, left, top);
    return;
  }
  if (isPet()) {
    drawPet(gfx);
    return;
  }
  if (isSnake()) {
    if (snakeCoop) { drawCooperative(gfx, left, top); return; }
    if (snakeSetup) {
      const char *speeds[] = {"Solo: Langsam", "Solo: Mittel", "Solo: Schnell", "Multiplayer"};
      gfx.setTextSize(1);
      gfx.setTextColor(0xffff);
      gfx.setCursor(left, top);
      printDisplayText(gfx, "Snake: Modus / Geschwindigkeit");
      for (int i = 0; i < 4; ++i) {
        int yy = top + 24 + i * 21;
        if (i == snakeSpeed)
          gfx.fillRoundRect(left, yy - 4, 150, 19, 4, accent);
        gfx.setTextColor(i == snakeSpeed ? contrastInk(accent) : 0xffff);
        gfx.setCursor(left + 6, yy);
        printDisplayText(gfx, speeds[i]);
      }
      gfx.setTextColor(0xffff);
      gfx.setCursor(left, top + 113);
      printDisplayText(gfx, "R Oben/Unten: Wahl  R Mitte: Start");
      return;
    }
    gfx.setTextColor(0xffff);
    gfx.setTextSize(1);
    gfx.setCursor(left, top);
    gfx.printf("Snake   Punkte %d   Rekord %d", snake.score, highscore);
    constexpr int cell = SnakeGrid::CellSize;
    int boardX = left + (SnakeGrid::AvailableWidth - SnakeGrid::PixelWidth) / 2;
    int boardY = top + 17 + (SnakeGrid::AvailableHeight - SnakeGrid::PixelHeight) / 2;
    gfx.fillRect(boardX - 1, boardY - 1, SnakeGrid::PixelWidth + 2, SnakeGrid::PixelHeight + 2, 0x18c3);
    gfx.drawRect(boardX - 1, boardY - 1, SnakeGrid::PixelWidth + 2, SnakeGrid::PixelHeight + 2, 0x9d35);
    for (int i = 0; i < snake.length; ++i)
      gfx.fillRect(boardX + snake.body[i].x * cell, boardY + snake.body[i].y * cell, cell - 1, cell - 1,
                   i == 0 ? 0x07ff : 0x06b8);
    for (int i = 0; i < snake.foodCount; ++i)
      gfx.fillCircle(boardX + snake.foods[i].x * cell + cell / 2,
                     boardY + snake.foods[i].y * cell + cell / 2, cell / 2 - 1, 0xf800);
    if (!running) {
      gfx.fillRoundRect(left + 42, boardY + 30, 236, 43, 5, 0x10e5);
      gfx.setCursor(left + 55, boardY + 38);
      printDisplayText(gfx, snake.won ? "Geschafft!" : "Spielende");
      gfx.setCursor(left + 55, boardY + 55);
      printDisplayText(gfx, "R Mitte: Neustart  L Mitte: Zurück");
    }
    return;
  }
  gfx.setTextColor(0xffff);
  gfx.setTextSize(2);
  gfx.setCursor(left, top);
  if (kind == "hot_potato") {
    printDisplayText(gfx, "Heiße Kartoffel");
    gfx.setCursor(left, top + 25);
    gfx.printf("%d Treffer", score);
    gfx.setTextSize(1);
    gfx.setCursor(left, top + 55);
    printDisplayText(gfx, running ? "Rechts Mitte: weitergeben!" : "Fertig! Mitte: neue Runde");
  } else if (kind == "simon_motion") {
    printDisplayText(gfx, "Simon");
    gfx.setTextSize(1);
    gfx.setCursor(left, top + 25);
    gfx.printf("Runde %d: %s", length, showing ? "Merken" : "Nachspielen");
    const char *labels[] = {"OBEN", "UNTEN", "LINKS", "RECHTS"};
    if (showing && show > 0 && !elapsed(millis(), last, 450)) {
      gfx.setTextSize(2);
      gfx.setCursor(left, top + 45);
      printDisplayText(gfx, labels[sequence[show - 1]]);
    }
    if (!running) {
      gfx.setCursor(left, top + 70);
      printDisplayText(gfx, won ? "Geschafft!" : "Noch einmal?");
    }
  } else {
    for (int row = 0; row < MazeState::Rows; row++)
      for (int col = 0; col < MazeState::Columns; col++) {
        int xx = left + col * 12, yy = top + row * 12;
        gfx.fillRect(xx, yy, 11, 11, maze.open[row][col] ? 0x18c3 : 0x4a69);
      }
    gfx.fillCircle(left + maze.x * 12 + 5, top + maze.y * 12 + 5, 4, 0x07ff);
    gfx.drawRect(left + (MazeState::Columns - 1) * 12,
                 top + (MazeState::Rows - 1) * 12, 11, 11, 0xffe0);
    gfx.setTextSize(1);
    gfx.setCursor(left + 258, top + 15);
    printDisplayText(gfx, won ? "Geschafft!" : "Zum Ziel");
    gfx.setCursor(left + 258, top + 35);
    printDisplayText(gfx, motion.available ? "Kippen" : "Schalter");
  }
}
void Games::drawFour(Arduino_GFX &gfx, int left, int top) {
  if (fourOnline) { drawFourOnline(gfx,left,top); return; }
  const char *levels[] = {"Leicht", "Mittel", "Schwer", "Multiplayer"};
  gfx.setTextSize(1);
  gfx.setTextColor(0xffff);
  gfx.setCursor(left, top);
  printDisplayText(gfx, "Vier Gewinnt");
  if (fourSetup) {
    gfx.setCursor(left, top + 18);
    printDisplayText(gfx, "Spielmodus wählen:");
    for (int i = 0; i < 4; ++i) {
      int y = top + 34 + i * 18;
      if (i == fourDifficulty)
        gfx.fillRoundRect(left, y - 4, 150, 18, 4, 0x06b8);
      gfx.setTextColor(i == fourDifficulty ? 0x10e5 : 0xffff);
      gfx.setCursor(left + 6, y);
      printDisplayText(gfx, levels[i]);
    }
    gfx.setTextColor(0xffff);
    gfx.setCursor(left, top + 110);
    printDisplayText(gfx, "R Oben/Unten: Wahl  R Mitte: Start");
    gfx.setCursor(left, top + 122);
    printDisplayText(gfx, fourDifficulty == 3 ? "Zufälliger Start. L Mitte: Zurück" : "Du beginnst. L Mitte: Zurück");
    return;
  }
  // 126 x 108 board fits the 142-pixel display below the selection marker.
  int boardY = top + 23;
  gfx.fillRect(left, boardY, 126, 108, 0x19f0);
  for (int r = 0; r < 6; ++r)
    for (int c = 0; c < 7; ++c)
      gfx.fillCircle(left + c * 18 + 9, boardY + r * 18 + 9, 7,
                     four.cells[r][c] == ConnectFour::Human ? 0xffe0 :
                     four.cells[r][c] == ConnectFour::Device ? 0xf800 : 0x10e5);
  if (running && !fourThinking)
    gfx.fillRect(left + fourColumn * 18 + 3, top + 14, 12, 5, 0xffe0);
  int infoX = left + 140;
  gfx.setCursor(infoX, top + 18);
  gfx.printf("Stufe: %s", levels[fourDifficulty]);
  gfx.setCursor(infoX, top + 34);
  gfx.setTextColor(0xffe0);
  printDisplayText(gfx, "Du: Gelb");
  gfx.setCursor(infoX, top + 48);
  gfx.setTextColor(0xf800);
  printDisplayText(gfx, "LEAP: Rot");
  gfx.setTextColor(0xffff);
  gfx.setCursor(infoX, top + 66);
  printDisplayText(gfx, four.finished ? (four.winner == ConnectFour::Human ? "Du gewinnst!" :
                            four.winner == ConnectFour::Device ? "LEAP gewinnt!" : "Unentschieden!") :
            fourThinking ? "LEAP denkt..." : fourFull ? "Spalte voll!" : "Du bist dran");
  gfx.setCursor(infoX, top + 84);
  printDisplayText(gfx, running ? "R Links/Rechts: Spalte" : "R Mitte: Neue Runde");
  gfx.setCursor(infoX, top + 98);
  printDisplayText(gfx, running ? "R Mitte: Einwerfen" : "Stufe neu wählen");
  gfx.setCursor(infoX, top + 118);
  printDisplayText(gfx, "L Mitte: Zurück");
}
void Games::drawPet(Arduino_GFX &gfx) {
  time_t now = time(nullptr);
  struct tm local {};
  localtime_r(&now, &local);
  bool night = petAction == 3 || petNight(now > 1700000000, local.tm_hour);
  gfx.fillRect(86, 0, 256, 142, night ? 0x1086 : 0xb6ff);
  JsonVariantConst definition = petAssets;
  String background = definition["backgrounds"][night ? "night" : "day"] | "";
  // A complete local scene also covers missing packages and asynchronous decoding.
  bool backgroundShown =
      background.length() && petBackground.draw(gfx, petBlob(background), background, 86, 0, 256,
                                                142, true, night ? 0x1086 : 0xb6ff);
  if (!backgroundShown) {
    gfx.fillCircle(310, 36, 12, night ? 0xffde : 0xffe0);
    if (night) {
      gfx.fillCircle(315, 31, 11, 0x1086);
      for (int i = 0; i < 7; ++i)
        gfx.fillRect(104 + i * 29, 27 + (i % 3) * 11, 2, 2, 0xffff);
    } else {
      gfx.fillRoundRect(112, 32, 42, 10, 5, 0xffff);
      gfx.fillRoundRect(270, 56, 34, 8, 4, 0xffff);
    }
    gfx.fillRoundRect(86, 95, 256, 47, 18, night ? 0x1a68 : 0x6d69);
    gfx.fillRect(86, 113, 256, 29, night ? 0x1245 : 0x4545);
  }
  const char *actionNames[] = {"eating", "playing", "happy", "sleeping"};
  const char *mood = petAction >= 0 ? actionNames[petAction] : pet.mood();
  auto animation = definition["animations"][mood];
  auto frames = animation["frames"].as<JsonArrayConst>();
  if (!frames.size()) {
    animation = definition["animations"]["idle"];
    frames = animation["frames"].as<JsonArrayConst>();
  }
  String path;
  if (frames.size()) {
    uint32_t ms = std::max(250, animation["frameDurationMs"] | 400);
    uint32_t clock = petAction >= 0 ? millis() - actionAt : millis();
    path = frames[(clock / ms) % frames.size()].as<String>();
  }
  if (!path.length())
    path = avatarFrame(petManifest, millis()).c_str();
  // Small whole-body motion keeps even subtle four-frame assets lively.
  bool resting = String(mood) == "sleeping" || String(mood) == "tired";
  int beat = (millis() / 200) % 8;
  int lift = resting ? 0 : (beat < 4 ? beat : 7 - beat);
  if (String(mood) == "playing" || String(mood) == "happy")
    lift *= 2;
  int petX = 174 + (String(mood) == "playing" ? (beat - 3) * 2 : 0);
  int petY = 34 - lift;
  bool shown =
      suffix(path.c_str(), ".png") &&
      petImage.draw(gfx, petBlob(path), path, petX, petY, 80, 80, false, 0x10e5, true, true, true);
  if (!shown) {
    int cx = petX + 40, cy = petY + 40;
    gfx.fillCircle(cx, cy, 30, 0x06b8);
    if (resting) {
      gfx.drawLine(cx - 14, cy - 6, cx - 6, cy - 6, 0x0000);
      gfx.drawLine(cx + 6, cy - 6, cx + 14, cy - 6, 0x0000);
    } else {
      gfx.fillCircle(cx - 10, cy - 6, 3, 0x0000);
      gfx.fillCircle(cx + 10, cy - 6, 3, 0x0000);
    }
    if (String(mood) == "hungry" || String(mood) == "eating")
      gfx.fillCircle(cx, cy + 12, 4, 0x0000);
    else {
      int corner = String(mood) == "sad" ? 17 : 10;
      gfx.drawLine(cx - 7, cy + corner, cx, cy + 14, 0x0000);
      gfx.drawLine(cx, cy + 14, cx + 7, cy + corner, 0x0000);
    }
    if (String(mood) == "dirty") {
      gfx.fillCircle(cx - 18, cy + 9, 4, 0x8300);
      gfx.fillCircle(cx + 14, cy + 18, 3, 0x8300);
    }
  }
  const char *status = "Mir geht es gut";
  if (String(mood) == "happy")
    status = "Ich bin glücklich!";
  if (String(mood) == "hungry")
    status = "Ich habe Hunger!";
  if (String(mood) == "tired")
    status = "Ich bin müde";
  if (String(mood) == "dirty")
    status = "Bitte wasch mich";
  if (String(mood) == "sad")
    status = "Spiel mit mir!";
  if (petAction == 0)
    status = "Mjam, danke!";
  if (petAction == 1)
    status = "Juhu, spielen!";
  if (petAction == 2)
    status = "Wieder sauber!";
  if (petAction == 3)
    status = "Zzz... gute Nacht";
  gfx.fillRoundRect(94, 4, 240, 17, 5, 0x18e7);
  gfx.setTextSize(1);
  gfx.setTextColor(0xffff);
  gfx.setCursor(101, 9);
  printDisplayText(gfx, status);
  if (resting) {
    gfx.setCursor(258, 38 + beat / 2);
    printDisplayText(gfx, "z Z");
  } else if (String(mood) == "happy" || String(mood) == "playing") {
    gfx.fillCircle(264, 53 - lift, 3, 0xfbc0);
    gfx.drawLine(258, 53 - lift, 270, 53 - lift, 0xfbc0);
    gfx.drawLine(264, 47 - lift, 264, 59 - lift, 0xfbc0);
  }
  const char *needs[] = {"Satt", "Spaß", "Sauber", "Kraft"};
  const uint8_t values[] = {pet.food, pet.joy, pet.clean, pet.energy};
  gfx.fillRect(86, 117, 256, 25, 0x18e7);
  for (int i = 0; i < 4; ++i) {
    int x = 90 + i * 63;
    uint16_t color = values[i] < 55 ? 0xf9a0 : values[i] < 80 ? 0xffe0 : 0x07e0;
    gfx.setTextColor(0xffff);
    gfx.setCursor(x, 120);
    printDisplayText(gfx, needs[i]);
    gfx.fillRect(x, 132, 57, 5, 0x4a69);
    gfx.fillRect(x, 132, 57 * values[i] / 100, 5, color);
  }
  gfx.fillRect(342, 0, 86, 142, 0x18e7);
  const char *labels[] = {"Füttern", "Spielen", "Waschen", "Schlafen"};
  gfx.setTextSize(1);
  for (int i = 0; i < 4; ++i) {
    int y = 13 + i * 26;
    if (petSelection == i)
      gfx.fillRoundRect(346, y - 5, 78, 22, 4, 0x06b8);
    gfx.setTextColor(petSelection == i ? 0x10e5 : 0xffff);
    gfx.setCursor(350, y);
    printDisplayText(gfx, labels[i]);
  }
  gfx.setTextColor(0x9d35);
  gfx.setCursor(348, 121);
  printDisplayText(gfx, "R Mitte: OK");
  gfx.setCursor(348, 133);
  printDisplayText(gfx, "L: Zurück");
}
} // namespace leap

namespace leap {
void Games::drawFourOnline(Arduino_GFX &gfx,int left,int top) {
  auto &s=versus;
  gfx.setTextSize(1); gfx.setTextColor(0xffff); gfx.setCursor(left,top);
  printDisplayText(gfx,"Vier Gewinnt - Multiplayer");
  gfx.setCursor(left,top+26);
  if (s.phase==FourPhase::Connecting || s.phase==FourPhase::Error) {
    printDisplayText(gfx,s.phase==FourPhase::Error ? s.error : "Verbinde mit Homeserver...");
    gfx.setCursor(left,top+100);
    printDisplayText(gfx,"L Mitte: Zurück");
    if (s.phase==FourPhase::Error) { gfx.setCursor(left,top+80); printDisplayText(gfx,"R Mitte: Spielmodus wählen"); }
    return;
  }
  if (s.phase==FourPhase::Lobby) {
    gfx.printf("Suche Mitspieler: %lus",(unsigned long)((s.remainingMs+999)/1000));
    gfx.setCursor(left,top+52); printDisplayText(gfx,"Zwei Geräte pro Partie");
    gfx.setCursor(left,top+78); printDisplayText(gfx,"L Mitte: Suche abbrechen");
    return;
  }
  int me=fourPlayer();
  int boardY=top+23, info=left+140;
  auto stone=[&](int x,int y,unsigned player) {
    uint16_t color=accentColor(s.players[player].accent), ink=contrastInk(color);
    gfx.fillCircle(x,y,7,color);
    if (player==0) gfx.fillCircle(x,y,2,ink);
    else { gfx.drawLine(x-3,y-3,x+3,y+3,ink); gfx.drawLine(x-3,y+3,x+3,y-3,ink); }
  };
  gfx.fillRect(left,boardY,126,108,0x19f0);
  for (int r=0;r<6;++r) for (int c=0;c<7;++c) {
    int x=left+c*18+9,y=boardY+r*18+9;
    if (s.board[r][c]) stone(x,y,s.board[r][c]-1);
    else gfx.fillCircle(x,y,7,0x10e5);
  }
  if (s.phase==FourPhase::Playing && me>=0 && s.turn==me+1 && fourMultiplayer.online)
    gfx.fillRect(left+fourColumn*18+3,top+14,12,5,accentColor(s.players[me].accent));
  for (unsigned i=0;i<s.count;++i) {
    int y=top+27+i*20;
    stone(info+7,y,i);
    gfx.setTextColor(0xffff); gfx.setCursor(info+20,y-3);
    if (int(i)==me) printDisplayText(gfx,"Du");
    else { auto name=displayGlyphs(s.players[i].name).substr(0,23); gfx.print(name.c_str()); }
  }
  gfx.setCursor(info,top+65);
  if (!fourMultiplayer.online) printDisplayText(gfx,"Verbindung wird erneuert");
  else if (s.phase==FourPhase::Paused) gfx.printf("Pause: %lus",(unsigned long)((s.remainingMs+999)/1000));
  else if (s.phase==FourPhase::Finished)
    printDisplayText(gfx,s.winner==0 ? "Unentschieden" : s.winner==me+1 ? "Du gewinnst!" : "Du verlierst");
  else gfx.printf("%s: %lus",s.turn==me+1 ? "Dein Zug" : "Gegner am Zug",(unsigned long)((s.remainingMs+999)/1000));
  gfx.setCursor(info,top+84);
  if (s.phase==FourPhase::Finished) {
    bool available=s.count==2 && s.players[0].connected && s.players[1].connected && !s.players[0].left && !s.players[1].left;
    printDisplayText(gfx,!available ? "Mitspieler nicht mehr da" : me>=0 && s.players[me].rematch ? "Warte auf Revanche..." : "R Mitte: Revanche");
    gfx.setCursor(info,top+98);
    printDisplayText(gfx,!strcmp(s.reason,"turn_timeout") ? "Zugzeit abgelaufen" :
        !strcmp(s.reason,"disconnect_timeout") ? "Verbindung abgebrochen" :
        !strcmp(s.reason,"left") ? "Mitspieler hat verlassen" : !strcmp(s.reason,"draw") ? "Runde beendet" : "Vier gewinnt!");
  } else {
    printDisplayText(gfx,"R Links/Rechts: Spalte");
    gfx.setCursor(info,top+98); printDisplayText(gfx,s.board[0][fourColumn] ? "Spalte voll" : "R Mitte: Einwerfen");
  }
  gfx.setTextColor(0xffff); gfx.setCursor(info,top+118); printDisplayText(gfx,"L Mitte: Zurück");
}
} // namespace leap
