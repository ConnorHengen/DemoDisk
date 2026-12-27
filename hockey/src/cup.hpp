#pragma once
#include <algorithm>
#include <random>
#include <vector>
struct Cup {
  std::vector<int> field;
  int round = 0;
  void start(int team) {
    field = {team};
    for (int i = 0; i < 10; i++)
      if (i != team)
        field.push_back(i);
    auto rng = std::mt19937(std::random_device{}());
    std::shuffle(field.begin() + 1, field.end(), rng);
    round = 0;
  }
  void advance() {
    std::vector<int> next{field[0]};
    int games = field.size() == 10 ? 2 : int(field.size() / 2);
    for (int i = 1; i < games; i++)
      next.push_back(field[i * 2 + std::random_device{}() % 2]);
    next.insert(next.end(), field.begin() + games * 2, field.end());
    field = next;
    round++;
  }
};
