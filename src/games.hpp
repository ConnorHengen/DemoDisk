#pragma once
#include "world.hpp"
struct Input {
  int dx = 0, dy = 0;
  bool a = false, b = false, x = false;
  int step = 0;
};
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
struct Station : Run {
  string map[11] = {"#############", "#...#.......#", "#.#.#.#####.#",
                    "#.#...#.....#", "#.#####.###.#", "#.....#.#...#",
                    "###.#.#.#.###", "#...#...#...#", "#.#########.#",
                    "#...........#", "#############"};
  float x = 1.5, y = 1.5, a = 0;
  bool lamp = true;
  int phase = 0, dial = 0;
  int tx[5] = {3, 5, 11, 7, 1}, ty[5] = {1, 5, 1, 7, 9},
      codes[5] = {3, 7, 2, 9, 5};
  string clues[5] = {"FUSE / HALF OF SIX", "RADIO / DAYS IN A WEEK",
                     "LOCK / TWIN SIGNALS", "BEACON / THREE SQUARED",
                     "AIRLOCK / FIRST PLUS THIRD"};
  string log[5] = {"NO RESPONSE FROM BASE", "THE CREW LEFT IN JULY",
                   "THE VOICE IS YOURS", "THE STATION IS UNDER ICE",
                   "YOU ARE THE LAST TRANSMISSION"};
  void tick(Input k) {
    a += k.dx * .043;
    float u = x - k.dy * .045 * cos(a), v = y - k.dy * .045 * sin(a);
    if (map[int(v)][int(u)] != '#') {
      x = u;
      y = v;
    }
    if (k.b)
      lamp = !lamp;
    if (k.x)
      dial = (dial + 1) % 10;
    if (k.a && int(x) == tx[phase] && int(y) == ty[phase] &&
        dial == codes[phase]) {
      dial = 0;
      if (++phase == 5)
        result = 1;
    }
  }
  void paint() {
    auto &w = world;
    w.begin({y * 3, 1.55f + .04f * sin(elapsed * 7), x * 3}, a, .04, ink,
            0x030712, lamp ? 19 : 6, lamp);
    int p = min(4, phase);
    for (int i = 1; i < 10; i++)
      for (int j = 1; j < 12; j++)
        if (map[i][j] != '#') {
          float X = i * 3, Z = j * 3;
          w.quad({X, 0, Z + 3}, {X + 3, 0, Z + 3}, {X + 3, 0, Z}, {X, 0, Z}, 1);
          w.quad({X, 3, Z + 3}, {X + 3, 3, Z + 3}, {X + 3, 3, Z}, {X, 3, Z}, 2,
                 white, .84f + .15f * sin(clockTime * 14));
          for (int s : {-1, 1}) {
            float b = X + (s + 1) * 1.5f, c = Z + (s + 1) * 1.5f;
            if (map[i + s][j] == '#')
              w.quad({b, 3, Z}, {b, 3, Z + 3}, {b, 0, Z + 3}, {b, 0, Z}, 0);
            if (map[i][j + s] == '#')
              w.quad({X, 3, c}, {X + 3, 3, c}, {X + 3, 0, c}, {X, 0, c},
                     (i + j) % 3 ? 0 : 3);
            w.block({X + 1.5f + s * 1.32f, 2.57f, Z + 1.5f}, .09, .14, 1.5, -1,
                    0xb66130);
          }
          if (j == tx[p] && i == ty[p]) {
            w.block({X + 1.5f, 0, Z + 1.5f}, .44, 1.28, .32, 3);
            w.block({X + 1.5f, 1.28, Z + 1.5f}, .39, .12, .28, -1, gold);
          }
        }
    w.present();
    for (int i = 0; i < 11; i++)
      for (int j = 0; j < 13; j++)
        box(15 + j * 6, 37 + i * 6, 6, 6, map[i][j] == '#' ? ink : 0x435065);
    box(15 + tx[p] * 6, 37 + ty[p] * 6, 6, 6, gold);
    line(15 + x * 6, 37 + y * 6, 15 + x * 6 + 9 * cos(a),
         37 + y * 6 + 9 * sin(a), cyan);
    box(0, 273, 640, 58, ink, 197);
    label(log[p], 320, 281, 1.5, cyan);
    label(clues[p] + "    X  DIAL " + num(dial), 320, 305, 1.6, gold);
  }
};
SDL_Texture *sprites;
void sprite(int i, float x, float y, float w, float h) {
  SDL_FRect src{float(314 * (i % 4) + 7), float(313 * (i / 4) + 8), 299, 295},
      dst{x - w / 2, y - h, w, h};
  SDL_RenderTexture(r, sprites, &src, &dst);
}
struct Course : Run {
  bool city = false, mounted = false, freeRide = false;
  int model = 0, level = 0, route = 0, gate = 1, hits = 0;
  float steering = 0, speed = 0, dist = 0, lane = 0, energy = 100, time = 0;
  float curve(float s) {
    return sin(s * .017 + route) * .64 + sin(s * .031) * .22;
  }
  void tick(Input k) {
    if (k.a)
      mounted = !mounted;
    if (!mounted) {
      if (k.x && dist < 40)
        model = (model + 1) % (city ? 4 : 3);
      if (k.b && dist < 40) {
        level = min(4, level + 1);
        energy = 100;
      }
      lane = clamp(lane + k.dx * .012f, -1.f, 1.f);
      dist = clamp(dist - k.dy * .05f, 0.f, 1080.f);
      speed = 0;
      return;
    }
    time += 1.f / 60;
    float limit =
        city ? 39 + model * 2 + level * 2 : 19 + level + (energy > 0 ? 7 : 0);
    speed = clamp(speed + (-k.dy * (city ? .55f : .28f) - .09f), 0.f, limit);
    energy = clamp(energy + (speed > 22 ? -.11f : .18f), 0.f, 100.f);
    steering +=
        (k.dx * (.32f - model * .018f) - steering) * (city ? .16f : .11f);
    lane = clamp(lane + speed * sin(steering) / 360, -1.4f, 1.4f);
    if (abs(lane) > 1)
      speed *= .94;
    dist += speed * cos(steering) / 60;
    if (dist >= gate * 90) {
      if (abs(lane - curve(gate * 90)) < .52)
        hits++;
      else
        speed *= .4;
      gate++;
    }
    if (gate > 12) {
      if (hits >= 8 && (!city || time < 34 - route * 2) && !freeRide) {
        if (++route == (city ? 3 : 2)) {
          result = 1;
          freeRide = true;
        }
      }
      gate = 1;
      dist = time = steering = lane = 0;
      hits = 0;
      mounted = false;
      energy = 100;
    }
  }
  float center(float z) {
    return 13 * sin(z * .019f + route) + 4 * sin(z * .038f);
  }
  void car(Point p, int id) {
    auto &w = world;
    Color paints[] = {0xcddcef, 0xeb3624, 0xffbe13, 0x307aff};
    Color c = paints[id];
    w.block(p + Point{0, .27, 0}, 1, .52, 2, -1, c, .95);
    w.block(p + Point{0, .79, .1}, .88, .58, 1.2, -1, 0x1c374d, .7);
    w.block(p + Point{0, 1.37, .1}, .64, .05, .87, -1, c);
    for (float s : {-1.f, 1.f}) {
      for (float z : {-1.24f, 1.25f})
        w.orb(p + Point{s * .95f, .37, z}, .18, .39, .4, 0x202030);
      w.block(p + Point{s * .64f, .56, -2}, .27, .15, .04, -1, 0xff2814);
      w.block(p + Point{s * .68f, .76, -1.69}, .04, .3, .07, -1, ink);
    }
    w.block(p + Point{0, 1.06, -1.69}, 1.09, .09, .18, -1, c);
    w.block(p + Point{0, .35, -2}, .25, .13, .025, -1, white);
  }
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
  void paint() {
    auto &w = world;
    float X = center(dist) + lane * 6;
    float yaw = atan((center(dist + 9) - center(dist)) / 9) + steering * .55f;
    w.begin({X - 7 * sin(yaw), city ? 3.35f : 3.1f, dist - 7 * cos(yaw)}, yaw,
            .23, city ? 0x3470a9 : 0x478dd1, city ? 0xf1b5a1 : 0xfff0cb, 145);
    for (int i = int(dist / 6) - 2; i < int(dist / 6) + 25; i++) {
      float z = i * 6, b = center(z), e = center(z + 6);
      for (int j = -4; j <= 4; j++) {
        float u = j * 6 - 3, v = u + 6;
        w.quad({e + u, 0, z + 6}, {e + v, 0, z + 6}, {b + v, 0, z},
               {b + u, 0, z}, abs(j) <= 1 ? (city ? 13 : 5) : (city ? 14 : 4));
      }
      for (float s : {-1.f, 1.f}) {
        float off = s * 8.8f;
        if (city) {
          w.quad({e + off, .02, z + 6}, {e + off + .19f, .02, z + 6},
                 {b + off + .19f, .02, z}, {b + off, .02, z}, -1, cyan);
          if (i % 2 == 0) {
            float h = 9 + abs(i * 13 + int(s) * 7) % 28;
            for (int f = 0; f < h; f += 7)
              w.block({b + s * 17, float(f), z}, 5, 7, 5, 12);
            if (i % 4 == 0)
              w.block({b + s * 11.8f, 4, z}, .22, 6, 3, 15);
          }
          if (i % 3 == 0) {
            w.block({b + s * 10, 0, z}, .08, 6, .08, -1, ink);
            w.block({b + s * 9, 6, z}, 1.1, .1, .15, -1, white);
          }
        } else {
          w.tree({b + s * (12 + abs(i % 5)), 0, z});
          w.block({b + s * 10, 0, z}, .12, 1.32, .13, 6);
          w.quad({b + s * 10, 1, z}, {e + s * 10, 1, z + 6},
                 {e + s * 10, .78, z + 6}, {b + s * 10, .78, z}, 6);
          if (i % 5 == 0)
            w.orb({b + s * 32, 0, z}, 15, 7 + abs(i % 8), 18, 0x7d983b);
        }
      }
    }
    for (int i = gate; i <= 12; i++) {
      float z = i * 90;
      if (z - dist > 145)
        break;
      float x = center(z) + curve(z) * 6;
      for (float s : {-1.f, 1.f})
        w.block({x + s * 3.12f, 0, z}, .15, 4, .16, -1, gold);
      w.block({x, 4, z}, 3.3, .49, .24, city ? 15 : 6);
    }
    Point p{X, 0, dist};
    if (city) {
      car(p, model);
      for (int i = 0; i < 3; i++) {
        float z = time * (30 + i * 3 + route) + 12 - dist;
        if (z > -4 && z < 120)
          car({center(dist + z) + (i - 1) * 4, 0, dist + z}, (i + 1) % 4);
      }
    } else
      horse(p);
    if (!mounted)
      w.person(p + Point{-1.72, 0, 0}, 0x385485, 0, -1);
    w.present();
    box(10, 31, 190, 49, ink, 190);
    label("GATES " + num(hits) + "/8    " + num(time) + " SEC", 105, 38, 1.35);
    label(city ? "TUNE " + num(level) : "STAMINA " + num(energy), 105, 60, 1.45,
          gold);
    label(num(speed * 3.6) + " KM/H", 560, 296, 2);
    if (mounted) {
      box(230, 32, 180, 24, ink, 182);
      label(freeRide ? "FREE RIDE"
                     : ("COURSE " + num(route + 1) +
                        (city ? " / " + num(34 - route * 2) + " SEC" : "")),
            320, 39, 1.3, gold);
    }
    if (!mounted)
      label("A   " + string(city ? "DRIVE" : "MOUNT"), 320, 302, 1.8, gold);
  }
};
struct Quest : Run {
  float camera = 0;
  float x = 123, y = 243, u = 495, v = 185, cool = 0, flash = 0;
  int hp = 100, mana = 6, weapon = 0, stage = 0, enemy = 24, coins = 0;
  string names[3] = {"RAPIER", "AXE", "STAFF"};
  string speech = "SPEAK TO THE GARDENER";
  void tick(Input k) {
    if (stage)
      camera = atan2((u - x) / 20, (y - v) / 18);
    x = clamp(x + 2 * (k.dx * cos(camera) - k.dy * sin(camera)), 25.f, 615.f);
    y = clamp(y + 2 * (k.dy * cos(camera) + k.dx * sin(camera)), 155.f, 310.f);
    cool -= .0167;
    flash = max(0.f, flash - .0167f);
    if (k.x)
      weapon = (weapon + 1) % 3;
    if (k.a && (!stage || coins) && hypot(x - 90, y - 215) < 65) {
      if (!stage) {
        stage = 1;
        speech = "BREAK THE FIVE SEALS";
      } else if (coins) {
        coins--;
        hp = min(100, hp + 35);
        mana += 3;
        speech = "A ROSE FOR YOUR WOUNDS";
      }
      return;
    }
    if (!stage)
      return;
    float d = hypot(x - u, y - v);
    if (d > 28) {
      u += (x - u) / d * (.45 + stage * .11);
      v += (y - v) / d * (.45 + stage * .11);
    } else if (cool <= 0) {
      hp -= 4 + stage;
      cool = .75;
      if (hp <= 0) {
        result = -1;
        return;
      }
    }
    if (flash <= 0) {
      if (k.b && mana) {
        mana--;
        flash = .32;
        enemy -= weapon == 0 ? 19 : 10;
        if (weapon == 1)
          hp = min(100, hp + 12);
        if (weapon == 2)
          u = 550;
      } else if (k.a && d < 76 + weapon * 18) {
        flash = weapon == 1 ? .48 : .23;
        enemy -= weapon == 1 ? 19 : 8;
      }
    }
    if (enemy <= 0) {
      coins++;
      if (++stage == 7) {
        result = 1;
        return;
      }
      enemy = stage == 6 ? 120 : 24 + stage * 7;
      u = 550;
      v = 170;
      speech = stage == 6 ? "SLAY THE ROOT KING" : "RETURN TO TRADE OR FIGHT";
    }
  }
  void paint() {
    auto &w = world;
    Point p{x / 20, 0, -y / 18};
    float yaw = stage ? atan2((u - x) / 20, (y - v) / 18) : 0;
    w.begin(p + Point{-5 * sin(yaw), 3, -5 * cos(yaw)}, yaw, .29, 0x4774a2,
            0xffdfa7, 54);
    for (int i = -2; i < 14; i++)
      for (int j = -12; j < 5; j++) {
        float a = i * 3, b = j * 3;
        w.quad({a, 0, b + 3}, {a + 3, 0, b + 3}, {a + 3, 0, b}, {a, 0, b},
               j == -4 || i == 3 ? 9 : 4);
      }
    for (int i = -1; i <= 11; i++) {
      float a = i * 3;
      w.block({a, 0, 4}, 1.5, 5, .8, 8);
      w.block({a, 5, 4}, .68, .83, .8, 8);
      if (i % 4 == 0) {
        w.block({a, 0, 3}, 2, 9, 2, 8);
        w.block({a, 9, 3}, 2.4, 5, 2.4, 10, white, .04);
      }
      if (i % 3 == 0)
        w.tree({a, 0, -3});
    }
    w.block({6, 0, 3}, 1.65, 4, .46, 11);
    for (float a : {-7.f, 39.f})
      for (int j = -4; j <= 0; j++) {
        w.block({a, 0, j * 4.f}, 2, 4, 2, 8);
        w.block({a, 4, j * 4.f}, 2.4, 3, 2.4, 10, white, .12);
      }
    w.person({4.5, 0, -11.94}, 0x689744, 0, -1);
    w.orb({4.5, 2.27f + .1f * sin(clockTime * 3), -11.94}, .12, .18, .12, gold);
    w.person(p, 0x7393bb, .14 * sin((x + y) * .18), flash * 2 + .01);
    if (stage) {
      Point q{u / 20, 0, -v / 18};
      w.person(q, 0xb42c4a, .17 * sin(clockTime * 8));
      if (stage >= 6)
        w.orb(q + Point{0, 2, 0}, .51, .58, .52, 0x801542);
    }
    if (flash > 0)
      for (int i = 0; i < 16; i++)
        w.orb(p + Point{sin(i * 2.f) * flash * 5, 1 + cos(i * 2.f) * flash * 4,
                        .8},
              .07, .07, .07, gold);
    w.present();
    box(0, 26, 640, 26, ink, 188);
    label("HP " + num(hp) + "   MP " + num(mana) + "   " + names[weapon] +
              "   GOLD " + num(coins) + "   FOE " + num(stage ? enemy : 0),
          320, 33);
    box(124, 294, 392, 31, ink, 200);
    label(speech, 320, 303, 1.5, gold);
  }
};
struct Depths : Run {
  int room = 0, hp = 8, enemy = 2, jumps = 0, dir = 1;
  float x = 35, y = 290, vy = 0, foe = 450, cool = 0, attack = 0;
  bool map = false;
  unsigned cleared = 0, loot[15] = {};
  int shells = 0;
  bool moving = false;
  void enter(int n) {
    room = n;
    enemy = (cleared >> n & 1) ? 0 : n == 14 ? 14 : n == 7 ? 8 : 2 + n % 3;
    foe = 430;
  }
  void tick(Input k) {
    if (k.x)
      map = !map;
    if (map)
      return;
    moving = k.dx != 0;
    if (k.dx)
      dir = k.dx;
    x += k.dx * (room >= 10 ? 4 : 3);
    if (k.a && jumps < (room >= 4 ? 2 : 1)) {
      vy = -8;
      jumps++;
    }
    vy += .32;
    y += vy;
    float floor = 290;
    for (int i = 0; i < 9; i++) {
      int h = 232 - (i % 3) * 32;
      if (!(loot[room] >> i & 1) && hypot(x - (135 + i * 158), y - h) < 37) {
        loot[room] |= 1 << i;
        if (++shells % 5 == 0)
          hp = min(8, hp + 1);
      }
      if (abs(x - (135 + i * 158)) < 54 && y - vy <= h && y >= h)
        floor = h;
    }
    if (y >= floor) {
      y = floor;
      vy = 0;
      jumps = 0;
    }
    attack -= .0167;
    cool -= .0167;
    if (enemy) {
      foe += (x > foe ? 1 : -1) * (.6 + room % 6 * .22);
      if (k.b && attack <= 0) {
        attack = .24;
        if (hypot(x - foe, y - 290) < (room >= 8 ? 155 : 90)) {
          foe = clamp(foe + dir * 45, 30.f, 1570.f);
          if (!--enemy) {
            cleared |= 1 << room;
            hp = min(8, hp + 1);
            if (room == 14)
              result = 1;
          }
        }
      }
      if (enemy && abs(foe - x) < 30 && y > 246 && cool <= 0) {
        cool = 1;
        if (!--hp)
          result = -1;
      }
    }
    if (x > 1580 && !enemy && room < 14) {
      enter(room + 1);
      x = 30;
    }
    if (x < 20 && room) {
      enter(room - 1);
      x = 1570;
    }
    x = clamp(x, 20.f, 1580.f);
  }
  void paint() {
    float cam = clamp(x - 260, 0.f, 960.f);
    SDL_FRect bg{-cam * .25f, -42, 880, 495};
    SDL_RenderTexture(r, jungle, nullptr, &bg);
    if (room >= 5)
      box(0, 0, 640, 360, room < 10 ? 0x133480 : 0x641433, 88);
    for (int i = 0; i < 15; i++)
      sprite(15, i * 100 - cam * .55f, 321, 155, 134);
    for (int i = 0; i < 9; i++) {
      float h = 232 - (i % 3) * 32, u = 135 + i * 158 - cam;
      box(u - 54, h, 108, 16, 0x583421);
      sprite(15, u, h + 16, 114, 34);
    }
    for (int i = 0; i < 25; i++)
      sprite(15, i * 69 - cam, 357, 104, 72);
    auto frame = [](int f, float x, float y, float s, bool flip = false) {
      float w = motion->w / 4.f, h = motion->h / 4.f;
      SDL_FRect src{(f % 4) * w + 2, (f / 4) * h + 2, w - 4, h - 4},
          dst{x - s / 2, y - s, s, s};
      SDL_RenderTextureRotated(r, motion, &src, &dst, 0, nullptr,
                               flip ? SDL_FLIP_HORIZONTAL : SDL_FLIP_NONE);
    };
    int cycle = int(elapsed * 10) % 4;
    for (int i = 0; i < 9; i++)
      if (!(loot[room] >> i & 1))
        frame(12 + cycle, 135 + i * 158 - cam,
              226 - (i % 3) * 32 + 5 * sin(elapsed * 4 + i), 31);
    if (enemy)
      frame(8 + cycle, foe - cam, 290, 70 + enemy * 4, foe > x);
    if (cool <= 0 || int(cool * 12) % 2)
      frame(attack > 0 ? 7
            : vy < 0   ? 5
            : vy > 0   ? 6
            : moving   ? cycle
                       : 0,
            x - cam, y, 70, dir < 0);
    for (int i = 0; i < 20; i++)
      sprite(15, i * 107 - cam * 1.23f, 408, 166, 105);
    box(8, 32, 252, 42, ink, 180);
    frame(12 + cycle, 30, 70, 34);
    label(num(shells) + "    LIFE " + num(hp) + "    " + num(room + 1) + "/15",
          143, 46, 1.65, gold);
    if (map) {
      box(50, 110, 540, 110, ink);
      for (int i = 0; i < 15; i++)
        box(65 + i * 34, 145, 30, 20,
            i == room          ? gold
            : cleared >> i & 1 ? cyan
                               : 0x454550);
      label("05 DOUBLE JUMP    09 REACH    11 SPEED", 320, 187);
    }
  }
};
