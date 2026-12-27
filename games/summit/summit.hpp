struct Summit : Run {
  float x = 0, v = 0, d = 0, y = 0, vy = 0, speed = 18, boost = 40;
  int hp = 3, grace = 0, score = 0, spin = 0, combo = 0, msg = 0;
  int grabbed = 0, charge = 0;
  bool flip = false, grind = false;
  int zone() const { return int(d / 380) % 3; }
  float rail(float z) { return int(z / 152) % 2 ? -3 : 3; }
  int lane(int n) {
    return n == 1 ? 0 : 4 * ((n * 17 + n / 3 + n / 7) % 3 - 1);
  }
  float hill(float z) { return -.24f * z + 1.3f * sin(z * .064f); }
  float bend(float z) { return 4 * sin(z * .042f); }
  void tick(Input k) {
    if (!hp) {
      if (k.a)
        *this = Summit{};
      return;
    }
    if (grace)
      grace--;
    if (msg)
      msg--;
    bool rush = k.fire && boost > 0;
    if (rush)
      boost -= .65f;
    speed += (18 + min(16.f, d / 100) + (rush ? 12 : 0) - speed) * .055;
    v += (k.lx * 13 - v) * (zone() == 1 ? .065f : .21f);
    if (k.aim)
      speed = max(9.f, speed - .95f);
    x = clamp(x + v / 60, -5.55f, 5.55f);
    bool onRail = fmod(d, 152.f) > 87 && fmod(d, 152.f) < 111 &&
                  abs(x - rail(d)) < 1.15 && y < 1.25 && vy <= 0 && !spin &&
                  !k.a && k.use;
    if (onRail) {
      y = vy = 0;
      if (!grind)
        fx(43);
      x = rail(d);
      v = 0;
      score += 5;
      boost = min(100.f, boost + .4f);
    }
    grind = onRail;
    int old = int(d / 19);
    d += speed / 60;
    if (k.jumpHeld && !y)
      charge = min(32, charge + 1);
    if ((k.a || charge) && !k.jumpHeld && !y) {
      vy = 9 + charge * .13f;
      charge = 0;
      fx(40);
    }
    if (y > 0) {
      charge = 0;
      if (k.grip)
        grabbed++;
    }
    if (y && !spin && (k.b || k.x)) {
      spin = 28;
      flip = k.x;
      fx(41);
    }
    if (spin && !--spin)
      combo++;
    y += (vy -= .38f) / 60;
    if (y <= 0) {
      if (grabbed >= 10 && !k.grip && spin <= 6) {
        score += grabbed * 8;
        combo++;
      }
      grabbed = 0;
      if (spin > 6 || k.grip && combo) {
        combo = 0;
        speed *= .45;
        fx(42);
      }
      if (combo) {
        score += 500 * combo * combo;
        boost = min(100.f, boost + 25 * combo);
        msg = 70;
        fx(51);
      }
      spin = combo = 0;
      y = vy = 0;
    }
    records.metres = max(records.metres, int(d));
    records.score = max(records.score, score);
    int n = int(d / 19);
    if (n != old && abs(x - lane(n)) < 1.65) {
      if (n % 4 == 1 && !y) {
        vy = 15;
        y = .15;
        fx(40);
      } else if (n % 2 == 0 && y < 1.7) {
        boost = min(100.f, boost + 24);
        score += 150;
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
  void paint() {
    auto &w = world;
    auto p = [&](float a, float z) {
      return Point{a + bend(z) - bend(d), hill(z) - hill(d), z - d};
    };
    Color skies[] = {0x1848b9, 0x248090, 0x381b67};
    Color floors[] = {0xe1f4ff, 0x85dbe8, 0xbcb7ef};
    w.begin({x * .82f, 2.6f + y * .85f, -5}, 0, .32, skies[zone()],
            zone() == 2 ? 0xfa9f92 : 0xc6edff, 120);
    w.focal = 235 - speed;
    for (int i = int(d / 4) - 2; i < int(d / 4) + 30; i++) {
      float z = i * 4;
      for (int s : {-1, 1}) {
        w.quad(p(0, z), p(8 * s, z), p(8 * s, z + 4), p(0, z + 4), -1,
               mix(floors[zone()], white, i % 2 ? .13f : 0.f));
        w.quad(p(8 * s, z), p(26 * s, z) + Point{0, 7, 0},
               p(26 * s, z + 4) + Point{0, 7, 0}, p(8 * s, z + 4), -1,
               0x99bce6);
        w.block(p(8 * s, z), .09, 1, .09, -1, i % 3 ? 0xff3472 : ink);
        if (i % 2) {
          Point a = p(s * (10 + abs(i % 5)), z);
          w.block(a, 2, 6, 2, -1, 0x135476, .04);
          w.block(a + Point{0, 2, 0}, 1.65, 4.5, 1.65, -1, white, .03);
        }
        if (i % 6 == 0)
          w.block(p(s * 31, z), 14, 22 + 9 * sin(i), 14, -1, 0xa9c5ec, .05);
      }
    }
    for (int n = max(1, int(d / 19)); n < d / 19 + 7; n++) {
      auto a = p(lane(n), 19 * n);
      if (n % 4 == 1) {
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

    float t = spin * .2244f;
    w.pose({x, (grind ? .75f : y) + .15f, 0}, .37 + v * .035 + (flip ? 0 : t),
           -v * .018, .23 + (flip ? t : 0));
    if (charge)
      box(280, 105, charge * 2, 4, gold);
    w.block({}, .23, .085, 1, -1, 0xff2079);
    for (int s : {-1, 1}) {
      w.block({0, .08f, s * .31f}, .19, .61, .17, -1, 0x242148, .72);
      w.orb({s * .37f, .99f, s * .19f}, .29, .135, .14, 0xff5221);
      w.orb({s * .57f, .86f, s * .24f}, .12, .13, .14, ink);
    }
    w.block({0, .57, 0}, .32, .61, .26, -1, grace % 6 > 2 ? white : 0xff5420,
            .88);
    w.block({0, .66, -.28}, .19, .39, .08, -1, 0x1a2154);
    w.orb({0, 1.34, 0}, .26, .26, .26, 0x242148);
    w.block({0, 1.31, -.23}, .23, .085, .04, -1, cyan);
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
    const char *areas[] = {"TIMBER RUN", "ICE SHELF", "NEON RIDGE"};
    label(areas[zone()], 320, 304, 1.45, ink);
    if (grabbed)
      turbo("METHOD  +" + num(grabbed * 8), 320, 118, 1.8, ink);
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
      label("A DROP AGAIN", 320, 192, 2);
    } else if (spin || msg || combo)
      turbo(spin    ? (flip ? "FRONT FLIP" : "ORBIT 360")
            : combo ? "CHAIN X" + num(combo)
                    : "STOMPED!",
            320, 92, 2.8, 0x92205e);
  }
};
