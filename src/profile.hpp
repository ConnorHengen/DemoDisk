#pragma once
#include <filesystem>
struct Records {
  int kits[4]{}, shoes = 0, breed = 0, delivery = 0, rider = 0;
  int runs[3]{}, cogs[3]{};
  int setup[8]{}, mixLevel[8]{8, 8, 8, 8, 8, 8, 8, 8};
  int events = 0, cash = 0, engines[4]{};
  int starter = 0, owned[78]{}, lists[3][78]{};
  int vaults = 0, score = 0, metres = 0, champions = 0, trust = 0, rails = 0;
  int times[3]{}, paint[4]{}, tune[4]{}, cards[78]{};
};
Records records;
void save();
