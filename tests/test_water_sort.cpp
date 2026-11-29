#include "WaterSort.h"
#include <array>
#include <cassert>
#include <iostream>
#include <queue>
#include <set>
#include <utility>

using namespace leap::water_sort;

static std::array<uint16_t, MaxBottles> canonical(const Board &board) {
  std::array<uint16_t, MaxBottles> key{};
  std::copy_n(board.bottles, board.count, key.begin());
  std::sort(key.begin(), key.end());
  return key;
}

static int shortestSolution(const Board &start) {
  std::set<std::array<uint16_t, MaxBottles>> seen{canonical(start)};
  std::queue<std::pair<Board, int>> pending;
  pending.push({start, 0});
  while (!pending.empty()) {
    const auto [board, depth] = pending.front();
    pending.pop();
    if (solved(board))
      return depth;
    for (int from = 0; from < board.count; ++from)
      for (int to = 0; to < board.count; ++to) {
        const int amount = pourAmount(board, from, to);
        if (!amount)
          continue;
        Board next = board;
        transfer(next, from, to, amount);
        if (seen.insert(canonical(next)).second)
          pending.push({next, depth + 1});
      }
  }
  return -1;
}

int main() {
  Progress game;
  game.board = {4, {0x2211, 0x112, 0x222, 0}};
  const Board initial = game.board;
  assert(!game.pour(0, 1) && !game.pour(0, 0) && !game.pour(3, 1));
  assert(pourAmount(game.board, 0, 2) == 1);
  assert(game.pour(0, 2) && game.board.bottles[0] == 0x211 && corked(game.board.bottles[2]));
  assert(!game.pour(2, 3));
  assert(game.undo() && !game.undo());
  assert(std::equal(initial.bottles, initial.bottles + MaxBottles, game.board.bottles));

  game.loadRound(0, 0);
  assert(game.pour(0, 2));
  for (int i = 0; i < 50; ++i)
    assert(game.pour(i % 2 ? 3 : 2, i % 2 ? 2 : 3));
  assert(game.undoCount == Progress::UndoLimit);
  uint8_t bytes[Progress::SaveSize];
  game.encode(bytes);
  Progress restored;
  assert(restored.decode(0, bytes, sizeof(bytes)));
  assert(restored.undoCount == Progress::UndoLimit);
  for (int i = 0; i < Progress::UndoLimit; ++i)
    assert(restored.undo());
  bytes[sizeof(bytes) - 1] = 0xff;
  assert(!restored.decode(0, bytes, sizeof(bytes)));

  for (int difficulty = 0; difficulty < DifficultyCount; ++difficulty) {
    int previous = 0;
    for (int round = 0; round < RoundsPerDifficulty; ++round) {
      game.loadRound(difficulty, round);
      game.encode(bytes);
      assert(restored.decode(difficulty, bytes, sizeof(bytes)));
      const int moves = shortestSolution(game.board);
      assert(moves >= 3 && moves <= 20 && moves >= previous);
      previous = moves;
      if (difficulty == 2 && round >= 20)
        assert(std::none_of(game.board.bottles, game.board.bottles + game.board.count,
                            [](uint16_t bottle) { return bottle == 0; }));
    }
  }
  std::cout << "PASS: all 90 water-sort puzzles, shortest solutions, cork rules and save validation\n";
}
