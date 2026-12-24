#pragma once
#include "world.hpp"
struct Input {
  int dx = 0, dy = 0;
  bool a = false, b = false, x = false;
  int step = 0;
  float lx = 0, ly = 0, rx = 0, ry = 0;
  float lt = 0, rt = 0;
  bool hand = false;
  bool use = false, aim = false, fire = false;
};
Point travel(Input k, float yaw) {
  float x = k.lx, z = -k.ly;
  float m = max(1.f, hypot(x, z));
  return {(x * cos(yaw) + z * sin(yaw)) / m, 0,
          (z * cos(yaw) - x * sin(yaw)) / m};
}
struct Run {
  int result = 0;
  float elapsed = 0;
};
struct Arcana : Run {
  mt19937 rng{random_device{}()};
  vector<int> deck, hand, pile;
  int hp = 55, foe = 22, stage = 0, mana = 3, shield = 0, pick = 0, turn = 0,
      oracle = 0;
  bool reward = false;
  float deal = 0, burst = 0;
  int combo = 1, last = -1, damage = 0;
  string suits[6] = {"SUN", "MOON", "STAR", "TOWER", "FOOL", "WORLD"};
  string foes[9] = {"WISP",   "SEER",  "KNIGHT", "ECLIPSE",      "HOUND",
                    "MIRROR", "WIDOW", "ABYSS",  "THE LAST KING"};
  Arcana() {
    for (int i = 0; i < 12; i++)
      deck.push_back(i * 3 + i % 3);
    draw();
  }
  void draw() {
    deal = 0;
    last = -1;
    combo = 1;
    while (hand.size() < 5) {
      if (pile.empty()) {
        pile = deck;
        shuffle(pile.begin(), pile.end(), rng);
      }
      hand.push_back(pile.back());
      pile.pop_back();
    }
    pick = 0;
  }
  int intent() {
    return 5 + stage + (turn * 3 + stage) % 5 + (stage % 4 == 3 ? 3 : 0);
  }
  void tick(Input k) {
    deal += 1.f / 60;
    burst -= 1.f / 60;
    pick = (pick + k.step + hand.size()) % hand.size();
    if (reward) {
      if (k.a) {
        deck.push_back(hand[pick]);
        hand.clear();
        pile.clear();
        draw();
        reward = false;
        foe = 22 + stage * 6;
        mana = 3;
        shield = 0;
        hp = min(55, hp + 8);
        oracle = stage;
      }
      return;
    }
    int card = hand[pick], v = 3 + card % 6, s = card / 6;
    if (k.a && mana) {
      mana--;
      combo =
          last >= 0 && (last % 6 == card % 6 || last / 6 == s) ? combo + 1 : 1;
      last = card;
      burst = .65;
      int before = foe;
      foe -= v + (s == 0 ? v : 0) + (oracle == 1 ? 2 : 0) + (s == 3 ? 5 : 0) +
             (s == 5 ? shield / 2 : 0);
      foe -= (combo - 1) * v;
      damage = before - foe;
      if (s == 1)
        shield += v;
      if (s == 2)
        hp = min(55, hp + v / 2);
      if (s == 3)
        hp -= 2;
      if (s == 4 && hand.size() > 1)
        mana++;
      hand.erase(hand.begin() + pick);
      pick = 0;
      if (hp <= 0) {
        result = -1;
        return;
      }
      if (foe <= 0) {
        if (++stage == 9) {
          result = 1;
          return;
        }
        reward = true;
        deal = 0;
        hand.clear();
        for (int i = 0; i < 3; i++)
          hand.push_back(rng() % 36);
        return;
      }
    }
    if (k.b || !mana || hand.empty()) {
      hp -= max(0, intent() - shield - oracle / 3);
      shield = oracle % 3;
      mana = 3 + (oracle == 8);
      turn++;
      hand.clear();
      draw();
      if (hp <= 0)
        result = -1;
    }
  }
  void paint() {
    sky(0x1a0928, 0x72254a);
    for (int i = 0; i < 160; i++) {
      float x = fmod(i * 77.2 + clockTime * 3, 640.),
            y = fmod(i * 127.9 + clockTime * 6, 360.);
      box(x, y, 2, 2, gold, 80);
    }
    for (int i = 0; i < 3; i++) {
      int x = 12 + i * 208;
      box(x, 33, 200, 68, 0xdda65a);
      box(x + 2, 35, 196, 64, 0x24152d);
      label(i == 0   ? "LIFE   " + num(hp)
            : i == 1 ? foes[min(stage, 8)]
                     : "POWER   " + num(mana),
            x + 100, 44, 1.8, gold);
      label(i == 0   ? "WARD   " + num(shield)
            : i == 1 ? "HP " + num(foe) + "   HIT " + num(intent())
                     : "GATE " + num(min(9, stage + 1)) + " / 9",
            x + 100, 76, 1.42);
    }
    label(reward ? "CHOOSE A CARD"
                 : ("CHAIN  X " + num(combo) + "    MATCH SUIT OR RANK"),
          320, 115, 1.55, gold);
    string effects[] = {"DOUBLE",    "WARD",   "HEAL",
                        "+5  -2 HP", "REFUND", "+WARD"};
    for (int i = 0; i < int(hand.size()); i++) {
      int c = hand[i], s = c / 6;
      float x = 320 + (i - (hand.size() - 1) * .5f) * 116,
            y = (i == pick ? 144 : 166) + 3 * sin(clockTime * 3 + i) +
                max(0.f, 1 - deal * 4 + i * .13f) * 218;
      box(x - 49, y + 5, 108, 144, ink, 155);
      box(x - 54, y, 108, 144, i == pick ? white : gold);
      box(x - 51, y + 3, 102, 138, 0x301229);
      SDL_FRect src{512.f * (s % 3), 512.f * (s / 3), 512, 512},
          dst{x - 48, y + 6, 96, 96};
      SDL_RenderTexture(r, tarot, &src, &dst);
      label(suits[s], x, y + 106, 1.65, gold);
      label(effects[s], x, y + 126, 1.2);
      oval(x - 40, y + 14, 13, 13, ink);
      label(num(3 + c % 6), x - 40, y + 6, 2, white);
      if (i == pick) {
        float j = fmod(clockTime * 90, 144.);
        box(x - 53, y + j, 106, 5, white, 68);
      }
    }
    if (burst > 0) {
      float t = 1 - burst / .65f;
      for (int i = 0; i < 44; i++) {
        float a = i * 2.4, d = t * (62 + i * 3);
        box(320 + cos(a) * d, 139 + sin(a) * d, 4, 4, i % 2 ? cyan : gold,
            255 * (1 - t));
      }
      label("-" + num(damage), 320, 147 - t * 45, 3.8, white);
    }
  }
};
#include "station.hpp"
SDL_Texture *sprites;
void sprite(int i, float x, float y, float w, float h) {
  SDL_FRect src{float(314 * (i % 4) + 7), float(313 * (i / 4) + 8), 299, 295},
      dst{x - w / 2, y - h, w, h};
  SDL_RenderTexture(r, sprites, &src, &dst);
}
void fx(int);
void markComplete(int);
int unlocked = 0;
void save();
#include "racing.hpp"
struct Mount {
  bool mounted = false;
  int model = 0, level = 0;
  float dist = 0, speed = 0, energy = 100;
  void horse(Point p) {
    auto &w = world;
    Color coats[] = {0xb46232, 0xf0dabb, 0x4a3032};
    Color c = coats[model % 3];
    w.orb(p + Point{0, 1.17, 0}, .46, .51, 1, c);
    w.orb(p + Point{0, 1.63, .75}, .29, .64, .35, c);
    w.orb(p + Point{0, 2, 1.04}, .25, .31, .44, c);
    for (float s : {-1.f, 1.f}) {
      w.block(p + Point{s * .15f, 2.19, .92}, .07, .23, .08, -1, c, .2);
      for (float z : {-.61f, .61f}) {
        float t = sin(dist * 1.5f + s * 1.6f + z * 2) * min(1.f, speed * .18f);
        w.orb(p + Point{s * .27f, .78f, z + t * .08f}, .14, .47, .18, c);
        w.block(p + Point{s * .27f, max(0.f, .23f * t), z + t * .19f}, .094, .6,
                .1, -1, 0x402831);
      }
    }
    w.orb(p + Point{.09f * sin(dist), .92, -.96}, .14, .54, .13, 0x3c2420);
    if (mounted)
      w.person(p + Point{0, .93, 0}, 0x365782, 0, -1);
  }
};
#include "depths.hpp"
#include "valley.hpp"
