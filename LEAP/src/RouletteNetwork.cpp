#include "Roulette.h"
#include "AccentColor.h"
#include "DeviceConfig.h"
#include "Transport.h"

namespace leap {
namespace {
struct Command {
  uint32_t generation, round;
  RouletteAction action;
  uint8_t field, amount;
};

QueueHandle_t incoming = nullptr, outgoing = nullptr;
std::atomic<uint32_t> generation{0};
std::atomic<bool> enabled{false};
bool taskReady = false;

bool decode(JsonVariantConst frame, RouletteSnapshot &out) {
  JsonArrayConst players = frame["players"];
  if (players.isNull() || players.size() > 4 || !frame["round"].is<uint32_t>() ||
      !frame["balance"].is<int>() || !frame["remaining"].is<uint32_t>())
    return false;
  out = RouletteSnapshot{};
  const char *phase = frame["phase"] | "";
  if (!strcmp(phase, "lobby"))
    out.phase = RoulettePhase::Lobby;
  else if (!strcmp(phase, "betting"))
    out.phase = RoulettePhase::Betting;
  else if (!strcmp(phase, "result"))
    out.phase = RoulettePhase::Result;
  else
    return false;
  out.count = players.size();
  const int me = frame["me"] | -1;
  out.number = frame["number"] | -1;
  out.round = frame["round"].as<uint32_t>();
  out.remaining = frame["remaining"].as<uint32_t>();
  out.balance = frame["balance"].as<int>();
  out.stake = frame["stake"] | 0;
  out.payout = frame["payout"] | 0;
  out.seq = frame["seq"] | 0u;
  if (me < -1 || me >= out.count || out.balance < 0 || out.balance > RouletteMaximum ||
      out.remaining > 30000 || (out.phase == RoulettePhase::Result && (out.number < 0 || out.number > 36)))
    return false;
  out.me = me;
  snprintf(out.error, sizeof(out.error), "%s", frame["error"] | "");
  int index = 0;
  for (JsonObjectConst player : players) {
    auto &entry = out.players[index++];
    snprintf(entry.name, sizeof(entry.name), "%s", player["name"] | "");
    entry.color = accentColor(player["color"] | "");
    entry.ready = player["ready"] | false;
    for (JsonArrayConst bet : player["bets"].as<JsonArrayConst>()) {
      const int field = bet[0] | -1, amount = bet[1] | 0;
      if (field < 0 || field >= RouletteFields || amount <= 0 || amount > 6400)
        return false;
      entry.bets[field] = amount;
    }
  }
  out.online = true;
  return true;
}

bool exchange(const String &path, const Command &command, uint32_t seq, RouletteSnapshot &state) {
  static Transport transport;
  if (WiFi.status() != WL_CONNECTED)
    return false;
  const char *actions[] = {"sync", "bet", "undo", "ready", "leave"};
  JsonDocument body(&jsonRam), response(&jsonRam);
  body["action"] = actions[int(command.action)];
  body["round"] = command.round;
  body["seq"] = seq;
  body["field"] = command.field;
  body["amount"] = command.amount;
  if (!transport.json(path, response, &body, 1700)) {
    if (transport.status == 403 || transport.status == 404)
      state.phase = RoulettePhase::Failed;
    return false;
  }
  return decode(response.as<JsonVariantConst>(), state);
}

void work(void *) {
  uint32_t current = 0, lastRequest = 0, lastSuccess = 0, sequence = 0;
  bool active = false, pending = false;
  Command command{};
  RouletteSnapshot state, next;
  String path;
  for (;;) {
    const uint32_t requested = generation.load();
    if (current != requested) {
      if (active && path.length())
        exchange(path, Command{current, 0, RouletteAction::Leave, 0, 0}, 0, next);
      current = requested;
      active = enabled.load();
      pending = false;
      sequence = 0;
      state = RouletteSnapshot{};
      lastSuccess = millis();
      lastRequest = lastSuccess - 450;
      if (active)
        path = String("/api/v1/devices/") + Transport::encode(deviceSettings.deviceId) + "/roulette";
    }
    const uint32_t now = millis();
    if (active && enabled.load() && state.phase != RoulettePhase::Failed) {
      if (!pending) {
        while (xQueueReceive(outgoing, &command, 0) == pdTRUE) {
          if (command.generation == current && command.round == state.round) {
            pending = true;
            sequence = state.seq + 1;
            break;
          }
        }
      }
      if (now - lastRequest >= (pending ? 80u : 450u)) {
        const Command request = pending ? command : Command{current, 0, RouletteAction::Sync, 0, 0};
        next = state;
        lastRequest = now;
        if (exchange(path, request, pending ? sequence : 0, next)) {
          pending = false;
          state = next;
          lastSuccess = millis();
        } else {
          state.online = false;
          if (next.phase == RoulettePhase::Failed || millis() - lastSuccess >= 20000)
            state.phase = RoulettePhase::Failed;
        }
        state.generation = current;
        xQueueOverwrite(incoming, &state);
      }
    }
    vTaskDelay(pdMS_TO_TICKS(active ? 40 : 150));
  }
}
bool beginNetwork() {
  incoming = xQueueCreate(1, sizeof(RouletteSnapshot));
  outgoing = xQueueCreate(8, sizeof(Command));
  if (incoming && outgoing &&
      xTaskCreatePinnedToCore(work, "leap-roulette", 12288, nullptr, 1, nullptr, 0) == pdPASS)
    return true;
  if (incoming)
    vQueueDelete(incoming);
  if (outgoing)
    vQueueDelete(outgoing);
  incoming = outgoing = nullptr;
  return false;
}
} // namespace

bool startRouletteNetwork() {
  if (!taskReady)
    taskReady = beginNetwork();
  if (!taskReady)
    return false;
  enabled = true;
  ++generation;
  return true;
}

void closeRouletteNetwork() {
  enabled = false;
  ++generation;
}

bool pollRouletteNetwork(RouletteSnapshot &out) {
  static RouletteSnapshot delivery;
  if (!incoming || xQueueReceive(incoming, &delivery, 0) != pdTRUE || delivery.generation != generation.load())
    return false;
  out = delivery;
  return true;
}

void sendRouletteCommand(RouletteAction action, uint32_t round, uint8_t field, uint8_t amount) {
  if (!enabled)
    return;
  Command command{generation.load(), round, action, field, amount};
  xQueueSend(outgoing, &command, 0);
}
} // namespace leap
