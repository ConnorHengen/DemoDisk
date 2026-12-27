#pragma once
#include <filesystem>
struct Records {
  int starter = 0, owned[78]{}, lists[3][78]{};
  int vaults = 0, score = 0, metres = 0, champions = 0, trust = 0, rails = 0;
  int times[3]{}, paint[4]{}, tune[4]{}, cards[78]{};
};
Records records;
void save();
