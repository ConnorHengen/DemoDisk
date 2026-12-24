#pragma once
#include "render.hpp"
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
  string suits[6] = {"SUN", "MOON", "STAR", "TOWER", "FOOL", "WORLD"};
  string foes[9] = {"WISP",   "SEER",  "KNIGHT", "ECLIPSE",      "HOUND",
                    "MIRROR", "WIDOW", "ABYSS",  "THE LAST KING"};
  Arcana() {
    for (int i = 0; i < 12; i++)
      deck.push_back(i * 3 + i % 3);
    draw();
  }
  void draw() {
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
      foe -= v + (s == 0 ? v : 0) + (oracle == 1 ? 2 : 0) + (s == 3 ? 5 : 0) +
             (s == 5 ? shield / 2 : 0);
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
    art(0, 0, 0, 640, 360);
    box(0, 0, 640, 360, 0x230821, 155);
    label(reward ? "CHOOSE A RELIC CARD"
                 : foes[min(stage, 8)] + "  /  " + num(foe),
          320, 46, 2.6, gold);
    label("LIFE " + num(hp) + "    WARD " + num(shield) + "    POWER " +
              num(mana) + "    INCOMING " + num(intent()),
          320, 97);
    string effects[] = {"DOUBLE",        "WARD",   "HEAL 1/2",
                        "+5  COST 2 HP", "REFUND", "+WARD / 2"};
    for (int i = 0; i < int(hand.size()); i++) {
      int x = 320 + (i - (hand.size() - 1) * .5) * 116,
          y = i == pick ? 138 : 158, c = hand[i];
      box(x - 52, y, 104, 135, i == pick ? gold : 0xa28a79);
      box(x - 50, y + 2, 100, 131, 0x321336);
      label(suits[c / 6], x, y + 14, 1.7, gold);
      oval(x, y + 62, 25, 25, 0x713453);
      label(num(3 + c % 6), x, y + 51, 3);
      label(effects[c / 6], x, y + 105, 1.25);
    }
    label("GATE " + num(stage + 1) + " / 9     ORACLE " + num(oracle) +
              "     DECK " + num(deck.size()),
          320, 310, 1.4, gold);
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
    sky(0x0e1624, 0x657882, 180);
    sky(0x445260, ink, 180, 180);
    for (int j = 0; j < 640; j += 2) {
      float ray = a + (j - 320) * .0019, d = .02;
      while (map[int(y + d * sin(ray))][int(x + d * cos(ray))] != '#')
        d += .035;
      float h = min(180.f, 142 / (d * cos(ray - a))), u = x + d * cos(ray),
            v = y + d * sin(ray);
      float seam = min(abs(u - round(u)), abs(v - round(v))) < .006 ? .24 : 1;
      Color c = mix(ink, 0xb4cede, seam * (lamp ? 1 : .24) / (1 + d * .38));
      box(j, 180 - h, 2, h * 2, c);
      box(j, 180 - h * .37, 2, h * .14, mix(c, 0x65242b, .6));
      box(j, 180 + h * .84, 2, h * .12, ink);
    }
    int p = min(4, phase);
    for (int i = 0; i < 11; i++)
      for (int j = 0; j < 13; j++)
        box(15 + j * 7, 46 + i * 7, 7, 7, map[i][j] == '#' ? ink : 0x435065);
    box(15 + tx[p] * 7, 46 + ty[p] * 7, 7, 7, gold);
    line(15 + x * 7, 46 + y * 7, 15 + x * 7 + 9 * cos(a),
         46 + y * 7 + 9 * sin(a), cyan);
    box(0, 255, 640, 77, ink, 220);
    label(log[p], 320, 266, 1.6, cyan);
    label(clues[p] + "     X  DIAL " + num(dial), 320, 297, 1.6, gold);
  }
};
SDL_Texture *sprites, *horizons;
void sprite(int i, float x, float y, float w, float h) {
  SDL_FRect src{float(314 * (i % 4) + 7), float(313 * (i / 4) + 8), 299, 295},
      dst{x - w / 2, y - h, w, h};
  SDL_RenderTexture(r, sprites, &src, &dst);
}
struct Course : Run {
  bool city = false, mounted = false, freeRide = false;
  int model = 0, level = 0, route = 0, gate = 1, hits = 0;
  float speed = 0, dist = 0, lane = 0, energy = 100, time = 0;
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
      dist = clamp(dist - k.dy * .05f, 0.f, 45.f);
      speed = 0;
      return;
    }
    time += 1.f / 60;
    float limit =
        city ? 39 + model * 2 + level * 2 : 19 + level + (energy > 0 ? 7 : 0);
    speed = clamp(speed + (-k.dy * (city ? .55f : .28f) - .09f), 0.f, limit);
    energy = clamp(energy + (speed > 22 ? -.11f : .18f), 0.f, 100.f);
    lane = clamp(lane + k.dx * (.03f - model * .002f), -1.5f, 1.5f);
    if (abs(lane) > 1)
      speed *= .94;
    dist += speed / 60;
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
      dist = time = 0;
      hits = 0;
      mounted = false;
      energy = 100;
    }
  }
  void paint() {
    SDL_FRect src{0, city ? horizons->h * .51f : 0.f, float(horizons->w),
                  horizons->h * .49f},
        dest{0, 0, 640, 151};
    SDL_RenderTexture(r, horizons, &src, &dest);
    for (int j = 1; j <= 210; j++) {
      float z = 1600.f / j, s = dist + z,
            mid = 320 + (curve(s) - curve(dist)) * j * .85 - lane * j,
            w = j * 1.35;
      bool stripe = int(s / 5) % 2;
      box(0, 149 + j, 640, 1,
          city ? (stripe ? 0x163354 : 0x193a60)
               : (stripe ? 0x779543 : 0x809e43));
      box(mid - w - 6, 149 + j, w * 2 + 12, 1, stripe ? white : 0xd85036);
      box(mid - w, 149 + j, w * 2, 1, city ? 0x394055 : 0xbf965d);
      if (city && stripe)
        box(mid - 2, 149 + j, 4, 1, white);
    }
    for (int i = 12; i >= gate; i--) {
      float z = i * 90 - dist;
      if (z < 6)
        continue;
      float j = 1600 / z,
            mid = 320 + (curve(i * 90) * 1.85 - curve(dist) * .85 - lane) * j;
      for (int side : {-1, 1})
        box(mid + side * j * .52, 150 + j * .2, 3 + j * .04, j * .8, cyan);
      box(mid - j * .52, 150 + j * .2, 1.04 * j, 3, gold);
    }
    if (city)
      for (int i = 0; i < 3; i++) {
        float z = time * (30 + i * 3 + route) + 12 - dist;
        if (z > 6 && z < 200) {
          float j = 1600 / z;
          sprite((i + 1) % 4, 320 + (i - 1 - lane) * j, 150 + j, j * .65,
                 j * .5);
        }
      }
    sprite(mounted ? (city ? model : model + 4) : 7, 320,
           320 + (!city ? sin(dist * 1.4) * 3 : 0), city && mounted ? 120 : 64,
           city && mounted ? 88 : 106);
    box(0, 25, 640, 46, ink, 200);
    label((freeRide ? "FREE" : ("COURSE " + num(route + 1))) + "   GATES " +
              num(hits) + "/8    " + num(speed * 3.6) + " KM/H    " +
              num(time) + " SEC",
          320, 32);
    label(!mounted ? "START AREA  /  A TO RIDE"
          : city ? "BEAT " + num(34 - route * 2) + " SEC    TUNE " + num(level)
                 : "TRUST " + num(level) + "    STAMINA " + num(energy),
          320, 51, 1.4, gold);
  }
};
struct Quest : Run {
  float x = 145, y = 205, u = 495, v = 185, cool = 0, flash = 0;
  int hp = 100, mana = 6, weapon = 0, stage = 0, enemy = 24, coins = 0;
  string names[3] = {"RAPIER", "AXE", "STAFF"};
  string speech = "SPEAK TO THE GARDENER";
  void tick(Input k) {
    x = clamp(x + 2 * k.dx, 25.f, 615.f);
    y = clamp(y + 2 * k.dy, 155.f, 310.f);
    cool -= .0167;
    flash -= .0167;
    if (k.x)
      weapon = (weapon + 1) % 3;
    if (k.a && hypot(x - 90, y - 215) < 65) {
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
    art(3, 0, 0, 640, 360);
    box(0, 115, 640, 215, 0x18211f, 185);
    for (int i = 0; i < 12; i++)
      sprite(15, i * 57, 147, 74, 50);
    sprite(11, 90, 215, 65, 79);
    if (stage) {
      sprite(stage >= 6 ? 10 : 9, u, v, stage >= 6 ? 118 : 68,
             stage >= 6 ? 122 : 73);
      label(num(enemy), u, v - 95, 1.4, gold);
    }
    if (flash > 0)
      oval(x, y - 32, 48, 40, 0xcca655);
    sprite(8, x, y, 62, 79);
    box(0, 26, 640, 26, ink, 200);
    label("HP " + num(hp) + "   MP " + num(mana) + "   " + names[weapon] +
              "   GOLD " + num(coins) + "   SEAL " + num(stage),
          320, 33);
    label(speech, 320, 314, 1.5, gold);
  }
};
struct Depths : Run {
  int room = 0, hp = 8, enemy = 2, jumps = 0, dir = 1;
  float x = 35, y = 290, vy = 0, foe = 450, cool = 0, attack = 0;
  bool map = false;
  unsigned cleared = 0;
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
    for (int i = 0; i < 3; i++) {
      int h = 232 - i * 32;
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
          foe = clamp(foe + dir * 45, 30.f, 610.f);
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
    if (x > 620 && !enemy && room < 14) {
      enter(room + 1);
      x = 30;
    }
    if (x < 20 && room) {
      enter(room - 1);
      x = 610;
    }
    x = clamp(x, 20.f, 620.f);
  }
  void paint() {
    art(4, 0, 0, 640, 360);
    box(0, 0, 640, 360,
        room < 5    ? 0x063b2b
        : room < 10 ? 0x002656
                    : 0x490924,
        148);
    for (int i = 0; i < 3; i++) {
      int h = 232 - i * 32;
      box(81 + i * 158, h, 108, 12, 0x4d3826);
      box(81 + i * 158, h, 108, 3, 0xadd54b);
    }
    for (int i = 0; i < 11; i++)
      sprite(15, i * 64, 353, 85, 70);
    if (enemy)
      sprite(room == 7 || room == 14 ? 14 : 13, foe, 290, 70 + enemy * 4,
             65 + enemy * 4);
    if (attack > 0)
      line(x, 260, x + dir * (room >= 8 ? 155 : 90), 251, gold);
    if (cool <= 0 || int(cool * 12) % 2)
      sprite(12, x, y, 58, 62);
    label("LIFE " + num(hp) + "    ROOM " + num(room + 1) + "    " +
              (enemy ? "CLEAR THE NEST" : "EXIT RIGHT"),
          320, 44, 1.8);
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
