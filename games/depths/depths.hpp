#pragma once
SDL_Texture *techno, *puffer, *structures, *island, *treasure, *beasts, *stride;
SDL_Texture *wild, *regions;
void pickupSound();
struct Depths : Run {
  int graceTicks = 0, bufferTicks = 0;
  bool rising = false;
  float pulseX = 0, pulseV = 0, pulseTime = 0, trial = 0;
  int cogs = 0;
  float cogX(int i) const { return routes[room].ledges[5 + i * 10]; }
  float cogY(int i) const { return py(5 + i * 10) - 72; }

  int room = 0, hp = 8, jumps = 0, dir = 1, shells = 0, standing = -1;
  float x = 35, y = 290, vy = 0, cool = 0, attack = 0, death = 0;
  static constexpr int count = 32;
  unsigned loot = 0;
  bool moving = false, map = true, shield = false;
  float wings = 0, checkpoint = 35, landed = 0;
  int selected = unlocked;
  string names[3] = {"CANOPY RUN", "ECHO CAVERN", "SUNFALL RUINS"};
  float end() const { return 5280 + room * 528; }
#include "trails.hpp"
  int item(int i) const { return i % 7 == 3; }
  float trapY(int i) const {
    return 170 + 104 * sin(elapsed * (2.7f + room * .4f) + i);
  }
  void hurt() {
    if (cool > 0 || death > 0)
      return;
    fx(3);
    cool = 1.35;
    if (shield)
      shield = false;
    else if (--hp == 0)
      death = .001f;
  }
  struct Bug {
    int type, hp;
    float x, y, origin, phase;
    bool large = false;
    float stun = 0, open = 0, drift = 0, sink = 0;
    int fishFrame() const {
      if (!hp)
        return 12 + min(3, int((.48f - sink) * 9));
      if (phase < .8f)
        return int(phase * 8) % 4;
      if (phase < 1.3f)
        return 4 + int((phase - .8f) * 6);
      if (phase < 1.95f)
        return phase < 1.6f ? 7 : 8;
      return min(11, 9 + int((phase - 1.95f) * 5));
    }
    bool spikes() const {
      return type == 7 && fishFrame() >= 5 && fishFrame() <= 9;
    }
    bool armored() const { return (type == 4 || type == 6) && open <= 0; }
  };
  vector<Bug> bugs;
  float punch = 0, spark = 0, smash = 0, bonus = 0, prize = 0;
  int collected = 0;
  int vault = 0;
  float doors[3]{};
  float entrance(int n) const {
    float u = 1180 + 1320 * ((room + n) % 3);
    return gap(round(u / 88)) ? u + 100 : u;
  }
  float secret() const { return entrance(vault); }
  float coinY(int i) const {
    if (vault == 1)
      return 255 - 22 * min(i, 8 - i);
    if (vault == 2)
      return i % 2 ? 154 : 246;
    return i % 3 == 1 ? 185 : 260;
  }
  void bonusTick(Input k) {
    bonus -= 1.f / 60;
    x = clamp(x + 3.7f * k.dx, 25.f, 615.f);
    if (k.dx)
      dir = k.dx;
    if (k.a && jumps < 2) {
      vy = abs(velocity) > 4 ? -8.9f : -8;
      jumps++;
      fx(0);
    }
    y += vy += .32f;
    if (y >= 290) {
      y = 290;
      vy = 0;
      jumps = 0;
    }
    for (int i = 0; i < 9; i++)
      if (!(collected >> i & 1) &&
          hypot(x - (65 + i * 64), y - 30 - coinY(i)) < 33) {
        collected |= 1 << i;
        pickupSound();
      }
    if (collected == 511 || bonus <= 0) {
      if (collected == 511) {
        hp = 8;
        wings = 15;
        prize = 2;
        records.vaults |= 1 << (room + 3 * vault);
        save();
        fx(4);
      }
      bonus = 0;
      if (collected != 511)
        doors[vault] = .6f;
      x = secret();
      y = ground(x);
      vy = 0;
      jumps = 0;
      cool = 1;
    }
  }
  float cracks[count] = {};
  void enter(int n) {
    room = selected = n;
    pulseTime = trial = 0;
    cogs = 0;
    velocity = 0;
    roll = 0;
    standing = -1;
    bugs.clear();
    graceTicks = bufferTicks = 0;
    rising = false;
    pull = 0;
    vault = 0;
    fill_n(doors, 3, 0);
    punch = spark = smash = bonus = prize = 0;
    map = false;
    x = checkpoint = 35;
    y = 290;
    vy = cool = attack = death = wings = landed = 0;
    loot = 0;
    hp = 8;
    shield = false;
    jumps = shells = 0;
    fill_n(cracks, count, 0);
    for (int i = 0; i < 13 + room; i++) {
      float a = routes[room].patrol[i];
      if (gap(round(a / 88)))
        a += 105;
      for (int door = 0; door < 3; door++)
        if (abs(a - entrance(door)) < 92)
          a = entrance(door) + 128;
      int t = room == 0 ? i % 3 : room == 1 ? 3 + i % 2 : 5 + i % 2;
      bugs.push_back({t, i == 12 + room ? 3 : 1, a,
                      (t == 1 || t == 3) ? 206.f : 290.f, a, i * .37f,
                      i == 12 + room});
    }
    for (int i = 0; i < 4; i++) {
      float u = routes[room].fish[i];
      bugs.push_back({7, 1, u, 232, u, 0});
    }
  }
  int kind(int i) const { return routes[room].types[i] - '0'; }
  float px(int i, float t) const {
    return routes[room].ledges[i] + (kind(i) == 1 ? 42 * sin(t * 2 + i) : 0);
  }
  float py(int i) const { return 232 - 32 * (routes[room].heights[i] - '0'); }
  static constexpr float mouth = 16, tongueHeight = 45;
  float hookX = -1, hookY = 0;
  int pull = 0;
  void grapple() {
    float best = 200;
    for (int i = 0; i < count; i++) {
      float u = px(i, elapsed), h = py(i);
      float dist = hypot(x - u, y - h);
      if (cracks[i] < .52f && (u - x) * dir > 20 && dist < best && h < y - 15) {
        best = dist;
        hookX = u;
        hookY = h;
        pull = 13;
      }
    }
    if (pull) {
      fx(1);
      attack = 0;
      standing = -1;
    }
  }
  float reach() {
    return (room >= 2 ? 170 : 118) * sin(3.14159f * attack / .32f);
  }
  void tick(Input k) {
    if (map) {
      selected = clamp(selected + k.step, 0, unlocked);
      if (k.a)
        enter(selected);
      return;
    }
    if (death > 0) {
      death += 1.f / 60;
      if (death >= 1.1) {
        x = checkpoint;
        y = 290;
        vy = death = attack = 0;
        standing = -1;
        jumps = 0;
        hp = 8;
        cool = 1.6;
        shield = false;
        wings = 0;
      }
      return;
    }
    trial += 1.f / 60;
    if (k.x && k.dy > 0) {
      map = true;
      return;
    }
    if (bonus > 0) {
      bonusTick(k);
      return;
    }
    for (auto &b : bugs)
      if (b.sink > 0) {
        b.sink = max(0.f, b.sink - .01667f);
        b.y += 1;
      }
    punch = max(0.f, punch - .01667f);
    spark = max(0.f, spark - .01667f);
    prize = max(0.f, prize - .01667f);
    if (roll)
      --roll;
    if (k.x && k.dx && !jumps && !roll && !punch) {
      roll = 19;
      dir = k.dx;
      fx(13);
    }
    if ((k.action || (k.x && !roll)) && punch <= 0) {
      punch = .3f;
      attack = 0;
      fx(13);
    }
    for (int i = 0; i < 3; i++) {
      if (doors[i] > 0 && doors[i] < .6f)
        doors[i] += .01667f;
      if (abs(entrance(i) - x) < 120)
        vault = i;
    }
    smash = doors[vault];
    if (!smash && punch > .14f && abs(secret() - x - dir * 34) < 56 &&
        y > 215) {
      doors[vault] = smash = .001f;
      fx(5);
    }
    if (smash > .5f && smash < 100 && abs(secret() - x) < 48 && y > 245 &&
        k.use) {
      doors[vault] = smash = 100;
      bonus = 12 - vault * 2;
      collected = 0;
      x = 34;
      y = 290;
      standing = -1;
      vy = 0;
      jumps = 0;
      fx(12);
      return;
    }
    wings = max(0.f, wings - 1.f / 60);
    landed = max(0.f, landed - .01667f);
    moving = k.dx != 0;
    if (moving)
      dir = k.dx;
    if (standing >= 0)
      x += px(standing, elapsed) - px(standing, elapsed - 1.f / 60);
    if (k.b && k.dy < 0 && !pull && !punch)
      grapple();
    if (pull) {
      x += (hookX - x) / pull;
      y += (hookY - 14 - y) / pull;
      vy = 0;
      standing = -1;
      jumps = 1;
      if (!--pull) {
        vy = -4.6;
        fx(21);
      }
      return;
    }
    float prev = ground(x);
    float axis = k.lx ? k.lx : k.dx;
    if (records.setup[4] == 1)
      k.squareHeld = true;
    else if (records.setup[4] == 2 && !k.squareHeld)
      axis *= .73f;
    float desired = axis * (wings > 0 ? 5.4f : k.squareHeld ? 4.75f : 3.3f);
    if (roll)
      velocity = dir * 5.7f;
    else {
      float response = jumps ? .27f : axis ? .65f : 1.15f;
      velocity += clamp(desired - velocity, -response, response);
    }
    x += velocity;
    if (k.a)
      bufferTicks = 8;
    else
      bufferTicks = max(0, bufferTicks - 1);
    if (!jumps && vy == 0)
      graceTicks = 6;
    else if (graceTicks)
      graceTicks--;
    else if (!jumps && vy > 0)
      jumps = 1;
    if (rising && !k.jumpHeld && vy < -4)
      vy = -4;
    if (vy >= 0)
      rising = false;
    if (bufferTicks && jumps < (wings > 0 ? 3 : 2)) {
      vy = abs(velocity) > 4 ? -8.9f : -8;
      rising = k.jumpHeld;
      bufferTicks = graceTicks = 0;
      fx(jumps ? 21 : 0);
      jumps++;
    }
    float old = y;
    vy += .32;
    y += vy;
    standing = -1;
    bool pit = gap(round(x / 88));
    for (int j = 0; j < 4; j++) {
      float u = 440 + 1320 * j + room * 35, h = 155 + 20 * (j % 2);
      if (abs(x - u) < 127 && old <= h && y >= h && vy >= 0) {
        y = h;
        vy = 0;
        jumps = 0;
      }
    }
    if ((y >= ground(x) || (old == prev && vy >= 0)) && !pit &&
        old <= prev + 1) {
      if (vy > 3) {
        landed = .12;
        fx(22);
      }
      y = ground(x);
      vy = 0;
      jumps = 0;
    }
    if (y > 356) {
      hp = 0;
      death = .001;
      fx(3);
      return;
    }
    for (int i = 1; i < 4; i++) {
      float post = 1320 * i;
      if (abs(x - post) < 20 && y <= 290 && checkpoint < post) {
        checkpoint = post;
        fx(4);
      }
    }
    for (int i = 0; i < 9 + room; i++) {
      float u = routes[room].traps[i];
      if (i % 2 == 0) {
        if (abs(x - u) < 23 && y > ground(u) - 24)
          hurt();
      } else if (abs(x - u) < 38 && abs(y - 31 - trapY(i)) < 46)
        hurt();
    }
    for (int i = 0; i < count; i++) {
      float h = py(i), dx = x - px(i, elapsed);
      bool caught = attack > 0 && -dx * dir > 0 &&
                    -dx * dir < reach() + mouth + 12 &&
                    abs(y - tongueHeight - h + 23) < 26;
      if (!(loot >> i & 1) && (caught || hypot(dx, y - h) < 36)) {
        loot |= 1u << i;
        pickupSound();
        switch (item(i)) {
        case 1:
          hp = min(8, hp + 2);
          wings = 9;
          break;
        default:
          if (++shells % 5 == 0)
            hp = min(8, hp + 1);
        }
      }
      if (cracks[i] > 0) {
        cracks[i] += .01667;
        if (cracks[i] > 3)
          cracks[i] = 0;
      }
      if (vy < 0 || cracks[i] >= .52 || abs(dx) > 53 || old > h || y < h)
        continue;
      if (vy > 3)
        fx(22);
      y = h;
      vy = 0;
      standing = i;
      jumps = 0;
      if (kind(i) == 2) {
        vy = -11;
        fx(jumps ? 21 : 0);
        standing = -1;
      }
      if (kind(i) == 3 && cracks[i] == 0) {
        cracks[i] = .01;
        fx(5);
      }
    }
    cool -= .01667f;
    attack = max(0.f, attack - 1.f / 60);
    if (k.b && attack == 0 && !punch) {
      attack = .32;
      fx(1);
    }

    for (int i = 0; i < 3; i++)
      if (!(cogs >> i & 1) && hypot(x - cogX(i), y - 34 - cogY(i)) < 33) {
        cogs |= 1 << i;
        fx(4);
        if (cogs == 7) {
          shield = true;
          wings = 18;
        }
      }
    if (pulseTime > 0) {
      pulseTime -= 1.f / 60;
      pulseX += pulseV;
      if (abs(x - pulseX) < 22 && y > ground(pulseX) - 34 && !roll) {
        hurt();
        pulseTime = 0;
      }
    }
    for (auto &b : bugs)
      if (b.hp && abs(b.x - x) < 560) {
        b.open = max(0.f, b.open - .01667f);
        if (b.stun > 0 && !b.open) {
          b.stun -= .01667f;
          continue;
        }
        if (b.type != 1 && b.type != 3 && b.type != 7)
          b.y = ground(b.x);
        float side = x > b.x ? 1 : -1;
        if (b.phase < 2.05f && b.phase + .01667f >= 2.05f && abs(x - b.x) < 250)
          fx(17 + b.type % 4);
        if (b.large && b.phase < 2.05f && b.phase + .01667f >= 2.05f) {
          pulseX = b.x;
          pulseV = side * (4.5f + room);
          pulseTime = 1.25f;
        }
        b.phase = fmod(b.phase + .01667f, 2.6f);
        float top = b.y - (b.large ? 80 : 49);
        bool stomp = vy > 0 && old <= top + 4 && y >= top && abs(x - b.x) < 32;
        float dx = (b.x - x) * dir;
        bool fist =
            ((roll && dx < 47) || (punch > .12f && punch < .29f && dx < 73)) &&
            dx >= -10 && abs(y - b.y) < 54;
        bool tongue =
            attack > 0 && dx >= mouth - 25 && dx <= mouth + reach() + 25 &&
            y - tongueHeight >= top - 4 && y - tongueHeight <= b.y + 4;
        if (fist) {
          punch = .115f;
          spark = .13f;
          fx(14);
          if (b.armored()) {
            b.open = 2;
            b.x += dir * 13;
            continue;
          }
        }
        if (stomp && b.spikes() && !fist) {
          hurt();
          vy = -5;
          continue;
        }
        if (fist || stomp || (tongue && !b.armored())) {
          fx(2);
          if (stomp) {
            vy = k.jumpHeld ? -10.2f : -8.6f;
            y = top;
            jumps = 0;
          } else
            attack = 0;
          if (--b.hp == 0) {
            if (b.type == 7)
              b.sink = .48f;
            continue;
          }
          b.stun = .32f;
          b.x += dir * 30;
          cool = .35;
        }

        if (b.open > 0)
          continue;
        if (b.type == 7) {
          float target = clamp(x, b.origin - 128, b.origin + 128);
          b.drift +=
              (clamp((target - b.x) * .018f, -.85f, .85f) - b.drift) * .025f;
          b.x = clamp(b.x + b.drift, b.origin - 128, b.origin + 128);
          b.y = clamp(b.y + (b.spikes() ? -1.35f : .86f), 127.f,
                      ground(b.x) - 14);
        } else {
          if (b.type == 0 || b.type == 2 || b.type == 6)
            b.y = ground(b.x);
          if (b.phase < 1.6)
            b.x += clamp(b.origin - b.x, -.65f, .65f);
          if (b.phase > 2.05)
            b.x += side * (b.type == 0   ? 4.4f
                           : b.type == 1 ? 3.3f
                           : b.type == 6 ? 6.f
                                         : 2.f);
          b.x = clamp(b.x, 35.f, end() - 55);
          if (b.type == 1 || b.type == 3)
            b.y = 201 + 12 * sin(elapsed * 4) +
                  76 * max(0.f, 1 - abs(b.phase - 2.33f) * 3.5f);
          if (b.large && b.phase > 1.75 && b.phase < 2.04)
            b.y = ground(b.x) - 18 * sin((b.phase - 1.75f) * 10);
          if (b.type == 5)
            b.y = ground(b.x) - 84 * max(0.f, sin(b.phase * 4));
          if (b.type == 4)
            b.y = ground(b.x) - 24 * max(0.f, sin(b.phase * 4));
        }
        if (cool <= 0 &&
            abs(x - b.x) < (b.type == 2 && b.phase > 2 ? 55 : 28) &&
            abs(y - b.y) < 44) {
          hurt();
          x -= side * 24;
        }
      }
    x = clamp(x, 20.f, end());
    if (x >= end() - 8 && death == 0) {
      int ticks = int(trial * 100);
      if (!records.runs[room] || ticks < records.runs[room])
        records.runs[room] = ticks;
      records.cogs[room] |= cogs;
      fx(4);
      unlocked = max(unlocked, min(2, room + 1));
      selected = min(2, room + 1);
      map = true;
      if (room == 2)
        markComplete(4);
      else
        save();
    }
  }
  void paint() {
    float cam = clamp(x - 260, 0.f, end() - 640);
    if (!map) {
      SDL_FRect bg{-cam * .25f, -42, 880, 495};
      float offset = fmod(cam * .32f, 900.f);
      for (int i = 0; i < 2; i++) {
        bg.x = i * 900 - offset;
        bg.w = 901;
        SDL_FRect src{0, room == 1 ? 0.f : regions->h * .51f, float(regions->w),
                      regions->h * .49f};
        SDL_RenderTextureRotated(
            r, room ? regions : jungle, room ? &src : nullptr, &bg, 0, nullptr,
            (i + int(cam * .32f / 900)) % 2 ? SDL_FLIP_HORIZONTAL
                                            : SDL_FLIP_NONE);
      }
    }
    for (int i = 0; i < 45; i++)
      sprite(15, i * 100 - cam * .55f, 321, 155, 134);
    auto frame = [](SDL_Texture *tex, int f, float x, float y, float size,
                    bool flip = false, float width = 0) {
      int cols = tex == idle ? 2 : 4;
      float w = tex->w / float(cols),
            h = tex->h / float(tex == techno ? 6 : cols);
      if (tex == techno) {
        width = size * 1.5f;
        y += 1;
      }
      if (!width)
        width = size;
      // Align the visible sole or the top of a platform, excluding transparent
      // padding.
      float sole = 1;
      if (tex == idle)
        sole = f < 2 ? .82f : .846f;
      if (tex == stride)
        sole = f < 4 ? .90f : .88f;
      if (tex == motion && f < 8)
        sole = .95f;
      if (tex == wild && f < 4)
        sole = .93f;
      if (tex == wild && f >= 12) {
        float top[] = {.11f, .17f, .16f, .13f};
        y = (size > 90 ? y - 89 : y - 47) - top[f - 12] * size + size;
      }
      if (tex == idle || tex == stride || (tex == motion && f < 8) ||
          (tex == wild && f < 4))
        y += 4;
      SDL_FRect src{(f % cols) * w + 2, (f / cols) * h + 2, w - 4, h - 4},
          dst{x - width / 2, y - size * sole, width, size};
      SDL_RenderTextureRotated(r, tex, &src, &dst, 0, nullptr,
                               flip ? SDL_FLIP_HORIZONTAL : SDL_FLIP_NONE);
    };
    int cycle = int(elapsed * 10) % 4, spin = int(elapsed * 14) % 8;
    if (bonus > 0) {
      box(0, 0, 640, 360, ink, 98);
      for (int i = 0; i < 9; i++) {
        frame(wild, 12, 80 * i, 379, 101, false, 105);
        if (!(collected >> i & 1))
          frame(motion, 12 + cycle, 65 + i * 64, coinY(i) + 16, 36);
      }
      frame(techno, vy ? 9 : 4 + cycle, x, y, 65, dir < 0);
      turbo("SHELL VAULT   /   " + num(ceil(bonus)), 320, 48, 2.1, gold);
      label("COLLECT ALL NINE FOR THE GOLD FROG", 320, 89);
      return;
    }
    if (map) {
      SDL_RenderTexture(r, island, nullptr, nullptr);
      float xs[] = {108, 277, 521}, ys[] = {185, 178, 124};
      for (int i = 0; i < 3; i++) {
        frame(treasure, 15, xs[i], ys[i] + 29, 66);
        oval(xs[i], ys[i] - 4, 21, 21, ink);
        label(i <= unlocked ? num(i + 1) : "X", xs[i], ys[i] - 12, 2,
              i <= unlocked ? gold : white);
      }
      frame(techno, 0, xs[selected], ys[selected] - 24 + 4 * sin(elapsed * 4),
            63);
      box(0, 259, 640, 72, ink, 202);
      for (int i = 0; i < 3; i++)
        if (i <= unlocked)
          label("VAULTS " +
                    num(((records.vaults >> i) & 1) +
                        ((records.vaults >> (i + 3)) & 1) +
                        ((records.vaults >> (i + 6)) & 1)) +
                    "/3",
                xs[i], ys[i] + 29, 1.1, gold);
      if (records.runs[selected])
        label("BEST " + num(records.runs[selected] / 100) + " SEC   /   COGS " +
                  num((records.cogs[selected] & 1) +
                      ((records.cogs[selected] >> 1) & 1) +
                      (records.cogs[selected] >> 2)) +
                  "/3",
              320, 234, 1.55, gold);
      label(names[selected], 320, 270, 2.5, gold);
      label("LEFT / RIGHT    A   ENTER STAGE", 320, 308);
      return;
    }
    for (int j = 0; j < 4; j++) {
      float u = 440 + 1320 * j + room * 35 - cam, h = 155 + 20 * (j % 2);
      SDL_FRect src{512.f * room, 0, 512, 539}, dst{u + 86, 81, 197, 210};
      SDL_RenderTexture(r, structures, &src, &dst);
      src = {512.f * room, 608, 512, 400};
      dst = {u - 130, h - (room ? 28.f : 36.f), 260, 112};
      SDL_RenderTexture(r, structures, &src, &dst);
    }
    for (int i = int(cam / 88); i < cam / 88 + 9; i++) {
      if (gap(i))
        continue;
      for (int j = 0; j < 4; j++) {
        float wx = i * 88 - 44 + j * 22;
        float gy = ground(wx + 11);
        SDL_Rect clip{int(wx - cam), 0, 23, 360};
        SDL_SetRenderClipRect(r, &clip);
        for (int dy = 0; dy < 2; dy++)
          frame(wild, 12, i * 88 - cam, gy + 89 + dy * 66, 101, false, 104);
        SDL_SetRenderClipRect(r, nullptr);
      }
    }
    for (int i = 1; i <= 4; i++)
      frame(treasure, 14, (i == 4 ? end() - 45 : 1320 * i) - cam, 290,
            i == 4 ? 92 : 56);
    for (int i = 0; i < 9 + room; i++) {
      float z = routes[room].traps[i] - cam;
      if (i % 2 == 0)
        frame(treasure, 12, z, ground(z + cam) + 5, 45);
      else {
        float h = trapY(i);
        line(z, 23, z, h, ink);
        frame(treasure, 13, z, h + 30, 66);
      }
    }
    for (int i = 0; i < count; i++) {
      float u = px(i, elapsed) - cam, h = py(i);
      if (u < -70 || u > 710)
        continue;
      if (cracks[i] < .52)
        frame(wild, 12 + kind(i),
              u + (cracks[i] > 0 ? sin(elapsed * 63) * 3 : 0), h + 47, 53,
              false, 113);
      if (!(loot >> i & 1)) {
        int t = item(i);
        frame(t ? beasts : motion, 12 + cycle, u,
              h - 7 + 5 * sin(elapsed * 4 + i), 33);
      }
    }
    for (int index = 0; index < 3; index++) {
      float door = entrance(index) - cam, smash = doors[index];
      if (door > -65 && door < 705) {
        oval(door, 254, 34, 44, ink);
        if (smash < .55f) {
          for (int j = 0; j < 12; j++) {
            float dx = j % 3 - 1;
            float rx = door + dx * (23 + smash * 111),
                  ry = 204 + j / 3 * 21 + smash * smash * 660 -
                       smash * (j % 4) * 48;
            oval(rx, ry, 17, 15, 0x403427);
            oval(rx, ry - 3, 15, 12, 0x908269);
            line(rx - 8, ry - 9, rx, ry, 0x594837);
          }
        } else if (smash < 100 && abs(x - entrance(index)) < 82)
          label("Y ENTER", door, 184, 1.6, gold);
      }
    }
    for (auto b : bugs)
      if ((b.hp || b.sink > 0) && abs(b.x - x) < 550) {
        if (b.type == 7) {
          frame(puffer, b.fishFrame(), b.x - cam, b.y, 84, b.x > x);
          continue;
        }
        bool flip = b.x > x;
        bool red = b.stun > 0 && int(b.stun * 22) % 2;
        for (auto tex : {wild, motion, stride, beasts})
          SDL_SetTextureColorMod(tex, 255, red ? 65 : 255, red ? 65 : 255);
        int state = b.stun > 0 || b.open > 0 ? 3
                    : b.phase > 2.05         ? 2
                    : b.phase > 1.6          ? 0
                                             : cycle % 2;
        if (b.type >= 3)
          frame(beasts, (b.type == 6 ? 1 : b.type - 3) * 4 + state, b.x - cam,
                b.y, b.large ? 97 : 67, !flip);
        else
          frame(b.type     ? wild
                : spin % 2 ? stride
                           : motion,
                b.type ? 8 + (b.type - 1) * 2 +
                             (b.type == 2 ? int(b.phase > 2) : cycle % 2)
                       : 8 + spin / 2,
                b.x - cam, b.y, b.large ? 98 : 63, flip);
        for (auto tex : {wild, motion, stride, beasts})
          SDL_SetTextureColorMod(tex, 255, 255, 255);
        if (b.armored()) {
          float sx = b.x - cam + (flip ? -19 : 19);
          oval(sx, b.y - 24, 11, 21, gold);
          oval(sx, b.y - 24, 9, 18, 0x286579);
          oval(sx, b.y - 24, 5, 6, white);
        }
        if (b.phase > 1.6 && b.phase < 2.05)
          label("!", b.x - cam, b.y - 79, 2, gold);
      }
    for (int i = 0; i < 40; i++) {
      float xx =
          fmod(12000 + i * 147.3f - cam * .78f + sin(elapsed + i) * 17, 660.f);
      float yy = fmod(55 * i + elapsed * (14 + i % 9), 345.f);
      oval(xx, yy, room == 0 ? 3 : 1.5, 1.5,
           room == 0   ? 0xc1d844
           : room == 1 ? cyan
                       : gold);
    }
    for (int i = 0; i < 3; i++) {
      auto cog = [&](float cx, float cy, float size) {
        for (int j = 0; j < 8; j++) {
          float a = elapsed * 2 + j * .7854f;
          oval(cx + size * cos(a), cy + size * sin(a), size * .33, size * .33,
               gold);
        }
        oval(cx, cy, size, size, 0xdc7912);
        oval(cx - 1, cy - 1, size * .78f, size * .78f, gold);
        oval(cx, cy, size * .46f, size * .46f, ink);
      };
      if (!(cogs >> i & 1))
        cog(cogX(i) - cam, cogY(i) + sin(elapsed * 4) * 4, 13);
      if (cogs >> i & 1)
        cog(295 + 22 * i, 20, 7);
      else
        oval(295 + 22 * i, 20, 6, 6, ink);
    }
    if (pulseTime > 0)
      for (int j = 0; j < 8; j++) {
        float q = pulseX - j * pulseV;
        oval(q - cam, ground(q) - 12 - 6 * sin(elapsed * 24 + j), 7 - j * .6,
             12 - j, j % 2 ? cyan : white);
      }
    float u = x - cam;
    if (y <= ground(x) && !gap(round(x / 88)))
      oval(u, ground(x), max(5.f, 22 - (ground(x) - y) * .11f), 3, 0x342335);
    if (roll)
      for (int j = 0; j < 12; j++) {
        float a = j * .28f + roll * .52f;
        line(u + 34 * cos(a), y - 30 + 29 * sin(a), u + 34 * cos(a + .25f),
             y - 30 + 29 * sin(a + .25f), j % 3 ? cyan : white);
      }
    for (auto &boss : bugs)
      if (boss.large && boss.hp && abs(x - boss.x) < 338) {
        box(217, 80, 206, 16, ink);
        for (int i = 0; i < boss.hp; i++)
          box(221 + 66 * i, 84, 62, 8, 0xf55336);
      }

    if (pull)
      for (int i = -2; i <= 2; i++)
        line(u, y - 45 + i, hookX - cam, hookY + i, i == -2 ? white : 0xec4577);
    if (shield)
      frame(treasure, 8 + cycle, u, y + 8, 88);
    int pose = pull         ? 13
               : death > 0  ? 20 + min(3, int(death * 5))
               : punch > 0  ? (punch > .21f ? 15 : 16)
               : attack > 0 ? 13
               : vy < 0     ? 9
               : vy > 0     ? 10
               : landed > 0 ? 11
               : moving     ? 4 + cycle
                            : int(elapsed * 4) % 4;
    if (death > 0 || cool <= 0 || spin % 2 == 0 || attack || punch)
      frame(techno, pose, u, y, 66, dir < 0);
    if (attack > 0) {
      float tip = u + dir * (mouth + reach());
      for (int j = -3; j <= 3; j++)
        line(u + dir * mouth, y - tongueHeight + j, tip, y - tongueHeight + j,
             j < -1 ? 0xffc6bb : 0xdd384e);
      oval(tip, y - tongueHeight, 7, 5, 0xfa6b73);
    }
    if (punch > 0 || spark > 0)
      for (int j = -6; j <= 6; j++) {
        float a = j * .17f, r = 43 + (.3f - punch) * 43;
        line(u + dir * cos(a) * r, y - 32 + sin(a) * r,
             u + dir * cos(a) * (r + (spark ? 13 : 4)),
             y - 32 + sin(a) * (r + (spark ? 13 : 4)), spark ? gold : cyan);
      }
    if (prize > 0) {
      frame(beasts, 12 + cycle, 320, 141, 65);
      label("GOLD FROG   /   FULL REPAIR", 320, 145, 1.6, gold);
    }
    for (int i = 0; i < 75; i++)
      sprite(15, i * 107 - cam * 1.23f, 408, 166, 105);
    box(16, 37, 229, 38, ink, 190);
    frame(treasure, 15, 36, 82, 55);
    frame(motion, 12 + cycle, 36, 72, 34);
    label(num(shells), 78, 48, 1.9, gold);
    for (int i = 0; i < hp; i++)
      frame(techno, 0, 105 + i * 17, 65, 20);
    if (wings > 0) {
      frame(beasts, 12 + cycle, 271, 75, 39);
      label(num(ceil(wings)), 300, 48, 1.6, gold);
    }
    box(416, 47, 194, 7, ink);
    box(417, 48, 192 * x / end(), 5, gold);
    frame(techno, 0, 417 + 192 * x / end(), 68, 33);
    if (death > 0)
      label("BACK TO CHECKPOINT", 320, 141, 2, gold);
  }
};
