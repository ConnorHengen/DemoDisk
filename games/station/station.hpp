#pragma once
#include "crew.hpp"
struct Station : Run {
  Point p{0, 0, 3};
  float yaw = 0, pitch = 0, vy = 0, lift = 0, goal = 0, reload = 0, cool = 0,
        hurt = 0;
  bool doors[2] = {}, lamp = true, aim = false, power = false;
  float stamina = 100, crouch = 0, kick = 0;
  bool exhausted = false;
  int ammo = 12, hp = 100;
  int weapon = 0, mag[4] = {12, 5, 24, 0}, reserve[4] = {24, 10, 48, 0},
      cap[4] = {12, 5, 24, 0};
  string names[4] = {"P9", "BORE", "VX24", "ICE PICK"};
  float zoom = 0;
  float flash = 0, impact = 0, step = 0, dialogue = 0;
  Point strike{};
  int decal = 13;
  struct Prop {
    Point pos;
    bool glass, broken = false;
    int damage = 0, last = -1;
    Point crack{};
  };
  int shot = 0;
  Prop props[12] = {
      {{-2.8, 0, 7}, false}, {{4.7, 0, 13}, false}, {{0, 0, -8}, true},
      {{-4, 0, -16}, false}, {{4, 0, -22}, true},   {{-3, 0, -32}, false},
      {{3, 4, 16}, false},   {{14, 0, -16}, false}, {{11, 0, -28}, false},
      {{-6, 0, -34}, false}, {{7, 0, -48}, false},  {{-6, 0, -69}, false}};
  Point crates[8] = {{-2, 0, 4},   {6, 0, 8},  {-3, 4, 16},  {3, 0, -5},
                     {-6, 0, -22}, {4, 0, 24}, {-6, 0, -50}, {0, 0, -72}};
  bool taken[8] = {}, rescued = false;
  bool outage = false, bypass = false, intel = false;
  float equip = 0, messageTime = 0;
  string message;
  void status(string s) {
    message = s;
    messageTime = 3;
    fx(35);
  }
  static constexpr Point plate{-3.4f, 0, 5.3f};

  float alarm = 0;
  Point scientist{0, 0, -34};
  struct Guard {
    Point pos;
    int hp = 3;
    float timer = 0;
    bool rifleman = false;
    float gait = 0;
    Point target{};
    float search = 0, stagger = 0, windup = 0;
    int rounds = 3;
  };
  Guard guards[11] = {{{0, 0, 11}},
                      {{5, 4, 17}},
                      {{-3, 0, 26}},
                      {{4, 0, 33}},
                      {{-1, 0, -13}, 6},
                      {{4, 0, -19}, 5},
                      {{-4, 0, -27}, 6},
                      {{0, 0, -30}, 8},
                      {{-3, 0, -47}, 6, 1, true},
                      {{6, 0, -58}, 6, 1, true},
                      {{0, 0, -69}, 8, 1, true}};
  struct Solid {
    Point lo, hi;
    int tile;
    int damage = 0, lastShot = -1;
  };
  vector<Solid> walls;
  Station() {
    for (int j = -76; j < 0; j += 4) {
      for (float side : {-9.f, 9.f})
        if (!(side > 0 && (j == -12 || j == -32)))
          walls.push_back(
              {{side - .15f, 0, float(j)}, {side + .15f, 4, float(j) + 4}, 0});
      walls.push_back({{-9, 4, float(j)}, {9, 4.2f, float(j) + 4}, 2});
    }
    // Specimen storage and a loop back to the infirmary.
    walls.push_back({{9, 0, -36}, {18, 4, -35.7}, 0});
    walls.push_back({{9, 0, -5}, {18, 4, -4.7}, 0});
    walls.push_back({{17.6, 0, -36}, {18, 4, -5}, 19});
    walls.push_back({{9, 4, -36}, {18, 4.2, -5}, 2});
    walls.push_back({{9, 0, -20}, {13.4, 4, -19.6}, 0});
    walls.push_back({{14.4, 0, -26}, {18, 4, -25.6}, 19});
    walls.push_back({{11, 0, -15}, {12.4, 1.1, -11}, 19});
    walls.push_back({{14, 0, -33}, {16, 2.6, -31}, 0});
    // Split the checkpoint into two flanking routes around a sealed control
    // room.
    walls.push_back({{-9, 0, -76}, {9, 4, -75.7}, 0});
    walls.push_back({{-9, 0, -40}, {-5, 4, -39.7}, 19});
    walls.push_back({{-1, 0, -40}, {9, 4, -39.7}, 19});
    // Independent equipment bays avoid stretching one screen across the room.
    for (int i = 0; i < 4; i++)
      for (int j = 0; j < 2; j++)
        walls.push_back({{-3.f + j * 3, 0, -62.f + i * 3.25f},
                         {0.f + j * 3, 4, -58.75f + i * 3.25f},
                         30});
    for (float z : {3.f, 10.f, 16.f, -6.f, -19.f, -33.f, -52.f, -71.f})
      walls.push_back({{-8.84f, .42f, z - 1}, {-8.44f, 2.5f, z + 1}, 32});
    for (int i = 0; i < 4; i++) {
      float z = -9.f - i * 1.6f;
      walls.push_back({{16.27f, 0, z - .51f}, {17.33f, 2.8f, z + .51f}, 34});
    }
    for (float side : {-1.f, 1.f}) {
      float x = side * 6;
      walls.push_back({{x - 1, 0, -55}, {x + 1, 1.1, -53}, 19});
      walls.push_back({{x - 1, 0, -68}, {x + 1, 3.9, -66}, 0});
    }
    walls.push_back({{1, 0, -47}, {5, 1.2, -45}, 19});
    walls.push_back({{-2, 0, -74}, {2, 2, -73}, 30});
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
  Point eye() const { return p + Point{0, 1.52f - crouch * .56f, 0}; }
  bool touch(Prop b, Point q, float r) const {
    Point t = q - b.pos;
    return abs(t.x) < (b.glass ? 1.8f : .69f) + r &&
           abs(t.z) < (b.glass ? .09f : .48f) + r && t.y >= 0 &&
           t.y < (b.glass ? 4 : 1.86);
  }
  struct Hole {
    Point center, u, v;
    int type = World::Impact;
    float fade = 1;
  };
  vector<Hole> holes;
  struct Chip {
    Point p, v;
    float life;
    bool blood;
  };
  vector<Chip> chips;
  void burst(Point q, Point dir, bool blood) {
    for (int i = 0; i < (blood ? 11 : 45) && chips.size() < 200; i++) {
      float a = i * 2.39996f;
      chips.push_back(
          {q,
           dir * (blood ? 1.9f : 1.f) +
               Point{cos(a) * 2.7f, sin(a) * 3.4f, cos(3 * a) * 1.7f},
           1.6f, blood});
    }
  }
  void mark(Point c, Point u, Point v, bool blood) {
    float size = blood         ? .19f
                 : weapon == 1 ? .048f
                 : weapon == 2 ? .095f
                 : weapon == 3 ? .13f
                               : .067f;
    if (holes.size() >= 96)
      holes.erase(holes.begin());
    holes.push_back({c, u * size, v * (weapon == 3 && !blood ? .028f : size),
                     blood ? World::Blood : World::Impact});
  }
  void wallMark(Point q, Point dir, bool blood = false) {
    if (q.y < floorAt(q)) {
      mark({q.x, floorAt(q) + .004f, q.z}, {1, 0, 0}, {0, 0, 1}, blood);
      return;
    }
    for (auto &b : walls) {
      auto l = b.lo, h = b.hi;
      if (q.x < l.x || q.x > h.x || q.y < l.y || q.y > h.y || q.z < l.z ||
          q.z > h.z)
        continue;
      if (!blood && (b.tile == 30 || b.tile == 32 || b.tile == 34) &&
          b.lastShot != shot) {
        b.lastShot = shot;
        b.damage += weapon == 0 ? 1 : weapon == 2 ? 2 : 3;
        if (b.damage >= (b.tile == 30 ? 4 : 2)) {
          fx(b.tile == 34 ? 48 : 30);
          if (b.tile == 32)
            outage = true;
          if (b.tile == 30) {
            alarm = 8;
            fx(47);
          }
          if (b.tile == 34) {
            for (auto &guard : guards)
              if (hypot(guard.pos.x - q.x, guard.pos.z - q.z) < 4 &&
                  abs(guard.pos.y - q.y) < 3)
                guard.hp -= 4;
            if (hypot(p.x - q.x, p.z - q.z) < 3 && abs(p.y - q.y) < 3) {
              hp -= 20;
              hurt = .35;
            }
          }
          b.tile++;
          burst(q, dir * (-1), false);
        }
      }
      // Trace back from the first solid sample to its entry plane.
      float t = 1e6f;
      int axis = -1;
      auto face = [&](float coord, float delta, float low, float high, int i) {
        if (abs(delta) < .00001f)
          return;
        float d = (coord - (delta > 0 ? low : high)) / delta;
        if (d < t) {
          t = d;
          axis = i;
        }
      };
      face(q.x, dir.x, l.x, h.x, 0);
      face(q.y, dir.y, l.y, h.y, 1);
      face(q.z, dir.z, l.z, h.z, 2);
      Point c = q - dir * t;
      Point x{1, 0, 0}, y{0, 1, 0}, z{0, 0, 1};
      if (axis == 0)
        c.x += dir.x > 0 ? -.003f : .003f;
      if (axis == 1)
        c.y += dir.y > 0 ? -.003f : .003f;
      if (axis == 2)
        c.z += dir.z > 0 ? -.003f : .003f;
      mark(c, axis == 0 ? z : x, axis == 1 ? z : y, blood);
      return;
    }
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
      for (auto &c : cargo)
        if (inside(c, q)) {
          c.velocity = dir * (weapon == 3 ? .38f : weapon == 1 ? .32f : .16f);
          c.velocity.y += .08f;
          burst(q, dir, false);
          fx(35);
          return;
        }
      for (auto &prop : props)
        if (!prop.broken && touch(prop, q, 0)) {
          if (prop.last == shot)
            return;
          prop.last = shot;
          prop.damage += prop.glass ? 1 : weapon == 0 ? 1 : weapon == 2 ? 2 : 3;
          if (prop.damage < (prop.glass ? 2 : 3)) {
            prop.crack = q;
            fx(27);
            return;
          }
          prop.broken = true;
          burst(q, dir, false);
          hitAt(q, prop.glass ? 15 : 12, prop.glass ? 29 : 30);
          return;
        }
      if (blocked(q)) {
        wallMark(q, dir);
        hitAt(q, 13, 27);
        return;
      }
      for (auto &g : guards)
        if (g.hp > 0 && hypot(q.x - g.pos.x, q.z - g.pos.z) < .49 &&
            q.y >= g.pos.y && q.y < g.pos.y + 1.9) {
          bool organic = g.rifleman || g.pos.z < 0;
          g.stagger = weapon == 1 ? .42f : .16f;
          g.windup = 0;
          g.timer = .42f;
          g.hp -= weapon == 3 ? 5
                  : weapon == 1
                      ? 1
                      : (weapon == 2 ? 2 : 1) * (q.y > g.pos.y + 1.45 ? 3 : 1);
          if (organic) {
            burst(q, dir, true);
            for (float t = .1f; t < 5; t += .04f) {
              Point h = q + dir * t;
              if (blocked(h)) {
                wallMark(h, dir, true);
                break;
              }
            }
          } else
            burst(q, dir, false);
          hitAt(q, 14, 28);
          return;
        }
    }
  }
  float motionError = 0;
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
    for (auto &g : guards)
      if (hypot(p.x - g.pos.x, p.z - g.pos.z) < (weapon == 3   ? 3
                                                 : weapon == 1 ? 24
                                                               : 17)) {
        g.target = p;
        g.search = 4;
      }
    shot++;
    float spread =
        aim || weapon == 3 ? 0 : clamp(motionError * .16f, 0.f, .04f);
    ray(yaw + spread * sin(shot * 3.81f), pitch + spread * cos(shot * 1.27f));
    if (weapon == 1)
      for (int j = 0; j < 7; j++)
        ray(yaw + .068f * sin(j * 2.f), pitch + .068f * cos(j * 2.f));
  }
#include "cargo.hpp"
  void tick(Input k) {
    alarm = max(0.f, alarm - .01667f);
    if (hp <= 0) {
      result = -1;
      return;
    }
    // Eight reserve slots allow old marks to dissolve as the pool fills.
    if (holes.size() > 88)
      for (size_t i = 0; i < holes.size() - 88; i++)
        holes[i].fade -= .036f;
    erase_if(holes, [](auto &h) { return h.fade <= 0; });
    for (auto &c : chips) {
      c.life -= 1.f / 60;
      c.v.y -= .2f;
      Point next = c.p + c.v * (1.f / 60);
      if (next.y <= floorAt(next)) {
        if (c.blood) {
          if (c.v.y < 0)
            wallMark(next, c.v, true);
          c.life = 0;
        } else {
          next.y = floorAt(next) + .01f;
          c.v = c.v * .54f;
          c.v.y = abs(c.v.y) * .61f;
        }
      } else if (blocked(next) && !blocked(c.p)) {
        if (c.blood)
          wallMark(next, c.v, true);
        c.life = 0;
      }
      c.p = next;
    }
    erase_if(chips, [](auto &c) { return c.life <= 0; });
    flash -= .01667;
    impact -= .01667;
    dialogue -= .01667;
    messageTime -= .01667f;
    equip = max(0.f, equip - .01667f);
    if (k.action || k.weaponSlot) {
      equip = .35f;
      mag[weapon] = ammo;
      weapon = k.weaponSlot ? k.weaponSlot - 1 : (weapon + 1) % 4;
      ammo = mag[weapon];
      reload = flash = 0;
      fx(35);
    }
    for (int i = 0; i < 8; i++)
      if (!taken[i] && hypot(p.x - crates[i].x, p.z - crates[i].z) < 1.2 &&
          abs(p.y - crates[i].y) < 1) {
        taken[i] = true;
        for (int j = 0; j < 3; j++)
          reserve[j] += cap[j];
        fx(33);
      }
    if (!rescued && k.use && hypot(p.x, p.z + 34) < 3) {
      rescued = true;
      dialogue = 4;
      hp = 100;
      fx(35);
    }
    aim = k.aim && weapon != 3;
    zoom += ((aim ? 1.f : 0.f) - zoom) * .24f;
    yaw += k.rx * (aim ? .022f : .045f);
    pitch = clamp(pitch + k.ry * (aim ? .018f : .036f), -1.35f, 1.35f);
    if (k.x) {
      lamp = !lamp;
      fx(35);
    }
    moveCargo(k);
    if (!bypass) {
      for (auto &c : cargo)
        if (hypot(c.pos.x - plate.x, c.pos.z - plate.z) < .96f &&
            c.pos.y < .52f && carried < 0) {
          bypass = power = true;
          outage = false;
          status("BALLAST LOCKED   /   AUXILIARY POWER");
          break;
        }
    }
    if (k.use && hypot(p.x + 2.8f, p.z - 7) < 1.75 && p.y < 1.5 &&
        !props[0].broken) {
      intel = true;
      k.use = false;
      status("LOG 07   /   WEIGH DOWN THE AMBER PAD");
    }
    if (k.use && hypot(p.x, p.z + 72) < 2 && p.y < 1) {
      k.use = false;
      reserve[1] = max(12, reserve[1]);
      alarm = 0;
      status("SECURITY OVERRIDE   /   BORE RESTOCKED");
    }

    if (k.grip && cool <= 0 && carried < 0) {
      int prev = weapon;
      weapon = 3;
      reload = 0;
      fire();
      weapon = prev;
      cool = .54f;
      k.fire = false;
    }
    if (k.use) {
      int i = nearDoor();
      fx(i >= 0 ? 32 : 35);
      if (i >= 0 && (!doors[i] || abs(p.z - i * 20) > .45))
        doors[i] = !doors[i];
      else if (panel()) {
        power = true;
        outage = false;
        alarm = 0;
      } else if (beacon() && power)
        result = 1;
      else if (callLift())
        goal = onLift(p) ? (goal == 0 ? 4 : 0) : (p.y > 3 ? 4 : 0);
    }
    bool ride = onLift(p) && abs(p.y - lift) < .06;
    lift += clamp(goal - lift, -.045f, .045f);
    if (ride)
      p.y = lift;
    if (k.a && abs(p.y - footing(p)) < .02)
      vy = .165;
    bool low = k.duck || (crouch > .05 && blocked(p + Point{0, 1.72, 0}, .26));
    crouch += clamp(float(low) - crouch, -.1f, .1f);
    bool running =
        k.sprint && !low && !aim && !exhausted && hypot(k.lx, k.ly) > .2;
    stamina = clamp(stamina + (running ? -.34f : .19f), 0.f, 100.f);
    if (!stamina)
      exhausted = true;
    else if (stamina > 25)
      exhausted = false;
    Point delta = travel(k, yaw) * (low       ? .038f
                                    : running ? .145f
                                    : aim     ? .044f
                                              : .088f);
    motionError = hypot(delta.x, delta.z);
    float recover = min(kick, .003f);
    pitch += recover;
    kick -= recover;
    for (Point step : {Point{delta.x, 0, 0}, Point{0, 0, delta.z}}) {
      Point q = p + step;
      if (abs(q.x) > 18 || q.z < -75.6 || q.z > 40 || floorAt(q) > p.y + .12)
        continue;
      if (!cargoAt(q) && !blocked(q + Point{0, .23, 0}, .26) &&
          !blocked(q + Point{0, 1.72f - crouch * .56f, 0}, .26))
        p = q;
    }
    vy -= .011f;
    if (vy > 0 && blocked(p + Point{0, 1.74f - crouch * .56f + vy, 0}, .25))
      vy = 0;
    float f = footing(p);
    p.y += vy;
    if (p.y <= f) {
      if (vy < -.28) {
        hp -= int((-vy - .28f) * 160);
        hurt = .24;
        fx(27);
      }
      p.y = f;
      vy = 0;
    }
    cool -= .01667f;
    hurt -= .01667f;
    if (reload > 0 && k.fire && ammo > 0)
      reload = 0;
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
    if (k.fire && cool <= 0 && reload <= 0) {
      if (ammo || weapon == 3) {
        fire();
        float recoil = (weapon == 0   ? .034f
                        : weapon == 1 ? .104f
                        : weapon == 2 ? .025f
                                      : 0.f) *
                       (aim ? .55f : 1.f);
        kick += recoil;
        pitch -= recoil;
      } else {
        fx(35);
        cool = .36;
      }
    }
    for (auto &g : guards)
      if (g.hp > 0) {
        Point v = p - g.pos;
        float d = hypot(v.x, v.z);
        g.timer -= .01667;
        if (g.stagger > 0) {
          g.stagger -= .01667;
          continue;
        }
        if (running && d < 9) {
          g.search = 2;
          g.target = p;
        }
        g.search = max(0.f, g.search - .01667f);
        if (abs(v.y) > 1.7)
          continue;
        bool clear = d < (alarm > 0 ? 21 : outage && !lamp ? 5 : 13);
        for (float t = .005f; t < 1; t += .09f / max(.09f, d))
          if (blocked(g.pos + v * t + Point{0, 1, 0})) {
            clear = false;
            break;
          }
        if (clear || alarm > 0) {
          g.target = p;
          g.search = 3;
        }
        if (!clear) {
          g.windup = 0;
          if (g.search > 0) {
            Point delta = g.target - g.pos;
            float len = hypot(delta.x, delta.z);
            if (len > .6) {
              Point q = g.pos + delta * (.021f / len);
              q.y = g.pos.y;
              if (!cargoAt(q) && !blocked(q + Point{0, .15, 0}, .3) &&
                  abs(floorAt(q) - q.y) < .1) {
                g.pos = q;
                g.gait += .1f;
              }
            }
          }
          continue;
        }
        if (d > (g.rifleman ? 9 : 2)) {
          g.windup = 0;
          Point q = g.pos + v * (.023f / d);
          q.y = g.pos.y;
          if (!cargoAt(q) && !blocked(q + Point{0, .15, 0}, .3) &&
              abs(floorAt(q) - q.y) < .1) {
            g.pos = q;
            g.gait += .11f;
          }
        } else if (g.timer <= (g.rifleman ? .52f : .28f)) {
          g.windup += .01667f;
          if (g.timer > 0 || g.windup < (g.rifleman ? .52f : .28f))
            continue;
          g.windup = 0;
          g.timer = g.rifleman ? 1.65f : 1.2f;
          if (g.rifleman && !--g.rounds) {
            g.rounds = 3;
            g.timer = 3.2f;
          }
          bearing = atan2(-v.x, -v.z);
          fx(g.rifleman ? 25 : g.pos.z < 0 ? 34 : 27);
          hurt = .24;
          hp -= g.rifleman ? 9 : 12;
          if (hp <= 0)
            result = -1;
        }
      }
  }
  void paint() {
    auto &w = world;
    w.begin(eye(), yaw, pitch, 0x13223d, 0x7189a1,
            lamp     ? 47
            : outage ? 8
                     : 20,
            lamp);
    w.block(plate, 1, .055, 1, 19);
    for (float s : {-1.f, 1.f}) {
      w.block(plate + Point{s * .94f, .056, 0}, .04, .03, 1, -1,
              bypass ? cyan : gold);
      w.block(plate + Point{0, .056, s * .94f}, 1, .03, .04, -1,
              bypass ? cyan : gold);
    }
    w.focal = (records.setup[1] == 1   ? 201
               : records.setup[1] == 2 ? 313
                                       : 240) +
              120 * zoom;
    for (auto &c : cargo) {
      Point q = c.pos - Point{0, .4, 0};
      w.block(q, .4, .8, .4, 19);
      for (float s : {.08f, .62f})
        w.block(q + Point{0, s, 0}, .408, .075, .408, -1, 0xffab39);
    }
    for (auto &g : guards)
      if (g.hp > 0 && g.windup > 0)
        w.orb(g.pos + Point{0, 1.97, 0}, .09, .09, .09, 0xff3923);
    for (int i = -5; i < 5; i++)
      for (int j = -19; j < 10; j++) {
        float x = i * 4, z = j * 4;
        w.quad({x, 0, z + 4}, {x + 4, 0, z + 4}, {x + 4, 0, z}, {x, 0, z},
               j < 5 && (abs(x + 2) < 9 || (j <= -2 && j >= -9 && x > 0)) ? 1
                                                                          : -1,
               0xd5e5f4);
      }
    for (auto &prop : props)
      if (!prop.glass) {
        auto q = prop.pos;
        w.block(q, .69, 1.86, .48, prop.broken ? 17 : 16);
        if (prop.pos.x > 9 || prop.pos.z < -32) {
          w.block(q + Point{0, .85, 0}, .75, .11, .56, 19);
          if (!prop.broken)
            for (int j = -1; j < 2; j++) {
              Point vial = q + Point{j * .32f, 1.86, 0};
              w.block(vial, .1, .42, .1, -1, j == 0 ? gold : cyan);
              w.block(vial + Point{0, .42, 0}, .105, .07, .105, 19);
            }
        }
        if (prop.damage && !prop.broken)
          w.block(q + Point{0, 1.48, 0}, .71, .05, .5, -1, 0xff5119);
      }
    for (int i = 0; i < 8; i++)
      if (!taken[i]) {
        Point a = crates[i];
        w.block(a, .42, .47, .26, 19);
        w.block(a + Point{0, .47, 0}, .3, .06, .07, -1, gold);
      }
    w.pose(scientist, atan2(p.x, p.z + 34));
    crew[0].paint(0, false);
    w.pose({}, 0);
    for (auto b : walls) {
      Point d = b.hi - b.lo;
      if (b.tile >= 34) {
        Point tank = b.lo + d * .5f;
        tank.y = 0;
        if (b.tile == 34) {
          w.block(tank, .52, 2.8, .5, 19);
          w.block(tank + Point{0, .44, 0}, .53, 1.93, .51, -1, 0x215e67);
          w.orb(tank + Point{-.49, 1.58, 0}, .18, .48, .32, 0x9ffbb7);
        } else
          w.block(tank, .53, 2.8, .51, 33);
        w.block(tank + Point{0, 2.8, 0}, .12, 1.2, .12, 19);
        continue;
      }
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
        if (g.rifleman) {
          w.pose(g.pos, atan2(p.x - g.pos.x, p.z - g.pos.z));
          crew[1].paint(g.gait, true);
          w.block({.17, 1.31, .59}, .085, .14, .46, -1, 0x141826);
          if ((g.timer > 1.54 && g.timer <= 1.65 && g.rounds != 3) ||
              g.timer > 3.1)
            w.orb({.17, 1.38, 1.1}, .12, .15, .12, gold);
          w.pose({}, 0);
          continue;
        }
        if (g.pos.z < 0) {
          w.pose(g.pos, atan2(p.x - g.pos.x, p.z - g.pos.z));
          crew[2].paint(g.gait, true);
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
    for (auto [c, u, v, type, fade] : holes) {
      w.opacity = fade;
      w.quad(c - u - v, c + u - v, c + u + v, c - u + v, type);
    }
    w.opacity = 1;
    for (auto &chip : chips) {
      float a = chip.life * 12;
      Point v{cos(a) * .044f, sin(a) * .049f, .025};
      if (chip.blood)
        w.orb(chip.p, .024, .037, .024, 0x9f0915);
      else
        w.quad(chip.p - v, chip.p + v, chip.p + Point{0, .082, .07}, chip.p - v,
               -1, 0xbbeeff);
    }
    for (auto &prop : props)
      if (prop.glass && !prop.broken) {
        Point q = prop.pos, u{1.8, 0, 0}, v{0, 4, 0};
        w.opacity = .27f;
        w.quad(q - u, q + u, q + u + v, q - u + v, World::Pane);
        w.opacity = 1;
        for (float h : {.08f, 2.94f, 3.88f})
          w.block(q + Point{0, h, 0}, 1.8, .037, .02, -1, 0xa9d2df);
        if (prop.damage) {
          Point center = prop.crack;
          center.z = q.z + (p.z > q.z ? .008f : -.008f);
          Point x{.082, 0, 0}, y{0, .082, 0};
          w.quad(center - x - y, center + x - y, center + x + y, center - x + y,
                 World::Impact);
          for (int i = 0; i < 15; i++) {
            Point a = center;
            for (int j = 0; j < 3; j++) {
              float t = i * 2.4f + sin(i + j) * .43f;
              Point b = a + Point{cos(t), sin(t), 0} * (.07f + .045f * (i % 5));
              if (abs(b.x - q.x) > 1.79 || b.y < 0 || b.y > 4)
                break;
              Point n{-.005f * sin(t), .005f * cos(t), 0};
              w.quad(a - n, a + n, b + n, b - n, -1, 0xddeeff);
              a = b;
            }
          }
        }
      }
    // Gun in camera space
    w.eye = {};
    w.cs = w.cp = 1;
    w.sn = w.sp = 0;
    w.focal = 225;
    float x = .24f - .085f * zoom,
          y = (-.29f + .014f * zoom) - (reload > 0 ? .16f : equip * .45f);
    float swing =
        weapon == 3 ? sin(clamp(cool / .44f, 0.f, 1.f) * 3.14159f) : 0;
    w.pose({x - .11f * swing, y + .15f * max(0.f, flash), .66f + .13f * swing},
           0, 0, -swing * 1.18f);
    weapons[weapon].paint(0, false);
    w.pose({}, 0);
    w.present();
    if (carried >= 0)
      label("R2 THROW   /   Y DROP", 320, 220, 1.4, gold);
    else if (pickable() >= 0)
      label("Y LIFT CARGO", 320, 220, 1.4, gold);
    if (hurt > 0) {
      float a = bearing - yaw;
      for (int j = -9; j <= 9; j++)
        oval(320 + 75 * sin(a + .018f * j), 180 - 75 * cos(a + .018f * j), 2, 2,
             0xff3b20);
    }
    if (stamina < 99)
      box(12, 272, stamina, 3, exhausted ? 0xff5240 : cyan);
    if (crouch > .5)
      label("CROUCH", 65, 255, 1.25, gold);
    if (outage && !lamp)
      box(0, 23, 640, 308, ink, 115);
    if (alarm > 0) {
      box(0, 23, 640, 308, 0xff2500, 20 + 13 * sin(elapsed * 6));
      label("SECURITY ALERT  " + num(ceil(alarm)), 320, 66, 1.5, gold);
    } else if (outage)
      label("GRID DOWN   /   RESTORE AT PANEL", 320, 66, 1.4, gold);
    if (flash > 0 && weapon != 3)
      icon(12, 320 + x * w.focal * 1.45f, 180 - (y + .1f) * w.focal * 1.44f,
           weapon == 1 ? 123 : 77);
    if (p.z > 20 && cos(yaw) > 0)
      for (int i = 0; i < 140; i++) {
        float x = fmod(10000 + i * 131.f + elapsed * 27 - yaw * 170, 640.f),
              y = fmod(i * 73.f + elapsed * (40 + i % 55), 360.f);
        box(x, y, 1.5, 2, white, 157);
      }
    if (hurt > 0)
      box(0, 0, 640, 360, 0xff2010, 65);
    for (int i : {-1, 1}) {
      box(320 + i * (aim ? 4 : 7 + kick * 120), 179, 4, 2, white);
      box(319, 180 + i * (aim ? 4 : 7 + kick * 120), 2, 4, white);
    }
    string hint = nearDoor() >= 0 ? "Y   DOOR"
                  : panel()       ? "Y   RESTORE POWER"
                  : beacon()      ? "Y   TRANSMIT"
                  : callLift()    ? "Y   LIFT"
                  : power         ? "NORTH YARD / BEACON"
                                  : "UPSTAIRS / POWER";
    if (p.z < 0)
      hint = dialogue > 0               ? "MEDIC / HEALTH RESTORED"
             : rescued                  ? "MEDIC SAFE   /   RETURN NORTH"
             : hypot(p.x, p.z + 34) < 3 ? "Y   TALK TO SCIENTIST"
                                        : "LAB  /  FIND THE SCIENTIST";
    if (p.x > 9 && p.z < 0)
      hint = "SPECIMEN STORAGE / SOUTH EXIT";
    if (p.z < -39.7)
      hint = taken[7] ? "ARMORY / RETURN NORTH" : "SECURITY / AMMO CACHE";
    if (p.z >= 0 && !power && elapsed < 7)
      hint = "SOUTH LAB   /   POWER ABOVE";
    if (hypot(p.x + 2.8f, p.z - 7) < 1.75 && p.y < 1.5 && !props[0].broken)
      hint = "Y   READ MAINTENANCE LOG";
    if (!power && hypot(p.x - plate.x, p.z - plate.z) < 1.9f)
      hint = "BALLAST   /   PLACE CASE";
    if (p.z < -70 && abs(p.x) < 2)
      hint = "Y   SECURITY OVERRIDE";
    if (messageTime > 0) {
      box(108, 85, 424, 25, ink, 218);
      label(message, 320, 91, 1.4, cyan);
    }
    if (equip > 0)
      for (int i = 0; i < 4; i++) {
        box(211 + 56 * i, 22, 51, 38, i == weapon ? gold : ink, 206);
        icon(8 + i, 236 + 56 * i, 41, 36);
      }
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
