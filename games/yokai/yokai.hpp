struct Yokai : Run {
  struct Fighter {
    float x, y = 0, v = 0;
    int id = 0, hp = 100, meter = 0, move = 0, age = 0, hurt = 0;
    bool guard = false, hit = false, walking = false;
    int combo = 0, chainTime = 0;
    int start() { return move == 1 ? 5 : move == 2 ? 13 : 10; }
    int reach() { return (move == 1 ? 61 : move == 2 ? 85 : 105) + id % 3 * 4; }
    bool active() {
      return move && !hit && age >= start() && age < start() + 4;
    }
  };
  Fighter a{202}, b{438};
  int level = 0, think = 0, plan = 0, freeze = 0, wait = 0, time = 3600,
      flash = 0;
  float impact = 0, height = 0;
  bool select = true, practice = false, versus = false;
  int broken = 0;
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
      f.combo = 0;
    f.y = max(0.f, f.y + (f.v -= .64f));
    if (!f.y)
      f.v = 0;
    f.guard = false;
    f.walking = false;
    if (f.hurt) {
      f.hurt--;
      return;
    }
    if (f.move == 1 && f.hit && f.age >= f.start() + 3 && attack >= 2)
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
      f.hit = false;
    }
  }
  bool touches(Fighter &f, Fighter &g) {
    if (!f.active())
      return false;
    static const int widths[] = {23, 29, 17, 21, 24, 26, 19,
                                 34, 28, 31, 24, 19, 20};
    static const int extension[] = {0, 3, 1, -5};
    float reach = f.reach() + extension[f.age - f.start()];
    float high = f.y + (f.move == 2 ? 61 : 65);
    float gap = abs(g.x - f.x);
    auto region = [&](float w, float lo, float hi) {
      return gap <= reach + w && gap + w >= 16 && high + 10 >= g.y + lo &&
             high - 10 <= g.y + hi;
    };
    if (g.id == 7)
      return region(34, 24, 102);
    return region(widths[g.id], 28, 84) ||
           region(widths[g.id] * .85, 84, 116) ||
           region(widths[g.id] * .7, 4, 28);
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
      g.hp = max(0, g.hp - (f.move == 1 ? 0 : 2));
      fx(46);
      return;
    }
    int damage = f.move == 1 ? 7 : f.move == 2 ? 15 : 23;
    g.hp = max(0, g.hp - max(3, damage - min(10, f.combo * 2)));
    g.combo = 0;
    f.combo++;
    f.chainTime = 32;
    g.hurt = f.move == 1 ? 12 : 19;
    g.move = 0;
    f.meter = min(100, f.meter + 13);
    g.meter = min(100, g.meter + 9);
    fx(f.move == 1 ? 44 : 45);
  }
  void tick(Input k) {
    if (select) {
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
    int attack = 0;
    if (--think <= 0) {
      think = 26 + (1 - difficulty) * 7 - level + int(rng() % 9);
      int roll = rng() % 100;
      plan = gap > 109 ? 1 : roll < 17 + level ? 2 : roll < 32 ? 0 : 1;
      if (gap < 102 && plan == 1)
        attack = b.meter >= 50 ? 3 : gap < 84 && rng() % 2 ? 1 : 2;
    }
    if (practice) {
      plan = 0;
      attack = 0;
      time = 3600;
      if (!b.hurt && b.hp < 100) {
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
    int input = buffer > 0 && !a.hurt &&
                        (!a.move || (a.move == 1 && a.hit &&
                                     a.age >= a.start() + 3 && queued >= 2)) &&
                        !k.aim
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
    if (!--time || !a.hp || !b.hp)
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
    SDL_RenderTexture(
        r, select ? shrine : stages[(practice || versus ? rival : level) % 4],
        nullptr, nullptr);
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
    auto draw = [&](Fighter &f, bool second) {
      float x = second ? 365 : 25;
      box(x - 3, 41, 256, 22, gold);
      box(x, 44, 250, 16, 0x411128);
      box(x + (second ? 250 - f.hp * 2.5 : 0), 44, f.hp * 2.5, 16, 0xee3b25);
      box(x, 65, f.meter * 2.5, 5, cyan);
      label(names[f.id], x + 125, 75, 1.5);
      if (f.combo >= 2)
        turbo(num(f.combo) + " HIT", x + 125, 104, 2, gold);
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
    if (broken)
      turbo("CHAIN BREAK", 320, 110, 2, gold);
    if (practice && boxes) {
      for (Fighter *f : {&a, &b}) {
        int dir = f->x < (f == &a ? b : a).x ? 1 : -1;
        box(f->x - 20, 178 - f->y, 40, 112, cyan, 65);
        if (f->active())
          box(f->x + (dir > 0 ? 0 : -f->reach()), 219 - f->y, f->reach(), 20,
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
