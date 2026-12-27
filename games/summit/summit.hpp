struct Summit : Run {
  float x = 0, v = 0, d = 0, y = 0, vy = 0, speed = 18, boost = 40;
  int route = 0;
  bool alternate = false;
  int hp = 3, grace = 0, score = 0, combo = 0, msg = 0;
  int grabbed = 0, charge = 0;
  bool grind = false, switchRide = false;
  float rotation = 0, tumble = 0, angular = 0, tilt = 0, balance = 0;
  int flights = 0, streak = 0, air = 0, grab = 0, wipe = 0, window = 0;
  string verdict;
  const char *holds[4] = {"", "NOSE", "TAIL", "METHOD"};
  int zone() const { return int(d / 300) % 6; }
  float rail(float z) { return int(z / 152) % 2 ? -3 : 3; }
  int lane(int n) {
    return n == 1 ? 0 : 4 * ((n * 17 + n / 3 + n / 7) % 3 - 1);
  }
  float hill(float z) { return -.24f * z + 1.3f * sin(z * .064f); }
  float bend(float z) { return 4 * sin(z * .042f); }
  void tick(Input k) {
    if (!hp) {
      if (k.action) {
        records.rider ^= 1;
        save();
      }
      if (k.a)
        *this = Summit{};
      return;
    }
    if (k.action && d < 55) {
      records.rider ^= 1;
      fx(40);
      save();
    }
    if (grace)
      grace--;
    if (msg)
      msg--;
    bool rush = k.fire && boost > 0;
    if (rush)
      boost = max(0.f, boost - .65f);
    if (window && !--window)
      streak = 0;
    if (wipe) {
      --wipe;
      k.a = k.jumpHeld = k.use = false;
    }
    float grade = hill(d) - hill(d + 1);
    speed =
        clamp(speed + (grade * (records.setup[6] == 2 ? 33 : 23) + 2.8f +
                       (rush ? 18 : 0) - speed * (zone() == 1 ? .19f : .26f) -
                       (abs(x) > 5 ? 5 : 0)) /
                          60,
              8.f, rush ? 47.f : 36.f);
    v += ((y || wipe ? 0 : k.lx) * (records.rider ? 15 : 13) - v) *
         (zone() == 1 ? .065f : .21f);
    if (k.aim)
      speed = max(9.f, speed - .95f);
    x = clamp(x + v / 60, -5.55f, 5.55f);
    bool onRail = fmod(d, 152.f) > 87 && fmod(d, 152.f) < 111 &&
                  abs(x - rail(d)) < 1.15 && y < 1.25 && vy <= 0 &&
                  abs(tumble) < 25 && !k.a && k.use;
    if (onRail) {
      if (!grind)
        balance = 0;
      balance = balance * 1.025f + .015f * sin(d) + k.lx * .05f;
      if (abs(balance) > 1) {
        onRail = false;
        vy = 4;
        y = .1;
        v = copysign(6.f, balance);
        fx(42);
      }
    }
    if (onRail) {
      y = vy = 0;
      if (!grind)
        fx(43);
      x = rail(d);
      v = 0;
      score += zone() == 4 ? 12 : 5;
      boost = min(100.f, boost + .4f);
    }
    grind = onRail;
    int old = int(d / 19);
    d += speed / 60;
    if (k.jumpHeld && !y && !wipe)
      charge = min(32, charge + 1);
    if ((k.a || charge) && !k.jumpHeld && !y) {
      vy = (records.rider ? 8.5f : 9.f) + charge * .13f;
      angular = k.lx * charge * .22f;
      tilt = k.ly * charge * .22f;
      grind = false;
      charge = 0;
      fx(40);
    }
    if (y > 0 || vy > 0) {
      charge = 0;
      air++;
      angular += (k.lx * (records.setup[6] == 1 ? 18 : 14) - angular) * .21f;
      tilt += (k.ly * (records.setup[6] == 1 ? 16 : 12) - tilt) * .21f;
      rotation += angular;
      tumble += tilt;
      grab = k.grip                           ? 3
             : k.squareHeld                   ? 1
             : (k.b || k.hand && !k.jumpHeld) ? 2
                                              : 0;
      if (grab)
        grabbed++;
    }
    y += (vy -= .38f) / 60;
    if (y <= 0) {
      if (air) {
        int half = lround(rotation / 180), loops = lround(tumble / 360);
        float miss = max(abs(rotation - half * 180), abs(tumble - loops * 360));
        combo = abs(half) + 2 * abs(loops) + (grabbed >= 8);
        if (grab || miss > 52) {
          verdict = "BAIL";
          wipe = 23;
          speed *= .47f;
          streak = 0;
          fx(42);
        } else {
          if (half % 2)
            switchRide = !switchRide;
          if (combo) {
            streak = min(6, streak + 1);
            window = 165;
            flights++;
            int points =
                (combo * 240 + grabbed * 8) * streak * (miss < 16 ? 2 : 1);
            verdict = string(miss < 16 ? "PERFECT " : "LANDED ") + num(points) +
                      "  X" + num(streak);
            score += points;
            boost = min(100.f, boost + combo * 12);
            fx(51);
          } else
            verdict = "TOUCHDOWN";
        }
        msg = 55;
        rotation = tumble = angular = tilt = 0;
        grab = grabbed = air = combo = 0;
      }
      y = vy = 0;
    }
    records.metres = max(records.metres, int(d));
    records.score = max(records.score, score);
    int n = int(d / 19);
    if (n != old && n % 4 == 1) {
      alternate = abs(x - (lane(n) <= 0 ? 4 : -4)) < 1.6f;
      if (alternate) {
        boost = min(100.f, boost + 14);
        score += 250;
        route++;
        fx(51);
      }
    }
    if (n != old && n % 4 == 3)
      alternate = false;
    if (n != old && abs(x - lane(n)) < 1.65) {
      if (n % 4 == 1 && !y) {
        vy = zone() == 3 ? 19 : 15;
        y = .15;
        fx(40);
      } else if (n % 2 == 0 && y < 1.7) {
        boost = min(100.f, boost + 24);
        score += zone() == 5 ? 400 : 150;
        fx(51);
      } else if (n % 4 == 3 && y < 1.4 && !grace) {
        hp--;
        grace = 65;
        speed = 7;
        fx(42);
      }
    }
    if (n != old && n > 10 && n % 4 == 3 &&
        abs(x + lane(n) + (lane(n) == 0 ? 4 : 0)) < 1.65 && y < 1.4 && !grace) {
      hp--;
      grace = 65;
      speed = 7;
      fx(42);
    }
  }
#include "rider.hpp"
  void paint() {
    auto &w = world;
    auto p = [&](float a, float z) {
      return Point{a + bend(z) - bend(d), hill(z) - hill(d), z - d};
    };
    Color skies[] = {0x1848b9, 0x248090, 0x381b67,
                     0x374985, 0x437491, 0x160f44};
    Color floors[] = {0xe1f4ff, 0x85dbe8, 0xbcb7ef,
                      0xb9d2f1, 0xe9d9fa, 0x8278d3};
    w.begin({x * .82f, 2.6f + y * .85f, -5}, 0, .32, skies[zone()],
            zone() == 5   ? 0x874194
            : zone() == 2 ? 0xfa9f92
                          : 0xc6edff,
            120);
    w.focal = 235 - speed;
    for (int i = int(d / 4) - 2; i < int(d / 4) + 30; i++) {
      float z = i * 4;
      for (int s : {-1, 1}) {
        w.quad(p(0, z), p(8 * s, z), p(8 * s, z + 4), p(0, z + 4), World::Snow,
               mix(floors[zone()], white, i % 2 ? .13f : 0.f));
        w.quad(p(8 * s, z), p(26 * s, z) + Point{0, 7, 0},
               p(26 * s, z + 4) + Point{0, 7, 0}, p(8 * s, z + 4), -1,
               0x99bce6);
        w.block(p(8 * s, z), .09, 1, .09, -1, i % 3 ? 0xff3472 : ink);
        if (i % 2) {
          Point a = p(s * (10 + abs(i % 5)), z);
          if (zone() == 3) {
            w.block(a, 3, 12 + 6 * cos(i), 4, -1, 0x76c6fc, .45);
            w.block(a, 1, 8, 3, -1, 0xe3fcff, .15);
          } else if (zone() == 4) {
            w.block(a, .23, 10, .23, -1, ink);
            w.block(a + Point{0, 9, 0}, 3, .36, .3, -1, 0xffc024);
            w.block(a + Point{0, 9.3, 0}, .09, .1, 5, -1, ink);
            Point chair = a + Point{0, 6.4f, 4 * sin(elapsed + i)};
            w.block(chair, .07, 2.9, .07, -1, ink);
            w.block(chair, .92, .26, .55, -1, 0xff2266);
          } else if (zone() == 2 || zone() == 5) {
            w.block(a, 1.8, 3.4, 1.7, 6);
            w.block(a + Point{0, 3.4, 0}, 2.3, 2.5, 2.3, -1, 0x465691, .08f);
            for (int j = -1; j <= 1; j++)
              w.block(a + Point{-s * 1.82f, 1.5f, j * .95f}, .04, .86, .27, -1,
                      0xffbb50);
          } else {
            w.block(a, .26, 2, .26, 6);
            for (int j = 0; j < 3; j++) {
              float size = 2 - j * .35f;
              w.block(a + Point{0, 1 + j * 1.5f, 0}, size, 3, size, -1,
                      zone() ? 0x4680aa : 0x126969, .04);
              w.block(a + Point{0, 1.48f + j * 1.5f, 0}, size * .88f, 2.6,
                      size * .88f, -1, white, .03);
            }
          }
        }
        if (i % 6 == 0) {
          Point ridge = p(s * 34, z);
          w.block(ridge, 17, 23 + 8 * sin(i), 17, -1, 0x8698c1, .03);
          w.block(ridge + Point{0, 13 + 5 * sin(float(i)), 0}, 8,
                  11 + 3 * sin(i), 8, -1, white, .03);
        }
      }
    }
    for (int n = max(1, int(d / 19)); n < d / 19 + 7; n++) {
      auto a = p(lane(n), 19 * n);
      if (n % 4 == 1) {
        Point alt = p(lane(n) <= 0 ? 4 : -4, 19 * n);
        for (float s : {-1.f, 1.f}) {
          w.block(alt + Point{s * 1.65f, 0, 0}, .1, 3, .12, -1, cyan);
          w.block(alt + Point{s * 1.65f, 2.7, 0}, .35, .45, .35, -1, gold);
        }
        w.block(alt + Point{0, 3, 0}, 1.75, .14, .16, -1, cyan);
        w.quad(a + Point{-1.65f, 1, -4}, a + Point{1.65f, 1, -4},
               a + Point{1.65f, 1, 0}, a + Point{-1.65f, 1, 0}, -1, 0xff4fa0);
        w.block(a, 1.65, 1, .1, -1, 0xff4fa0);
      } else if (n % 2 == 0) {
        w.pose(a + Point{0, 1, 0}, elapsed * 4, .785);
        w.block({0, -.45, 0}, .45, .9, .15, -1, 0xffad00);
        w.pose({}, 0);
      } else {
        auto gate = [&](Point b) {
          w.block(b, 1.55, 1.35, .35, -1, 0x282245);
          for (int j = -1; j <= 1; j++)
            w.block(b + Point{float(j), .4, -.36}, .28, .55, .04, -1, 0xff492e);
        };
        gate(a);
        if (n > 10)
          gate(p(lane(n) ? -lane(n) : -4, n * 19));
      }
    }
    for (int i = int(d / 152); i <= int(d / 152) + 1; i++) {
      float start = i * 152 + 87;
      for (int j = 0; j < 24; j++) {
        Point q = p(rail(start), start + j);
        w.block(q + Point{0, .65f, 0}, .14, .12, .61, -1, cyan);
        if (j % 4 == 0)
          w.block(q, .1, .65, .1, -1, ink);
      }
    }

    w.opacity = .44;
    w.orb({x, .06, 0}, .53, .026, 1.1, 0x536484);
    w.opacity = 1;
    float tuck = grab ? .32f : charge * .009f;
    w.pose({x, (grind ? .75f : y) + .15f, 0},
           .37f + v * .035f + rotation * .017453f + (switchRide ? 3.14159f : 0),
           -v * .018f + (grind ? balance * .55f : 0) + wipe * .13f,
           hill(d) - hill(d + 1) + tumble * .017453f);
    rider(w, tuck);
    w.pose({}, 0);
    if (!y && abs(v) > 2) {
      for (int j = 0; j < 22; j++) {
        float age = fmod(elapsed * 2 + j * .17f, 1.f);
        w.orb(p(x - v * age * .16f, d - 1 - age * 2) +
                  Point{0, age * (1 - age) * 2, 0},
              .04, .055, .05, white);
      }
    }
    w.present();
    for (int j = 0; j < 65; j++) {
      float age = fmod(elapsed * (.45f + speed * .014f) + j * .431f, 1.f);
      float xx = fmod(720 + float(j * 103) - v * age * 3, 670.f) - 15;
      box(xx, age * 360, 1 + age, 1 + age * 3, white, 150);
    }
    const char *areas[] = {"TIMBER RUN",  "ICE SHELF", "ALPINE VILLAGE",
                           "GLACIER CUT", "LIFT PARK", "NEON RIDGE"};
    label(areas[zone()], 320, 304, 1.45, ink);
    if (air) {
      box(169, 79, 302, 39, ink, 192);
      turbo(string(holds[grab]) + "  " + num(abs(int(rotation))) + " SPIN   " +
                num(abs(int(tumble))) + " FLIP",
            320, 84, 1.65, gold);
      label(num(air * 100 / 60) + " CS AIR   /   RELEASE TO LAND", 320, 103,
            1.22, white);
    }
    if (grind) {
      box(258, 107, 124, 6, ink);
      box(317 + balance * 58, 104, 6, 12, gold);
    }
    if (d < 55 || !hp)
      label(records.rider ? "R1   NOVA   /   CARVE" : "R1   FLINT   /   AIR",
            320, 16, 1.4, white);
    if (alternate)
      turbo("GATE +250", 320, 145, 2, cyan);
    if (switchRide)
      turbo("SWITCH", 85, 80, 1.45, ink);
    if (charge)
      box(280, 105, charge * 2, 4, gold);
    if (grind)
      turbo("RAIL SLIDE", 320, 130, 2.4, gold);
    if (!hp)
      label("RECORD  " + num(records.metres) + " M   /   " +
                num(records.score) + " PTS",
            320, 235, 1.6, ink);
    box(12, 30, 173, 42, ink, 215);
    turbo(num(int(d)) + " M  //  " + num(score), 98, 37, 1.8, gold);
    box(18, 61, max(0.f, boost) * 1.55, 6, 0xff3289);
    turbo(num(speed * 3.6) + " KM/H", 551, 36, 2, ink);
    for (int i = 0; i < hp; i++)
      box(516 + i * 28, 60, 23, 7, 0xff2270);
    if (!hp) {
      box(140, 115, 360, 110, ink, 235);
      turbo("WIPEOUT", 320, 134, 4, gold);
      label(num(flights) + " TRICKS   " + num(route) + " GATES", 320, 174, 1.4,
            cyan);
      label("A DROP AGAIN", 320, 198, 1.6);
    } else if (msg && !air)
      turbo(verdict, 320, 92, 2.3, 0x92205e);
  }
};
