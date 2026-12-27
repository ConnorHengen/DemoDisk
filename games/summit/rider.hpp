// Articulate limbs in board space, then apply the board's rotation once.
void rider(World &w, float tuck) {
  auto link = [&](Point a, Point b, float radius, Color color) {
    Point axis = b - a;
    float length = sqrt(axis.x * axis.x + axis.y * axis.y + axis.z * axis.z);
    if (length < .001)
      return;
    Point u = abs(axis.y) > .9f * length ? Point{1, 0, 0} : Point{0, 1, 0};
    auto cross = [](Point p, Point q) {
      return Point{p.y * q.z - p.z * q.y, p.z * q.x - p.x * q.z,
                   p.x * q.y - p.y * q.x};
    };
    u = cross(axis, u);
    u = u * (radius / sqrt(u.x * u.x + u.y * u.y + u.z * u.z));
    Point v = cross(axis, u) * (1 / length);
    for (int i = 0; i < 7; i++) {
      float angle = i * .897598f;
      Point m = u * cos(angle) + v * sin(angle),
            n = u * cos(angle + .897598f) + v * sin(angle + .897598f);
      w.quad(a + m, a + n, b + n, b + m, -1,
             mix(color, ink, .19f + .18f * cos(angle)));
    }
  };
  Color jacket = grace % 6 > 2   ? white
                 : records.rider ? 0x08baad
                                 : 0xff5226,
        pants = 0x25214a;
  Point hip{-.09f, .72f - tuck, 0},
      chest = hip + Point{.12f + tuck * .45f, .32f, 0};
  w.block({}, .2, .065, 1, -1, 0xf71b6d);
  for (float s : {-1.f, 1.f}) {
    w.orb({0, .065f, s * .94f}, .2, .06, .23, 0xf71b6d);
    w.block({0, .064f, s * .76f}, .2, .01, .06, -1, gold);
    Point boot{0, .16f, s * .38f},
        knee{.16f + tuck * .46f, .47f - tuck * .56f, s * .41f};
    w.orb(boot, .24, .13, .13, ink);
    link(boot, knee, .129, pants);
    link(knee, hip, .16, pants);
    w.orb(knee, .16, .16, .16, pants);
    Point shoulder = chest + Point{0, .04f, s * .235f};
    bool holding = grab && (grab == 1 ? s > 0 : s < 0);
    Point hand =
        holding ? Point{grab == 3 ? -.19f : .19f, .1f,
                        s * (grab == 3 ? .22f : .72f)}
                : shoulder + Point{s * .32f, -.16f + s * v * .018f, s * .51f};
    Point elbow = (shoulder + hand) * .5f + Point{.11f, -.11f, 0};
    link(shoulder, elbow, .12, jacket);
    link(elbow, hand, .104, jacket);
    w.orb(elbow, .126, .126, .126, jacket);
    w.orb(hand, .115, .125, .115, ink);
  }
  w.orb(chest, .24, .35, .35, jacket);
  w.orb(chest + Point{-.15, 0, -.17}, .15, .26, .18, 0x191b39);
  Point head = chest + Point{.05, .41, .05};
  w.orb(head, .224, .257, .238, pants);
  w.orb(head + Point{0, .06, 0}, .238, .23, .24,
        records.rider ? 0xff459a : 0xffbb32);
  w.orb(head + Point{.12, 0, .12}, .165, .088, .178, cyan);
}
