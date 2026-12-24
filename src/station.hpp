#pragma once
struct Station : Run {
  Point p{0, 0, 3};
  float yaw = 0, pitch = 0, vy = 0, lift = 0, goal = 0, reload = 0, cool = 0,
        hurt = 0;
  bool doors[2] = {}, lamp = true, aim = false, power = false;
  int ammo = 12, hp = 100;
  struct Guard {
    Point pos;
    int hp = 3;
    float timer = 0;
  };
  Guard guards[4] = {{{0, 0, 11}}, {{5, 4, 17}}, {{-3, 0, 26}}, {{4, 0, 33}}};
  struct Solid {
    Point lo, hi;
    int tile;
  };
  vector<Solid> walls;
  Station() {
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
  void fire() {
    --ammo;
    cool = .19;
    Point dir{sin(yaw) * cos(pitch), -sin(pitch), cos(yaw) * cos(pitch)};
    for (float d = .06; d < 60; d += .055f) {
      Point q = eye() + dir * d;
      if (blocked(q))
        break;
      for (auto &g : guards)
        if (g.hp > 0 && hypot(q.x - g.pos.x, q.z - g.pos.z) < .49 &&
            q.y >= g.pos.y && q.y < g.pos.y + 1.9) {
          g.hp -= q.y > g.pos.y + 1.45 ? 3 : 1;
          return;
        }
    }
  }
  void tick(Input k) {
    aim = k.aim;
    yaw += k.rx * (aim ? .022f : .045f);
    pitch = clamp(pitch + k.ry * (aim ? .018f : .036f), -1.35f, 1.35f);
    if (k.x)
      lamp = !lamp;
    if (k.use) {
      int i = nearDoor();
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
      if (abs(q.x) > 18 || q.z < -12 || q.z > 40 || floorAt(q) > p.y + .12)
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
    if (k.b && ammo < 12 && reload <= 0)
      reload = 1;
    if (reload > 0) {
      reload -= .01667f;
      if (reload <= 0)
        ammo = 12;
    }
    if (k.fire && ammo && cool <= 0 && reload <= 0)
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
      for (int j = -3; j < 10; j++) {
        float x = i * 4, z = j * 4;
        w.quad({x, 0, z + 4}, {x + 4, 0, z + 4}, {x + 4, 0, z}, {x, 0, z},
               j >= 0 && j < 5 && abs(x + 2) < 9 ? 1 : -1, 0xd5e5f4);
      }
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
        Point q = g.pos + Point{0, 1.31f + .06f * sin(elapsed * 6), 0};
        w.orb(q, .46, .5, .42, 0x4d5964);
        w.orb(q + Point{0, .05, 0}, .475, .13, .44, 0xff3519);
        for (float side : {-1.f, 1.f}) {
          w.block(q + Point{side * .48f, -.18, 0}, .13, .39, .28, -1, 0xa98d48);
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
    w.block({x, y, .58}, .066, .11, .29, -1, 0x3e4859);
    w.block({x, y + .11f, .65}, .04, .023, .13, -1, 0x171d28);
    if (cool > .13)
      w.orb({x, y + .1f, .9}, .1, .12, .09, gold);
    w.present();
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
    box(0, 288, 640, 42, ink, 190);
    label("HP " + num(hp), 62, 302);
    label(hint, 320, 302, 1.55, cyan);
    label(reload > 0 ? "RELOAD" : num(ammo) + " / 12", 572, 302);
  }
};
