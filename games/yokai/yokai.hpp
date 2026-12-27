struct Yokai : Run {
  struct Fighter {
    float x, y = 0, v = 0;
    int id = 0, hp = 100, meter = 0, move = 0, age = 0, hurt = 0;
    bool guard = false, hit = false, walking = false;
    int combo = 0, chainTime = 0, chainDamage = 0, dash = 0, tap = 0,
        dirLast = 0, lastTap = 0, guardStun = 0;
    bool confirmed = false;
    bool cancel(int next) const {
      return confirmed && age >= start() + 2 && combo < 5 &&
             ((move == 1 && (next == 2 || next == 3)) ||
              (move == 2 && (next == 3 || (next == 1 && combo < 4))));
    }
    float width() const {
      static constexpr int widths[] = {23, 29, 17, 21, 24, 26, 19,
                                       34, 28, 31, 24, 19, 20};
      return widths[id];
    }
    int extent() const {
      static constexpr int tip[] = {0, 3, 1, -5};
      return reach() + tip[clamp(age - start(), 0, 3)];
    }
    int start() const {
      static constexpr int weight[] = {0, 2, -1, -1, 0, 2, 0,
                                       1, 1, 1,  -1, 0, -1};
      return (move == 1 ? 5 : move == 2 ? 13 : 10) + weight[id];
    }
    int reach() const {
      static constexpr int bonus[] = {0, 9, 7, -3, 13, 4, 15,
                                      8, 2, 0, -3, 23, -1};
      return (move == 1 ? 61 : move == 2 ? 85 : 105) + bonus[id];
    }
    bool active() {
      return move && !hit && age >= start() && age < start() + 4;
    }
  };
  Fighter a{202}, b{438};
  int level = 0, think = 0, plan = 0, freeze = 0, wait = 0, time = 3600,
      flash = 0;
  float impact = 0, height = 0;
  bool select = true, practice = false, versus = false;
  int broken = 0, stagePick = 0, throwClock = 0;
  bool lastGrab = false, lastGrab2 = false;
  const char *arenas[5] = {"ROTATE", "RAVINE", "SHRINE", "BATHS", "FORGE"};
  int arena() const {
    return stagePick ? stagePick - 1 : (practice || versus ? rival : level) % 4;
  }
  void toss(Fighter &f, Fighter &g) {
    if (f.move || f.guardStun || f.hurt || f.y || g.y || g.hurt)
      return;
    if (abs(f.x - g.x) > (f.id == 5 ? 94 : 71)) {
      f.hurt = 13;
      return;
    }
    float dir = g.x > f.x ? 1 : -1;
    g.x = clamp(f.x - dir * 88, 59.f, 581.f);
    g.v = 8;
    g.guard = false;
    g.move = g.guardStun = g.combo = 0;
    g.hp = max(0, g.hp - (f.id == 5 ? 18 : 12));
    g.hurt = 26;
    f.hurt = 9;
    throwClock = 28;
    freeze = 6;
    fx(45);
  }

  bool boxes = false;
  void interrupt(Fighter &defender, Fighter &foe) {
    if (!defender.hurt || !defender.hp || defender.meter < 25 || foe.combo < 2)
      return;
    defender.meter -= 25;
    defender.hurt = foe.combo = foe.move = buffer = 0;
    foe.hurt = 20;
    foe.x = clamp(foe.x + (foe.x < defender.x ? -50 : 50), 59.f, 581.f);
    broken = 42;
    freeze = 5;
    fx(46);
  }
  int rival = 1, previous = 0;
  int difficulty = 1, buffer = 0, queued = 0;
  const char *tiers[3] = {"EASY", "NORMAL", "HARD"};
  mt19937 rng{739};
  const char *names[13] = {"KASA",   "GIGA ONI", "HONE",   "KAGE",  "AKUMA",
                           "MOKU",   "KUMO",     "MEDAMA", "KAPPA", "TANUKI",
                           "ARASHI", "KUBI",     "MOSS"};
  void round() {
    int id = a.id;
    a = {202};
    a.id = id;
    b = {438};
    b.id = versus ? rival : (id + 1 + level) % 13;
    broken = 0;
    boxes = false;
    buffer = previous = 0;
    time = 3600;
    think = plan = wait = flash = 0;
  }
  void update(Fighter &f, int dir, int attack, bool jump, bool guard) {
    if (f.chainTime && !--f.chainTime)
      f.combo = f.chainDamage = 0;
    if (f.tap)
      --f.tap;
    if (dir && dir != f.dirLast && !f.y && !f.move && !f.hurt && !guard) {
      if (dir == f.lastTap && f.tap) {
        f.dash = dir * 8;
        f.tap = 0;
        fx(44);
      } else {
        f.lastTap = dir;
        f.tap = 12;
      }
    }
    f.dirLast = dir;
    f.y = max(0.f, f.y + (f.v -= .64f));
    if (!f.y)
      f.v = 0;
    f.guard = false;
    f.walking = false;
    if (f.hurt) {
      f.hurt--;
      return;
    }
    if (f.guardStun) {
      f.guard = true;
      --f.guardStun;
      return;
    }
    if (f.dash) {
      int d = f.dash > 0 ? 1 : -1;
      f.x = clamp(f.x + d * 7.f, 59.f, 581.f);
      f.dash -= d;
      if (!attack)
        return;
      f.dash = 0;
    }
    if (f.cancel(attack) && (attack != 3 || f.meter >= 50))
      f.move = 0;
    if (f.move) {
      if (++f.age >= f.start() + (f.move == 1 ? 14 : 24))
        f.move = 0;
      return;
    }
    if (guard && !f.y) {
      f.guard = true;
      return;
    }
    if (jump && !f.y)
      f.v = 12;
    f.walking = dir != 0;
    f.x = clamp(f.x + dir * (2.85f - .13f * (f.id % 3)), 59.f, 581.f);
    if (attack) {
      if (attack == 3) {
        if (f.meter < 50)
          return;
        f.meter -= 50;
      }
      f.move = attack;
      f.age = 0;
      f.hit = f.confirmed = false;
    }
  }
  bool touches(Fighter &f, Fighter &g) {
    if (!f.active())
      return false;
    float reach = f.extent();
    float high = f.y + (f.move == 2 ? 61 : 65);
    float gap = abs(g.x - f.x);
    auto region = [&](float w, float lo, float hi) {
      return gap <= reach + w && gap + w >= 16 && high + 10 >= g.y + lo &&
             high - 10 <= g.y + hi;
    };
    if (g.id == 7)
      return region(34, 24, 102);
    return region(g.width(), 28, 84) || region(g.width() * .85, 84, 116) ||
           region(g.width() * .7, 4, 28);
  }
  void strike(Fighter &f, Fighter &g) {
    f.hit = true;
    freeze = 4;
    flash = 9;
    impact = g.x + (f.x < g.x ? -22 : 22);
    height = 293 - f.y - 65;
    g.x = clamp(g.x + (f.x < g.x ? 1 : -1) * (f.move == 1 ? 10 : 23), 59.f,
                581.f);
    if (g.guard) {
      g.guardStun = f.move == 1 ? 6 : 10;
      g.hp = max(0, g.hp - (f.move == 1 ? 0 : 2));
      fx(46);
      return;
    }
    f.confirmed = true;
    if (f.move == 3) {
      switch (f.id) {
      case 0:
        f.guardStun = 10;
        break;
      case 1:
        g.v = 9;
        break;
      case 2:
        f.meter += 15;
        break;
      case 3:
      case 10:
        f.x = clamp(g.x + (f.x < g.x ? 68 : -68), 59.f, 581.f);
        break;
      case 4:
        g.v = 6;
        break;
      case 5:
        g.x = clamp(g.x + (g.x > f.x ? 58 : -58), 59.f, 581.f);
        break;
      case 7:
        g.meter = max(0, g.meter - 28);
        break;
      case 8:
        f.hp = min(100, f.hp + 6);
        break;
      case 9:
        f.dash = f.x < g.x ? 6 : -6;
        break;
      case 11:
        g.x = clamp(f.x + (g.x > f.x ? 68 : -68), 59.f, 581.f);
        break;
      case 12:
        f.hp = min(100, f.hp + 4);
        g.meter = max(0, g.meter - 12);
        break;
      }
    }
    int damage = f.move == 1 ? 7 : f.move == 2 ? 15 : 23;
    if (f.move == 3 && f.combo >= 2) {
      damage += 7;
      freeze = 10;
      g.v = 6;
      g.x = clamp(g.x + (f.x < g.x ? 43 : -43), 59.f, 581.f);
    }
    f.chainDamage += min(g.hp, max(3, damage - min(10, f.combo * 2)));
    g.hp = max(0, g.hp - max(3, damage - min(10, f.combo * 2)));
    g.combo = g.chainDamage = g.dash = 0;
    f.combo++;
    f.chainTime = 32;
    g.hurt = f.move == 3 && f.id == 6 ? 33 : f.move == 1 ? 17 : 19;
    g.move = 0;
    f.meter = min(100, f.meter + 13);
    g.meter = min(100, g.meter + 9);
    fx(f.move == 1 ? 44 : 45);
  }
  void tick(Input k) {
    if (select) {
      if (k.action) {
        stagePick = (stagePick + 1) % 5;
        fx(44);
      }
      if (k.use) {
        if (versus)
          versus = false;
        else if (practice) {
          practice = false;
          versus = true;
        } else
          practice = true;
      }
      if (versus && k.b)
        rival = (rival + 1) % 13;
      if (k.x)
        difficulty = (difficulty + 1) % 3;
      a.id = (a.id + k.step + 13) % 13;
      if (k.a) {
        select = false;
        round();
      }
      return;
    }
    if (broken)
      broken--;
    if (practice && k.use)
      boxes = !boxes;
    if (k.action)
      interrupt(a, b);
    if (versus && k.p2guard && k.p2attack == 3)
      interrupt(b, a);
    if (k.x || k.b || k.a) {
      queued = k.x ? 3 : k.b ? 2 : 1;
      buffer = 7;
    }
    if (freeze) {
      freeze--;
      return;
    }
    if (flash)
      flash--;
    if (practice && b.hp <= 0) {
      b.hp = 100;
      b.hurt = 0;
      wait = 0;
    }
    if (wait) {
      if (!--wait) {
        if (versus) {
          select = true;
          return;
        }
        if (a.hp <= b.hp)
          result = -1;
        else if (++level == 12) {
          records.champions |= 1 << a.id;
          result = 1;
        } else
          round();
      }
      return;
    }
    float gap = abs(a.x - b.x);
    if (throwClock)
      --throwClock;
    bool grab1 = k.grip && !lastGrab,
         grab2 = versus && k.p2guard && k.p2attack == 1 && !lastGrab2;
    lastGrab = k.grip;
    lastGrab2 = k.p2guard && k.p2attack == 1;
    if (grab1 && grab2) {
      a.hurt = b.hurt = 10;
      fx(46);
    } else if (grab1)
      toss(a, b);
    else if (grab2)
      toss(b, a);
    int attack = 0;
    if (--think <= 0) {
      think = 26 + (1 - difficulty) * 7 - level + int(rng() % 9);
      int roll = rng() % 100;
      plan = gap > 109 ? 1 : roll < 17 + level ? 2 : roll < 32 ? 0 : 1;
      if (!practice && !versus && gap < 67 && roll > 86 && b.hurt == 0)
        toss(b, a);
      else if (gap < 102 && plan == 1)
        attack = b.meter >= 50 ? 3 : gap < 84 && rng() % 2 ? 1 : 2;
    }
    if (!versus && !practice && b.confirmed && b.move &&
        b.age == b.start() + 2 && b.combo < 1 + difficulty + level / 5 &&
        rng() % 100 < 45 + difficulty * 14) {
      attack = b.move == 1 ? 2 : b.meter >= 50 ? 3 : 1;
      plan = 1;
    }
    if (!versus && !practice && b.hurt == 6 && a.combo >= 2 &&
        rng() % 100 < difficulty * 10 + level)
      interrupt(b, a);
    if (practice) {
      a.hp = 100;
      a.meter = 100;
      plan = 0;
      attack = 0;
      time = 3600;
      if (records.setup[7] == 1)
        plan = 2;
      if (records.setup[7] == 2 && gap < 95 && !b.hurt && !b.move &&
          a.chainTime)
        attack = 1;
      if (!a.chainTime && !b.hurt && b.hp < 100) {
        b.hp = 100;
        a.meter = 100;
      }
    }
    if (versus) {
      update(b, k.p2, k.p2attack != previous ? k.p2attack : 0, k.p2jump,
             k.p2guard);
      previous = k.p2attack;
    } else
      update(b, plan == 1 ? (a.x > b.x ? 1 : -1) : 0, attack, false, plan == 2);
    int input = buffer > 0 && !a.hurt && (!a.move || a.cancel(queued)) && !k.aim
                    ? queued
                    : 0;
    if (input)
      buffer = 0;
    else if (buffer > 0)
      --buffer;
    update(a, k.dx, input, k.dy < 0, k.aim);
    if (abs(a.x - b.x) < 56 && abs(a.y - b.y) < 88) {
      float c = clamp((a.x + b.x) / 2, 87.f, 553.f), s = a.x < b.x ? 28 : -28;
      a.x = c - s;
      b.x = c + s;
    }
    bool left = touches(a, b), right = touches(b, a);
    if (left && right) {
      a.move = b.move = 0;
      a.hurt = b.hurt = 8;
      freeze = 5;
      fx(46);
    } else if (left)
      strike(a, b);
    else if (right)
      strike(b, a);
    if (!practice && (!--time || !a.hp || !b.hp))
      wait = 80;
  }
  void sprite(int id, int frame, float x, float y, float size,
              bool flip = false) {
    SDL_FRect src{frame * 256.f, 0, 256, 256},
        dst{x - size / 2, y - size, size, size};
    SDL_RenderTextureRotated(r, roster[id], &src, &dst, 0, nullptr,
                             flip ? SDL_FLIP_HORIZONTAL : SDL_FLIP_NONE);
  }
  void paint() {
    SDL_Texture *stages[] = {ravine, shrine, bath, forge};
    SDL_RenderTexture(r, select ? shrine : stages[arena()], nullptr, nullptr);
    if (select) {
      box(0, 0, 640, 360, ink, 115);
      turbo("TOKI DOKI YOKAI", 320, 38, 3.6, gold);
      sprite(a.id, int(elapsed * 2) % 6, 150, 284, 204);
      for (int i = 0; i < 13; i++) {
        int x = 283 + i % 5 * 63, y = 102 + i / 5 * 63;
        box(x, y, 60, 60, i == a.id ? gold : 0x674345);
        box(x + 2, y + 2, 56, 56, ink);
        sprite(i, 0, x + 30, y + 58, 54);
      }
      label(string("R1  ARENA   ") + arenas[stagePick], 320, 337, 1.4, cyan);
      label(names[a.id], 150, 295, 2.1, gold);
      label(string("X ") + tiers[difficulty] + "    Y " +
                (versus     ? "VERSUS"
                 : practice ? "PRACTICE"
                            : "ARCADE"),
            448, 295, 1.35, gold);
      label(versus ? string("B P2 ") + names[rival] + "   A FIGHT"
                   : "LEFT / RIGHT    A FIGHT",
            448, 314, 1.3);
      if (records.champions & (1 << a.id))
        label("CHAMPION", 150, 316, 1.2, cyan);
      return;
    }
    int scene = arena();
    for (int i = 0; i < 45; i++) {
      float y = fmod(elapsed * (17 + i % 11) + i * 39, 350.f);
      if (scene == 3 || scene == 0)
        y = 350 - y;
      float x =
          fmod(690 + i * 73 + sin(elapsed * 2 + i) * 14 + elapsed * 10, 680.f) -
          20;
      oval(x, y, scene == 1 ? 3 : 1.3f, 1.4f,
           scene == 1   ? 0xffa7cc
           : scene == 2 ? cyan
                        : gold);
    }
    auto draw = [&](Fighter &f, bool second) {
      float x = second ? 365 : 25;
      box(x - 3, 41, 256, 22, gold);
      box(x, 44, 250, 16, 0x411128);
      box(x + (second ? 250 - f.hp * 2.5 : 0), 44, f.hp * 2.5, 16, 0xee3b25);
      box(x, 65, f.meter * 2.5, 5, cyan);
      label(names[f.id], x + 125, 75, 1.5);
      if (f.combo >= 2) {
        turbo(num(f.combo) + " HIT   " + num(f.chainDamage) + " DMG", x + 125,
              104, 1.65, gold);
        label(f.combo >= 5   ? "DEVASTATING"
              : f.combo >= 3 ? "SAVAGE"
                             : "CHAIN",
              x + 125, 124, 1.25, cyan);
      }
      if (f.dash)
        for (int j = 0; j < 6; j++)
          line(f.x, 204 + j * 12, f.x - (f.dash > 0 ? 1 : -1) * (54 + j * 5),
               209 + j * 12, cyan);
      oval(f.x, 294, 52, 8, ink);
      int dir = f.x < (second ? a : b).x ? 1 : -1;
      bool swing = f.move && f.age >= f.start() - 2 && f.age < f.start() + 6;
      int frame = f.hurt || !f.hp     ? 5
                  : swing             ? (f.move == 1 ? 3 : 4)
                  : f.guard || f.move ? 2
                  : f.y               ? 1
                  : f.walking         ? int(elapsed * 11) % 2
                                      : 0;
      sprite(f.id, frame, f.x + (swing ? dir * (f.reach() - 61) * .72f : 0),
             294 - f.y, 140, dir < 0);
      if (f.guard)
        label("GUARD", f.x, 150, 1.4, cyan);
      if (f.move && !swing && f.age < f.start())
        oval(f.x + dir * 34, 223 - f.y, 5, 5, gold);
      if (swing && f.move == 3)
        oval(f.x + dir * 94, 228 - f.y, 14, 14, cyan);
    };
    draw(a, false);
    draw(b, true);
    turbo(num((time + 59) / 60), 320, 39, 2.8, gold);
    label(versus     ? "VERSUS"
          : practice ? "PRACTICE"
                     : "DUEL " + num(level + 1) + " / 12",
          320, 309, 1.45, gold);
    if (throwClock)
      turbo("THROW", 320, 88, 1.8, gold);
    if (broken)
      turbo("CHAIN BREAK", 320, 110, 2, gold);
    if (practice && boxes) {
      for (Fighter *f : {&a, &b}) {
        int dir = f->x < (f == &a ? b : a).x ? 1 : -1;
        auto region = [&](float w, float lo, float hi) {
          box(f->x - w, 293 - f->y - hi, 2 * w, hi - lo, cyan, 86);
        };
        if (f->id == 7)
          region(34, 24, 102);
        else {
          region(f->width(), 28, 84);
          region(f->width() * .85f, 84, 116);
          region(f->width() * .7f, 4, 28);
        }
        if (f->active())
          box(f->x + (dir > 0 ? 16 : -f->extent()),
              293 - f->y - (f->move == 2 ? 61 : 65) - 10, f->extent() - 16, 20,
              0xff4422, 160);
      }
      label("FRAME " + num(a.age) + "    STUN " + num(b.hurt), 320, 130, 1.3,
            gold);
    }
    if (flash)
      for (int i = 0; i < 16; i++)
        line(impact, height, impact + 4 * flash * cos(i * 2.4),
             height + 4 * flash * sin(i * 2.4), i % 2 ? gold : white);
    if (wait)
      turbo(versus ? (a.hp == b.hp  ? "DRAW"
                      : a.hp > b.hp ? "P1 WINS"
                                    : "P2 WINS")
            : time ? "K.O."
                   : "TIME",
            320, 120, 5, gold);
  }
};
