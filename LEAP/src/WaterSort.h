#pragma once
#include "WaterSortLevels.h"
#include <algorithm>
#include <cstddef>

namespace leap::water_sort {
inline constexpr int Capacity = 4, MaxColors = 5;

inline uint8_t layer(uint16_t bottle, int slot) {
  return (bottle >> (4 * slot)) & 0xf;
}

inline int height(uint16_t bottle) {
  int size = 0;
  for (; bottle; bottle >>= 4)
    ++size;
  return size;
}

inline bool corked(uint16_t bottle) {
  uint16_t color = layer(bottle, 0);
  return color && bottle == color * 0x1111u;
}

inline bool solved(const Board &board) {
  for (int i = 0; i < board.count; ++i)
    if (board.bottles[i] && !corked(board.bottles[i]))
      return false;
  return true;
}

inline int pourAmount(const Board &board, int source, int target) {
  if (source < 0 || source >= board.count || target < 0 || target >= board.count || source == target)
    return 0;
  const uint16_t from = board.bottles[source], to = board.bottles[target];
  const int fromSize = height(from), toSize = height(to);
  if (!fromSize || corked(from) || toSize == Capacity)
    return 0;
  const uint8_t color = layer(from, fromSize - 1);
  if (toSize && layer(to, toSize - 1) != color)
    return 0;
  int amount = 1;
  while (amount < fromSize && amount < Capacity - toSize && layer(from, fromSize - 1 - amount) == color)
    ++amount;
  return amount;
}

inline void transfer(Board &board, int source, int target, int amount) {
  auto &from = board.bottles[source];
  auto &to = board.bottles[target];
  const int offset = height(to);
  const uint16_t color = layer(from, height(from) - 1);
  for (int i = 0; i < amount; ++i)
    to |= color << (4 * (offset + i));
  const int keep = height(from) - amount;
  from &= (1u << (4 * keep)) - 1;
}

struct Progress {
  static constexpr int UndoLimit = 24;
  static constexpr size_t SaveSize = 3 + 2 * MaxBottles + UndoLimit;
  int round = 0;
  Board board{};
  int undoCount = 0;
  uint8_t history[UndoLimit]{};

  void loadRound(int difficulty, int index) {
    round = index;
    board = Levels[difficulty][index];
    undoCount = 0;
  }

  bool pour(int source, int target) {
    const int amount = pourAmount(board, source, target);
    if (!amount)
      return false;
    if (undoCount == UndoLimit)
      std::move(history + 1, history + UndoLimit, history);
    else
      ++undoCount;
    // Pack source, target and amount in 3, 3 and 2 bits respectively.
    history[undoCount - 1] = source | (target << 3) | ((amount - 1) << 6);
    transfer(board, source, target, amount);
    return true;
  }

  bool undo() {
    if (!undoCount)
      return false;
    const int move = history[undoCount - 1];
    const int source = move & 7, target = (move >> 3) & 7, amount = (move >> 6) + 1;
    if (source >= board.count || target >= board.count || source == target)
      return false;
    const int targetSize = height(board.bottles[target]);
    if (targetSize < amount || height(board.bottles[source]) + amount > Capacity)
      return false;
    for (int i = 1; i < amount; ++i)
      if (layer(board.bottles[target], targetSize - 1 - i) != layer(board.bottles[target], targetSize - 1))
        return false;
    Board previous = board;
    transfer(previous, target, source, amount);
    if (pourAmount(previous, source, target) != amount)
      return false;
    board = previous;
    --undoCount;
    return true;
  }

  void encode(uint8_t *out) const {
    out[0] = 1;
    out[1] = round;
    out[2] = undoCount;
    for (int i = 0; i < MaxBottles; ++i) {
      out[3 + 2 * i] = board.bottles[i] & 0xff;
      out[4 + 2 * i] = board.bottles[i] >> 8;
    }
    std::fill(out + 3 + 2 * MaxBottles, out + SaveSize, 0);
    std::copy_n(history, undoCount, out + 3 + 2 * MaxBottles);
  }

  bool decode(int difficulty, const uint8_t *data, size_t size) {
    if (size != SaveSize || data[0] != 1 || data[1] > RoundsPerDifficulty || data[2] > UndoLimit)
      return false;
    Progress candidate;
    const bool finished = data[1] == RoundsPerDifficulty;
    candidate.loadRound(difficulty, std::min(int(data[1]), RoundsPerDifficulty - 1));
    const Board initial = candidate.board;
    candidate.round = data[1];
    candidate.undoCount = data[2];
    int inventory[MaxColors + 1]{};
    for (int i = 0; i < MaxBottles; ++i) {
      const uint16_t bottle = data[3 + 2 * i] | (uint16_t(data[4 + 2 * i]) << 8);
      if (i >= initial.count && bottle)
        return false;
      candidate.board.bottles[i] = bottle;
      for (int j = 0; j < Capacity; ++j) {
        const uint8_t color = layer(bottle, j);
        if (color > MaxColors || (!color && j < height(bottle)))
          return false;
        ++inventory[color];
        --inventory[layer(initial.bottles[i], j)];
      }
    }
    for (int difference : inventory)
      if (difference)
        return false;
    if (solved(candidate.board) != finished || (finished && candidate.undoCount))
      return false;
    std::copy_n(data + 3 + 2 * MaxBottles, candidate.undoCount, candidate.history);
    Progress rewind = candidate;
    while (rewind.undoCount)
      if (!rewind.undo())
        return false;
    *this = candidate;
    return true;
  }
};
} // namespace leap::water_sort
