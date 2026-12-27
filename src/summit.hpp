struct Summit : Run {
  float x = 0, v = 0, d = 0, y = 0, vy = 0, speed = 18, boost = 40;
  int hp = 3, grace = 0, score = 0, spin = 0, combo = 0, msg = 0;
  bool flip = false;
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
    v += (k.lx * 13 - v) * .21;
    x = clamp(x + v / 60, -5.55f, 5.55f);
    int old = int(d / 19);
    d += speed / 60;
    if (k.a && !y) {
      vy = 9;
      fx(0);
    }
    if (y && !spin && (k.b || k.x)) {
      spin = 28;
      flip = k.x;
      fx(1);
    }
    if (spin && !--spin)
      combo++;
    y += (vy -= .38f) / 60;
    if (y <= 0) {
      if (spin > 6) {
        combo = 0;
        speed *= .45;
        fx(3);
      }
      if (combo) {
        score += 500 * combo * combo;
        boost = min(100.f, boost + 25 * combo);
        msg = 70;
        pickupSound();
      }
      spin = combo = 0;
      y = vy = 0;
    }
    int n = int(d / 19);
    if (n != old && abs(x - lane(n)) < 1.65) {
      if (n % 4 == 1 && !y) {
        vy = 15;
        y = .15;
        fx(0);
      } else if (n % 2 == 0 && y < 1.7) {
        boost = min(100.f, boost + 24);
        score += 150;
        pickupSound();
      } else if (n % 4 == 3 && y < 1.4 && !grace) {
        hp--;
        grace = 65;
        speed = 7;
        fx(6);
      }
    }
    if (n != old && n > 10 && n % 4 == 3 &&
        abs(x + lane(n) + (lane(n) == 0 ? 4 : 0)) < 1.65 && y < 1.4 && !grace) {
      hp--;
      grace = 65;
      speed = 7;
      fx(6);
    }
  }
  void paint() {
    auto &w = world;
    auto p = [&](float a, float z) {
      return Point{a + bend(z) - bend(d), hill(z) - hill(d), z - d};
    };
    w.begin({x * .82f, 2.6f + y * .85f, -5}, 0, .32, 0x1848b9, 0xc6edff, 120);
    w.focal = 235 - speed;
    for (int i = int(d / 4) - 2; i < int(d / 4) + 30; i++) {
      float z = i * 4;
      for (int s : {-1, 1}) {
        w.quad(p(0, z), p(8 * s, z), p(8 * s, z + 4), p(0, z + 4), -1,
               i % 2 ? 0xe1f4ff : 0xd8edff);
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
    float t = spin * .2244f;
    w.pose({x, y + .15f, 0}, .37 + v * .035 + (flip ? 0 : t), -v * .018,
           .23 + (flip ? t : 0));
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
    w.present();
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
