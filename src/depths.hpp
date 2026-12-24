#pragma once
SDL_Texture *wild, *regions;
void pickupSound();
struct Depths : Run {
  int room = 0, hp = 8, jumps = 0, dir = 1, shells = 0, standing = -1;
  float x = 35, y = 290, vy = 0, cool = 0, attack = 0, death = 0;
  unsigned cleared = 0, loot[15] = {};
  bool moving = false, map = false;
  struct Bug {
    int type, hp;
    float x, y, origin, phase;
  };
  vector<Bug> bugs;
  float cracks[9] = {};
  Depths() { enter(0); }
  void enter(int n) {
    room = n;
    standing = -1;
    bugs.clear();
    fill_n(cracks, 9, 0);
    if (cleared >> n & 1)
      return;
    for (int i = 0; i < 4; i++) {
      float a = 335 + 350 * i;
      int t = (i + n) % 3;
      bugs.push_back({t, (i == 3 && (n == 7 || n == 14)) ? 5 : 1, a,
                      t == 1 ? 206.f : 290.f, a, i * .56f});
    }
  }
  int kind(int i) { return (i + room) % 4; }
  float px(int i, float t) {
    return 135 + i * 158 + (kind(i) == 1 ? 42 * sin(t * 2 + i) : 0);
  }
  float py(int i) { return 232 - i % 3 * 32; }
  float reach() {
    return (room >= 8 ? 170 : 118) * sin(3.14159f * attack / .32f);
  }
  void tick(Input k) {
    if (death > 0) {
      death += 1.f / 60;
      if (death >= 1.1)
        result = -1;
      return;
    }
    if (k.x)
      map = !map;
    if (map)
      return;
    moving = k.dx != 0;
    if (moving)
      dir = k.dx;
    if (standing >= 0)
      x += px(standing, elapsed) - px(standing, elapsed - 1.f / 60);
    x += k.dx * (room >= 10 ? 4 : 3);
    if (k.a && jumps < (room >= 4 ? 2 : 1)) {
      vy = -8;
      jumps++;
    }
    float old = y;
    vy += .32;
    y += vy;
    standing = -1;
    bool pit = room > 0 && ((x > 486 && x < 570) || (x > 1102 && x < 1186));
    if (y >= 290 && !pit && old <= 290) {
      y = 290;
      vy = 0;
      jumps = 0;
    }
    if (y > 385) {
      if (--hp <= 0) {
        death = .001;
        y = 290;
        return;
      }
      x = x > 1000 ? 1040 : 440;
      y = 290;
      vy = 0;
      cool = 1;
      jumps = 0;
    }
    for (int i = 0; i < 9; i++) {
      float h = py(i), dx = x - px(i, elapsed);
      if (!(loot[room] >> i & 1) && hypot(dx, y - h) < 36) {
        loot[room] |= 1 << i;
        pickupSound();
        if (++shells % 5 == 0)
          hp = min(8, hp + 1);
      }
      if (cracks[i] > 0) {
        cracks[i] += .01667;
        if (cracks[i] > 3)
          cracks[i] = 0;
      }
      if (cracks[i] > .52 || abs(dx) > 53 || old > h || y < h)
        continue;
      y = h;
      vy = 0;
      standing = i;
      jumps = 0;
      if (kind(i) == 2) {
        vy = -11;
        standing = -1;
      }
      if (kind(i) == 3 && cracks[i] == 0)
        cracks[i] = .01;
    }
    cool -= .01667f;
    attack = max(0.f, attack - 1.f / 60);
    if (k.b && attack == 0)
      attack = .32;
    bool alive = false;
    for (auto &b : bugs)
      if (b.hp) {
        float side = x > b.x ? 1 : -1;
        b.phase = fmod(b.phase + .01667f, 2.6f);
        float top = b.y - (b.hp > 1 ? 80 : 49);
        bool stomp = vy > 0 && old <= top + 4 && y >= top && abs(x - b.x) < 32;
        float dx = (b.x - x) * dir;
        if (stomp || (attack > 0 && dx >= -8 && dx < reach() + 23 &&
                      abs(y - b.y) < 45)) {
          if (stomp) {
            vy = -8.6;
            y = top;
            jumps = 0;
          } else
            attack = 0;
          if (--b.hp == 0)
            continue;
          b.x += dir * 40;
          cool = .35;
        }
        alive = true;
        if (b.phase < 1.6)
          b.x += clamp(b.origin - b.x, -.65f, .65f);
        if (b.phase > 2.05)
          b.x += side * (b.type == 0 ? 4.4f : b.type == 1 ? 3.3f : 2.f);
        b.x = clamp(b.x, 35.f, 1565.f);
        if (b.type == 1)
          b.y = 201 + 12 * sin(elapsed * 4) +
                76 * max(0.f, 1 - abs(b.phase - 2.33f) * 3.5f);
        if (cool <= 0 &&
            abs(x - b.x) < (b.type == 2 && b.phase > 2 ? 55 : 28) &&
            abs(y - b.y) < 44) {
          hp--;
          cool = 1;
          x -= side * 24;
          if (!hp) {
            death = .001f;
            return;
          }
        }
      }
    if (!alive) {
      cleared |= 1 << room;
      if (room == 14) {
        result = 1;
        return;
      }
    }
    if (x > 1580 && !alive) {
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
    if (room < 5)
      SDL_RenderTexture(r, jungle, nullptr, &bg);
    else {
      SDL_FRect src{0, room < 10 ? 0.f : regions->h * .51f, float(regions->w),
                    regions->h * .49f};
      SDL_FRect wide{-cam * .61f, -18, 1250, 390};
      SDL_RenderTexture(r, regions, &src, &wide);
    }
    for (int i = 0; i < 15; i++)
      sprite(15, i * 100 - cam * .55f, 321, 155, 134);
    auto frame = [](SDL_Texture *tex, int f, float x, float y, float size,
                    bool flip = false, float width = 0) {
      float w = tex->w / 4.f, h = tex->h / 4.f;
      if (!width)
        width = size;
      SDL_FRect src{(f % 4) * w + 2, (f / 4) * h + 2, w - 4, h - 4},
          dst{x - width / 2, y - size, width, size};
      SDL_RenderTextureRotated(r, tex, &src, &dst, 0, nullptr,
                               flip ? SDL_FLIP_HORIZONTAL : SDL_FLIP_NONE);
    };
    int cycle = int(elapsed * 10) % 4;
    for (int i = 0; i < 20; i++) {
      if (room && (i == 6 || i == 13))
        continue;
      frame(wild, 12, i * 88 - cam, 379, 101, false, 104);
    }
    for (int i = 0; i < 9; i++) {
      float u = px(i, elapsed) - cam, h = py(i);
      if (cracks[i] < .52)
        frame(wild, 12 + kind(i),
              u + (cracks[i] > 0 ? sin(elapsed * 63) * 3 : 0), h + 47, 53,
              false, 113);
      if (!(loot[room] >> i & 1))
        frame(motion, 12 + cycle, u, h - 7 + 5 * sin(elapsed * 4 + i), 31);
    }
    for (auto b : bugs)
      if (b.hp) {
        bool flip = b.x > x;
        frame(b.type ? wild : motion,
              b.type ? 8 + (b.type - 1) * 2 +
                           (b.type == 2 ? int(b.phase > 2) : cycle % 2)
                     : 8 + cycle,
              b.x - cam, b.y, b.hp > 1 ? 98 : 63, flip);
        if (b.phase > 1.6 && b.phase < 2.05)
          label("!", b.x - cam, b.y - 79, 2, gold);
      }
    float u = x - cam;
    if (death > 0)
      frame(wild, 4 + min(3, int(death * 4)), u,
            y - 30 * sin(min(1.f, death) * 3.14f), 74, dir < 0);
    else if (cool <= 0 || int(cool * 12) % 2) {
      if (attack > 0) {
        float end = u + dir * (20 + reach());
        for (int j = 0; j < 7; j++)
          line(u + dir * 15, y - 42 + j, end, y - 42 + j,
               j < 2 ? 0xffc6bb : 0xdd384e);
        oval(end, y - 39, 7, 5, 0xfa6b73);
        frame(wild, 3, u, y, 74, dir < 0);
      } else if (!moving && vy == 0)
        frame(wild, fmod(elapsed, 2.4f) < .17f ? 1 : 0, u, y,
              72 + 2 * sin(elapsed * 4), dir < 0);
      else
        frame(motion, vy < 0 ? 5 : vy > 0 ? 6 : cycle, u, y, 70, dir < 0);
    }
    for (int i = 0; i < 20; i++)
      sprite(15, i * 107 - cam * 1.23f, 408, 166, 105);
    box(8, 32, 252, 42, ink, 180);
    frame(motion, 12 + cycle, 30, 70, 34);
    label(num(shells) + "    LIFE " + num(hp) + "    " + num(room + 1) + "/15",
          143, 46, 1.65, gold);
    if (x > 1350)
      label(cleared >> room & 1 ? "EXIT RIGHT" : "CLEAR THE NEST", 490, 57, 1.5,
            gold);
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
