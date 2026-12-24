#pragma once
struct Station : Run {
  Point p{0, 0, 3};
  float yaw = 0, pitch = 0, vy = 0, lift = 0, goal = 0, reload = 0, cool = 0,
        hurt = 0;
  bool doors[2] = {}, lamp = true, aim = false, power = false;
  int ammo = 12, hp = 100;
  int weapon = 0, mag[4] = {12, 5, 24, 0}, reserve[4] = {24, 10, 48, 0},
      cap[4] = {12, 5, 24, 0};
  string names[4] = {"P9", "BORE", "VX24", "ICE PICK"};
  float flash = 0, impact = 0, step = 0, dialogue = 0;
  Point strike{};
  int decal = 13;
  struct Prop {
    Point pos;
    bool glass, broken = false;
  };
  Prop props[7] = {{{-2.8, 0, 7}, false}, {{4.7, 0, 13}, false},
                   {{0, 0, -8}, true},    {{-4, 0, -16}, false},
                   {{4, 0, -22}, true},   {{-3, 0, -32}, false},
                   {{3, 4, 16}, false}};
  Point crates[6] = {{-2, 0, 4}, {6, 0, 8},    {-3, 4, 16},
                     {3, 0, -5}, {-6, 0, -22}, {4, 0, 24}};
  bool taken[6] = {}, rescued = false;
  Point scientist{0, 0, -34};
  struct Guard {
    Point pos;
    int hp = 3;
    float timer = 0;
  };
  Guard guards[8] = {{{0, 0, 11}},      {{5, 4, 17}},      {{-3, 0, 26}},
                     {{4, 0, 33}},      {{-1, 0, -13}, 6}, {{4, 0, -19}, 5},
                     {{-4, 0, -27}, 6}, {{0, 0, -30}, 8}};
  struct Solid {
    Point lo, hi;
    int tile;
  };
  vector<Solid> walls;
  Station() {
    for (int j = -40; j < 0; j += 4) {
      for (float side : {-9.f, 9.f})
        walls.push_back(
            {{side - .15f, 0, float(j)}, {side + .15f, 4, float(j) + 4}, 0});
      walls.push_back({{-9, 4, float(j)}, {9, 4.2f, float(j) + 4}, 2});
    }
    walls.push_back({{-9, 0, -40}, {9, 4, -39.7}, 0});
    for (int i = 0; i < 3; i++) {
      float z = -8 - i * 14, gap = i == 0 ? 0 : i == 1 ? 4 : -3;
      walls.push_back({{-9, 0, z - .12f}, {gap - 1.8f, 4, z + .12f}, 0});
      walls.push_back({{gap + 1.8f, 0, z - .12f}, {9, 4, z + .12f}, 0});
    }

    for (float side : {-9.f, 9.f})
      for (int i = 0; i < 5; i++)
        for (int h = 0; h < 8; h += 4)
          walls.push_back({{side - .12f, float(h), i * 4.f},
                           {side + .12f, h + 4.f, i * 4.f + 4},
                           0});
    for (int j = 0; j < 2; j++) {
      float z = j * 20;
      walls.push_back({{-9, 0, z - .1f}, {-1.6, 8, z + .1f}, 0});
      walls.push_back({{1.6, 0, z - .1f}, {9, 8, z + .1f}, 0});
      walls.push_back({{-1.6, 3.6, z - .1f}, {1.6, 8, z + .1f}, 0});
    }
    walls.push_back({{-9, 3.76, 13}, {9, 4, 20}, 1});
    walls.push_back({{-9, 8, 0}, {9, 8.2, 20}, 2});
    walls.push_back({{2, 0, 6}, {4, 2, 8}, 0});
    walls.push_back({{-6, 0, 26}, {-4, 2, 29}, 0});
    walls.push_back({{1, 0, 29}, {3, 1.6, 31}, 0});
  }
  bool onLift(Point q) const {
    return q.x > 5 && q.x < 8.6 && q.z > 9 && q.z < 13;
  }
  float floorAt(Point q) const {
    if (onLift(q))
      return lift;
    if (q.x > -8.6 && q.x < -4.5 && q.z > 5 && q.z < 13)
      return (q.z - 5) * .5f;
    if (q.z >= 13 && q.z < 20 && abs(q.x) < 9 && q.y > 3.55)
      return 4;
    return 0;
  }
  bool blocked(Point q, float radius = 0) const {
    for (auto b : props)
      if ((!b.broken || !b.glass) && touch(b, q, radius))
        return true;
    for (auto b : walls)
      if (q.x > b.lo.x - radius && q.x < b.hi.x + radius &&
          q.z > b.lo.z - radius && q.z < b.hi.z + radius && q.y > b.lo.y &&
          q.y < b.hi.y)
        return true;
    for (int i = 0; i < 2; i++)
      if (!doors[i] && abs(q.z - i * 20) < .15 + radius &&
          abs(q.x) < 1.65 + radius && q.y < 3.65)
        return true;
    return q.y < floorAt(q) - .02f;
  }
  int nearDoor() const {
    for (int i = 0; i < 2; i++)
      if (abs(p.z - i * 20) < 2.4 && abs(p.x) < 2.2 && p.y < 2)
        return i;
    return -1;
  }
  bool panel() const { return hypot(p.x, p.z - 17) < 2.5 && p.y >= 3.9; }
  bool beacon() const { return hypot(p.x, p.z - 36) < 2.6; }
  bool callLift() const { return hypot(p.x - 6.8, p.z - 11) < 3.7; }
  Point eye() const { return p + Point{0, 1.52, 0}; }
  bool touch(Prop b, Point q, float r) const {
    Point t = q - b.pos;
    return abs(t.x) < (b.glass ? 1.8f : .69f) + r &&
           abs(t.z) < (b.glass ? .09f : .48f) + r && t.y >= 0 &&
           t.y < (b.glass ? 4 : 1.86);
  }
  void hitAt(Point q, int sprite, int sound) {
    strike = q;
    decal = sprite;
    impact = .24;
    fx(sound);
  }
  void ray(float a, float elevation) {
    Point dir{sin(a) * cos(elevation), -sin(elevation),
              cos(a) * cos(elevation)};
    for (float d = .06; d < (weapon == 3   ? 2.6
                             : weapon == 1 ? 22
                                           : 60);
         d += .055f) {
      Point q = eye() + dir * d;
      for (auto &prop : props)
        if (!prop.broken && touch(prop, q, 0)) {
          prop.broken = true;
          hitAt(q, prop.glass ? 15 : 12, prop.glass ? 29 : 30);
          return;
        }
      if (blocked(q)) {
        hitAt(q, 13, 27);
        return;
      }
      for (auto &g : guards)
        if (g.hp > 0 && hypot(q.x - g.pos.x, q.z - g.pos.z) < .49 &&
            q.y >= g.pos.y && q.y < g.pos.y + 1.9) {
          g.hp -= weapon == 3            ? 5
                  : weapon == 1          ? 1
                  : q.y > g.pos.y + 1.45 ? 3
                                         : 1;
          hitAt(q, 14, 28);
          return;
        }
    }
  }
  void fire() {
    if (weapon != 3) {
      if (!ammo)
        return;
      --ammo;
    }
    float rates[] = {.23f, .74f, .087f, .44f};
    cool = rates[weapon];
    flash = .096;
    fx(23 + weapon);
    ray(yaw, pitch);
    if (weapon == 1)
      for (int j = 0; j < 7; j++)
        ray(yaw + .068f * sin(j * 2.f), pitch + .068f * cos(j * 2.f));
  }
  void tick(Input k) {
    flash -= .01667;
    impact -= .01667;
    dialogue -= .01667;
    if (k.action) {
      mag[weapon] = ammo;
      weapon = (weapon + 1) % 4;
      ammo = mag[weapon];
      reload = flash = 0;
      fx(35);
    }
    for (int i = 0; i < 6; i++)
      if (!taken[i] && hypot(p.x - crates[i].x, p.z - crates[i].z) < 1.2 &&
          abs(p.y - crates[i].y) < 1) {
        taken[i] = true;
        for (int j = 0; j < 3; j++)
          reserve[j] += cap[j];
        fx(33);
      }
    if (k.use && hypot(p.x, p.z + 34) < 3) {
      rescued = true;
      dialogue = 4;
      hp = 100;
      fx(35);
    }
    aim = k.aim;
    yaw += k.rx * (aim ? .022f : .045f);
    pitch = clamp(pitch + k.ry * (aim ? .018f : .036f), -1.35f, 1.35f);
    if (k.x) {
      lamp = !lamp;
      fx(35);
    }
    if (k.use) {
      int i = nearDoor();
      fx(i >= 0 ? 32 : 35);
      if (i >= 0 && (!doors[i] || abs(p.z - i * 20) > .45))
        doors[i] = !doors[i];
      else if (panel())
        power = true;
      else if (beacon() && power)
        result = 1;
      else if (callLift())
        goal = onLift(p) ? (goal == 0 ? 4 : 0) : (p.y > 3 ? 4 : 0);
    }
    bool ride = onLift(p) && abs(p.y - lift) < .06;
    lift += clamp(goal - lift, -.045f, .045f);
    if (ride)
      p.y = lift;
    if (k.a && abs(p.y - floorAt(p)) < .02)
      vy = .165;
    Point delta = travel(k, yaw) * (aim ? .044f : .088f);
    for (Point step : {Point{delta.x, 0, 0}, Point{0, 0, delta.z}}) {
      Point q = p + step;
      if (abs(q.x) > 18 || q.z < -39.6 || q.z > 40 || floorAt(q) > p.y + .12)
        continue;
      if (!blocked(q + Point{0, .23, 0}, .26) &&
          !blocked(q + Point{0, 1.72, 0}, .26))
        p = q;
    }
    vy -= .011f;
    if (vy > 0 && blocked(p + Point{0, 1.74f + vy, 0}, .25))
      vy = 0;
    float f = floorAt(p);
    p.y += vy;
    if (p.y <= f) {
      p.y = f;
      vy = 0;
    }
    cool -= .01667f;
    hurt -= .01667f;
    if (k.b && ammo < cap[weapon] && reserve[weapon] > 0 && reload <= 0) {
      reload = weapon == 1 ? 1.55f : 1;
      fx(31);
    }
    if (reload > 0) {
      reload -= .01667f;
      if (reload <= 0) {
        int n = min(cap[weapon] - ammo, reserve[weapon]);
        ammo += n;
        reserve[weapon] -= n;
      }
    }
    if (k.fire && (ammo || weapon == 3) && cool <= 0 && reload <= 0)
      fire();
    for (auto &g : guards)
      if (g.hp > 0) {
        Point v = p - g.pos;
        float d = hypot(v.x, v.z);
        g.timer -= .01667;
        if (abs(v.y) > 1.7 || d > 13)
          continue;
        bool clear = true;
        for (float t = .03; t < 1; t += .03)
          if (blocked(g.pos + v * t + Point{0, 1, 0})) {
            clear = false;
            break;
          }
        if (!clear)
          continue;
        if (d > 2) {
          Point q = g.pos + v * (.023f / d);
          q.y = g.pos.y;
          if (!blocked(q + Point{0, .15, 0}, .3) && abs(floorAt(q) - q.y) < .1)
            g.pos = q;
        } else if (g.timer <= 0) {
          g.timer = 1.2;
          fx(g.pos.z < 0 ? 34 : 27);
          hurt = .24;
          hp -= 12;
          if (hp <= 0)
            result = -1;
        }
      }
  }
  void paint() {
    auto &w = world;
    w.begin(eye(), yaw, pitch, 0x13223d, 0x7189a1, lamp ? 47 : 20, lamp);
    w.focal = aim ? 360 : 240;
    for (int i = -5; i < 5; i++)
      for (int j = -10; j < 10; j++) {
        float x = i * 4, z = j * 4;
        w.quad({x, 0, z + 4}, {x + 4, 0, z + 4}, {x + 4, 0, z}, {x, 0, z},
               j < 5 && abs(x + 2) < 9 ? 1 : -1, 0xd5e5f4);
      }
    for (auto prop : props) {
      if (prop.glass) {
        if (!prop.broken)
          w.block(prop.pos, 1.8, 4, .09, 18);
      } else
        w.block(prop.pos, .69, 1.86, .48, prop.broken ? 17 : 16);
    }
    for (int i = 0; i < 6; i++)
      if (!taken[i]) {
        Point a = crates[i];
        w.block(a, .42, .47, .26, 19);
        w.block(a + Point{0, .47, 0}, .3, .06, .07, -1, gold);
      }
    w.person(scientist, 0xe2e4e5, 0, -1);
    for (auto b : walls) {
      Point d = b.hi - b.lo;
      w.block(b.lo + Point{d.x / 2, 0, d.z / 2}, d.x / 2, d.y, d.z / 2, b.tile);
      if (d.y < .3)
        w.quad(b.lo, b.lo + Point{d.x, 0, 0}, b.lo + Point{d.x, 0, d.z},
               b.lo + Point{0, 0, d.z}, b.tile);
    }
    for (int i = 0; i < 2; i++)
      if (!doors[i])
        w.block({0, 0, i * 20.f}, 1.6, 3.6, .15, 3);
    for (int i = 0; i < 4; i++) {
      float h = i, z = 5 + i * 2;
      w.quad({-8.6, h + 1, z + 2}, {-4.5, h + 1, z + 2}, {-4.5, h, z},
             {-8.6, h, z}, 1);
      w.quad({-4.5, h, z}, {-4.5, h + 1, z + 2}, {-4.5, 0, z + 2}, {-4.5, 0, z},
             0);
    }
    w.block({6.8, lift - .21f, 11}, 1.8, .21, 2, 1);
    for (float x : {5.f, 8.6f}) {
      w.block({x, 0, 11}, .08, 6, .12, -1, gold);
      w.block({x, lift, 11}, .09, .7, .15, -1, cyan);
    }
    for (Point q : {Point{0, 4, 17}, Point{0, 0, 36}}) {
      w.block(q, .6, 1.3, .5, 3);
      w.orb(q + Point{0, 1.65, 0}, .26, .26, .26, power ? cyan : gold);
    }
    for (int j = 0; j < 14; j++)
      for (float s : {-1.f, 1.f})
        w.orb({s * 23, 0, j * 4.f - 12}, 5, 6 + j % 6, 5, 0xb6c5de);
    for (auto &g : guards)
      if (g.hp > 0) {
        if (g.pos.z < 0) {
          w.pose(g.pos, atan2(p.x - g.pos.x, p.z - g.pos.z));
          w.person({}, 0x577552, .21 * sin(elapsed * 6), -1);
          w.orb({0, 1.65, 0}, .25, .28, .24, 0x888961);
          for (float side : {-1.f, 1.f}) {
            w.block({side * .34f, 1.13, .39}, .096, .18, .46, 19);
            w.orb({side * .09f, 1.69, .23}, .034, .036, .033, 0xff6e21);
          }
          w.pose({}, 0);
          continue;
        }
        Point q = g.pos + Point{0, 1.31f + .06f * sin(elapsed * 6), 0};
        w.orb(q, .46, .5, .42, 0x4d5964, 19);
        w.orb(q + Point{0, .05, 0}, .475, .13, .44, 0xff3519);
        for (float side : {-1.f, 1.f}) {
          w.block(q + Point{side * .48f, -.18, 0}, .13, .39, .28, 19, 0xa98d48);
          w.block(q + Point{side * .48f, -.34, 0}, .065, .16, .09, -1, cyan);
        }
        w.block(q + Point{0, -.74, 0}, .12, .34, .11, -1, 0x323944);
      }
    for (float x : {-8.f, 8.f})
      for (float z : {-6.f, 25.f, 35.f}) {
        w.block({x, 0, z}, .12, 5, .12, -1, 0x354452);
        w.block({x, 5, z}, .28, .3, .28, -1, gold);
      }
    for (int i = 0; i < 5; i++)
      w.block({0, 2.f + i * 1.5f, 36}, .16, 1.5, .16, -1,
              i % 2 ? white : 0x913528);
    for (int i = 0; i < 7; i++)
      w.block({-9.f + 3 * i, 0, 40}, 1.5, 2, .18, 0);
    // Gun in camera space
    w.eye = {};
    w.cs = w.cp = 1;
    w.sn = w.sp = 0;
    float x = aim ? 0 : .24f,
          y = (aim ? -.15f : -.23f) - (reload > 0 ? .16f : 0);
    if (weapon == 3) {
      float f = max(0.f, cool) * 2;
      w.block({x, y - .32f, .63f - f * .14f}, .023, .69, .023, 6);
      w.block({x - .08f, y + .34f, .62f - f * .14f}, .16, .044, .055, 19);
    } else {
      w.block({x, y, .58}, weapon == 1 ? .1 : .066, .11, weapon == 0 ? .29 : .4,
              19);
      w.block({x, y + .11f, .65}, .04, .023, .13, 19);
      if (weapon == 1)
        w.block({x + .09f, y, .81}, .055, .11, .34, 19);
      if (weapon == 2)
        w.block({x, y + .13f, .53}, .048, .073, .12, 19);
    }
    w.present();
    if (flash > 0 && weapon != 3)
      icon(12, 320 + x * w.focal * 1.45f, 180 - (y + .1f) * w.focal * 1.44f,
           weapon == 1 ? 123 : 77);
    if (impact > 0) {
      Point v = strike - eye();
      float z = v.x * sin(yaw) + v.z * cos(yaw),
            d = z * cos(pitch) - v.y * sin(pitch);
      if (d > .05)
        icon(decal,
             320 + (v.x * cos(yaw) - v.z * sin(yaw)) * w.focal * 1.333f / d,
             180 - (v.y * cos(pitch) + z * sin(pitch)) * w.focal * 1.333f / d,
             42 + impact * 155);
    }
    if (p.z > 20 || p.z < 0)
      for (int i = 0; i < 140; i++) {
        float x = fmod(10000 + i * 131.f + elapsed * 27 - yaw * 170, 640.f),
              y = fmod(i * 73.f + elapsed * (40 + i % 55), 360.f);
        box(x, y, 1.5, 2, white, 157);
      }
    if (hurt > 0)
      box(0, 0, 640, 360, 0xff2010, 65);
    for (int i : {-1, 1}) {
      box(320 + i * 7, 179, 4, 2, white);
      box(319, 180 + i * 7, 2, 4, white);
    }
    string hint = nearDoor() >= 0 ? "Y   DOOR"
                  : panel()       ? "Y   RESTORE POWER"
                  : beacon()      ? "Y   TRANSMIT"
                  : callLift()    ? "Y   LIFT"
                  : power         ? "NORTH YARD / BEACON"
                                  : "UPSTAIRS / POWER";
    if (p.z < 0)
      hint = dialogue > 0               ? "MEDIC / HEALTH RESTORED"
             : hypot(p.x, p.z + 34) < 3 ? "Y   TALK TO SCIENTIST"
                                        : "LAB  /  FIND THE SCIENTIST";
    if (p.z >= 0 && !power && elapsed < 7)
      hint = "SOUTH LAB   /   POWER ABOVE";
    box(8, 278, 122, 49, ink, 220);
    box(12, 318, hp, 4, cyan);
    label("VITAL " + num(hp), 68, 293, 1.4, cyan);
    box(137, 290, 325, 33, ink, 200);
    label(hint, 299, 302, 1.3, gold);
    box(470, 262, 162, 65, ink, 223);
    icon(8 + weapon, 502, 294, 58);
    label(names[weapon], 577, 278, 1.4, cyan);
    label(weapon == 3  ? "MELEE"
          : reload > 0 ? "RELOAD"
                       : num(ammo) + " / " + num(reserve[weapon]),
          578, 302, 1.45, gold);
  }
};
