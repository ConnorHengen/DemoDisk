#pragma once
// Circuit coordinates are metres. The centreline is used for collision,
// ranking and AI lookahead. The driver steers in world space.
struct Race : Run {
  enum Screen { Home, Garage, Tracks, Driving, Results } screen = Home;
  struct Model {
    string make, name, type;
    Color paint;
    float power, limit, grip, length, roof;
  };
  Model models[4] = {
      {"KAZE", "SX-7", "TURBO COUPE", 0x229bee, 13, 60, 9, 2.16, 1.33},
      {"VESPER", "V12 R", "SUPERCAR", 0xf54020, 16, 72, 7, 2.3, 1.18},
      {"NORD", "AX4", "RALLY HATCH", 0xffba12, 11, 54, 12, 1.91, 1.58},
      {"CALDER", "RUSH", "MUSCLE", 0x64e4ad, 15, 65, 6, 2.48, 1.43}};
  string names[3] = {"PORT AZURE", "HIGHLINE", "NIGHT SHIFT"};
  static constexpr int N = 160;
  static constexpr float dt = 1.f / 60;
  struct Auto {
    Point p{}, v{};
    int gear = 1;
    float rpm = 950, shift = 0;
    float yaw = 0, steer = 0, speed = 0, damage = 0, spin = 0, body = 0,
          vertical = 0, roll = 0, pitch = 0, wheel[4] = {};
    int segment = 0, progress = 0, id = 0;
    bool brake = false, done = false;
  };
  Auto cars[4];
  Point path[N], normal[N];
  int model = 0, track = 0, rank = 1;
  float chaseHeight = 0, chaseDistance = 6.6f, time = 0, camera = 0, spin = 0,
        impact = 0;
  float cooldown[12] = {}, boost = 0;
  Point item(int i) const { return edge(7 + i * 13, (i % 3 - 1) * 4.5f); }
  Race() { build(); }
  static float dot(Point a, Point b) { return a.x * b.x + a.z * b.z; }
  static float len(Point v) { return hypot(v.x, v.z); }
  static Point forward(float a) { return {sin(a), 0, cos(a)}; }
  static float angle(float a) { return atan2(sin(a), cos(a)); }
  float elevation(Point p) const {
    return (track == 1 ? 6.f : 2.8f) * sin(.032f * p.x) * cos(.024f * p.z) +
           .08f * sin(p.z * .39f + p.x * .43f);
  }
  void configure() {
    const Color stock[] = {0x229bee, 0xf54020, 0xffba12, 0x64e4ad};
    const Color paint[] = {stock[model], 0xeaeaff, 0x9aff17,
                           0x8833dd,     0x272335, 0xff6b1a};
    models[model].paint = paint[clamp(records.paint[model], 0, 5)];
  }
  void build() {
    for (int i = 0; i < N; i++) {
      float a = i * 6.2831853f / N;
      if (track == 0)
        path[i] = {118 * cos(a) + 14 * cos(3 * a), 0,
                   94 * sin(a) - 9 * sin(3 * a)};
      if (track == 1)
        path[i] = {98 * cos(a) + 30 * sin(2 * a) + 13 * cos(4 * a), 0,
                   135 * sin(a) + 10 * sin(3 * a)};
      if (track == 2)
        path[i] = {130 * cos(a), 0,
                   92 * sin(a) + 32 * sin(3 * a) + 15 * cos(2 * a)};
    }
    for (int i = 0; i < N; i++) {
      Point t = path[(i + 1) % N] - path[(i + N - 1) % N];
      normal[i] = {t.z / len(t), 0, -t.x / len(t)};
    }
  }
  Point edge(int i, float offset) const {
    i = (i + N) % N;
    Point q = path[i] + normal[i] * offset;
    q.y = elevation(q);
    return q;
  }
  bool career = false, burning = false, drafting = false;
  int eventId = 0, purse = 0;
  const char *events[8] = {"FIRST LIGHT", "NIGHT SHIFT", "HAIRPIN",
                           "SPEED LINE",  "SIDEWAYS",    "CROSS TOWN",
                           "HEADLINER",   "LAST CALL"};
  int laps() const { return career && eventId % 2 == 0 ? 1 : 2; }
  int requiredRank() const { return eventId < 3 ? 3 : eventId < 6 ? 2 : 1; }
  int driftGoal() const { return eventId == 4 ? 450 : eventId == 6 ? 800 : 0; }
  int viewMode = 0;
  float look = 0;
  bool rear = false;
  float squeal = 0;
  int drift = 0, banked = 0;
  struct Mark {
    Point start, end;
  };
  vector<Mark> rubber;

  bool lastKit = false;
  void start() {
    drift = banked = purse = 0;
    rubber.clear();
    burning = drafting = false;
    build();
    fill_n(cooldown, 12, 0);
    boost = 1.5;
    time = -3;
    screen = Driving;
    rank = 1;
    for (int j = 0; j < 4; j++) {
      auto &c = cars[j];
      c = {};
      c.id = (model + j) % 4;
      c.segment = N - 4 + j;
      c.progress = j - 4;
      c.p = edge(c.segment, j % 2 ? 2 : -2);
      c.yaw = atan2(-normal[c.segment].z, normal[c.segment].x);
      c.body = c.p.y;
    }
    camera = cars[0].yaw;
    chaseHeight = cars[0].body + 2.8f;
    chaseDistance = 6.6f;
  }
  void suspension(Auto &c, float accel, float lateral) {
    Point f = forward(c.yaw), r = {f.z, 0, -f.x};
    float sum = 0;
    for (int j = 0; j < 4; j++) {
      Point tire =
          c.p + r * (j % 2 ? .89f : -.89f) + f * (j >= 2 ? 1.33f : -1.33f);
      float floor = elevation(tire);
      c.wheel[j] = floor;
      sum += clamp((floor - c.body) * 95 - 13 * c.vertical, -9.81f, 36.f);
    }
    c.vertical += sum * .25f * dt;
    c.body += c.vertical * dt;
    float mean = 0;
    for (float h : c.wheel)
      mean += .25f * h;
    float limited = clamp(c.body, mean - .105f, mean + .16f);
    if (limited != c.body)
      c.vertical = 0;
    c.body = limited;
    auto h = c.wheel;
    c.roll +=
        ((h[1] + h[3] - h[0] - h[2]) * .28f - lateral * .003f - c.roll) * .16f;
    c.pitch +=
        ((h[2] + h[3] - h[0] - h[1]) * .188f - accel * .0025f - c.pitch) * .16f;
  }
  void crash(Auto &c, float velocity) {
    if (velocity < 2)
      return;
    c.damage = min(100.f, c.damage + velocity * .9f);
    if (&c == cars && impact <= 0) {
      fx(6);
      impact = .4;
    }
  }
  void contact(Auto &c) {
    int best = 0;
    float dist = 1e8;
    Point closest{};
    for (int i = 0; i < N; i++) {
      Point d = path[(i + 1) % N] - path[i];
      Point q =
          path[i] + d * clamp(dot(c.p - path[i], d) / dot(d, d), 0.f, 1.f);
      float r = dot(c.p - q, c.p - q);
      if (r < dist) {
        best = i;
        dist = r;
        closest = q;
      }
    }
    int delta = (best - c.segment + N + N / 2) % N - N / 2;
    c.progress += delta;
    c.segment = best;
    if (dist > 64) {
      Point n = (c.p - closest) * (1 / sqrt(dist));
      n.y = 0;
      float outward = max(0.f, dot(c.v, n));
      c.p = closest + n * 8;
      c.v = c.v - n * (1.3f * outward);
      crash(c, outward);
    }
    c.p.y = elevation(c.p);
  }
  void drive(Auto &c, float gas, float brake, float steer, bool slide = false) {
    auto &m = models[c.id];
    Point f = forward(c.yaw), right{f.z, 0, -f.x};
    float speed = dot(c.v, f), side = dot(c.v, right);
    c.steer += (steer - c.steer) * .15f;
    float turn = c.steer * .53f / (1 + abs(speed) * .054f);
    float yawRate = clamp(speed * tan(turn) / 2.65f, -1.55f, 1.55f);
    float band = m.limit / 6.f;
    int targetGear = clamp(1 + int(max(0.f, speed) / band), 1, 6);
    c.shift = max(0.f, c.shift - dt);
    if ((&c != cars || records.setup[5] != 1) && targetGear != c.gear &&
        !c.shift &&
        (targetGear > c.gear || speed < (c.gear - 1) * band - 1.4f)) {
      c.gear = targetGear;
      c.shift = .13f;
      if (&c == cars)
        fx(38);
    }
    c.rpm =
        clamp(950 + max(0.f, speed) * 6700 / (band * c.gear), 950.f, 8000.f);
    float accel =
        gas * (speed < -.4f
                   ? 24
                   : m.power *
                         (c.id == model && records.tune[model] == 1 ? 1.16f
                                                                    : 1.f) *
                         (1 - c.damage * .005f)) -
        brake * (speed > .4f ? 26 : 7);
    if (&c == cars && records.setup[5] == 1 && accel > 0) {
      if (c.rpm > 7750)
        accel = -4;
      else
        accel *= clamp((c.rpm - 850) / 2800, .42f, 1.1f);
    }
    if (c.shift && accel > 0)
      accel *= .35f;
    c.brake = brake > .05;
    if (slide)
      accel -= speed * .6f;
    accel -= speed * (.03f + abs(speed) * m.power / (m.limit * m.limit));
    if (&c == cars && gas > .2)
      accel += gas * (records.engines[model] * 1.4f + (drafting ? 3 : 0));
    bool nitro = &c == cars && burning && gas > .2;
    if (nitro)
      accel += 17;
    float longitudinal =
        clamp(speed + accel * dt, -13.f, m.limit + (nitro ? 15.f : 0.f));
    if (!gas && !brake)
      longitudinal *= .993;
    c.yaw += yawRate * dt;
    // Integrate longitudinal drive and lateral tyre friction separately.
    c.v =
        f * longitudinal +
        right *
            (side *
             max(0.f,
                 1 - dt * (slide ? 1.7f
                                 : m.grip *
                                       (c.id == model
                                            ? (records.tune[model] == 2 ? 1.25f
                                               : records.tune[model] == 1 ? .86f
                                                                          : 1.f)
                                            : 1.f))));
    c.p = c.p + c.v * dt;
    contact(c);
    c.speed = dot(c.v, forward(c.yaw));
    c.spin += c.speed * dt / .36f;
    suspension(c, accel, yawRate * speed);
    if (&c == cars && abs(side) > 5 && squeal <= 0) {
      fx(7);
      squeal = .75f;
    }
  }
  void pilot(Auto &c, int j) {
    int ahead = 3 + int(abs(c.speed) / 12);
    Point q = edge(c.segment + ahead, (j - 1.5f) * 1.7f);
    float error = angle(atan2(q.x - c.p.x, q.z - c.p.z) - c.yaw);
    float target = 27 + j * 1.6f - min(15.f, abs(error) * 22);
    drive(c, c.speed<target, c.speed> target + 2,
          clamp(error * 2.4f, -1.f, 1.f));
  }
  void tick(Input k) {
    spin += dt * .78f;
    if (screen == Home) {
      if (k.step || k.use) {
        career = !career;
        fx(38);
      }
      if (k.a)
        screen = Garage;
      return;
    }
    if (screen == Garage) {
      if (k.action && records.cash >= 500 && records.engines[model] < 3) {
        records.cash -= 500;
        records.engines[model]++;
        fx(38);
        save();
      }
      model = (model + 4 + k.step) % 4;
      if (k.grip && !lastKit) {
        records.kits[model] = (records.kits[model] + 1) % 3;
        save();
        fx(38);
      }
      lastKit = k.grip;
      if (k.x)
        records.paint[model] = (records.paint[model] + 1) % 6;
      if (k.use)
        records.tune[model] = (records.tune[model] + 1) % 3;
      if (k.x || k.use) {
        fx(38);
        save();
      }
      configure();
      if (k.a) {
        screen = Tracks;
        if (career) {
          eventId = 0;
          while (eventId < 7 && (records.events >> eventId & 1))
            ++eventId;
          track = eventId % 3;
          build();
        }
      }
      if (k.b)
        screen = Home;
      return;
    }
    if (screen == Tracks) {
      if (k.step) {
        if (career) {
          int next = clamp(eventId + k.step, 0, 7);
          if (!next || (records.events >> (next - 1) & 1))
            eventId = next;
          track = eventId % 3;
        } else
          track = (track + 3 + k.step) % 3;
        build();
      }
      if (k.a)
        start();
      if (k.b)
        screen = Garage;
      return;
    }
    if (screen == Results) {
      if (k.a)
        screen = Garage;
      if (k.x)
        start();
      return;
    }
    bool manual = records.setup[5] == 1;
    if (k.action)
      viewMode = (viewMode + 1) % 3;
    look += (k.rx * 1.65f - look) * .15f;
    rear = k.grip;
    if (k.use && !manual) {
      screen = Garage;
      return;
    }
    impact -= dt;
    squeal -= dt;
    time += dt;
    if (time < 0)
      return;
    Auto &me = cars[0];
    if (manual && !me.shift && (k.use || k.x)) {
      int shift = clamp(me.gear + (k.use ? 1 : -1), 1, 6);
      if (shift != me.gear) {
        me.gear = shift;
        me.shift = .13f;
        fx(38);
      }
    }
    if (k.duck || (k.x && !manual)) {
      drift = 0;
      me.p = edge(me.segment, 0);
      me.v = {};
      me.body = me.p.y;
      me.speed = me.steer = me.vertical = me.pitch = me.roll = 0;
      boost = 0;
      chaseHeight = me.body + 2.8f;
      chaseDistance = 6.6f;
      camera = me.yaw = atan2(-normal[me.segment].z, normal[me.segment].x);
    }
    drafting = false;
    for (int j = 1; j < 4; j++) {
      Point diff = cars[j].p - me.p, f = forward(me.yaw);
      float ahead = dot(diff, f);
      if (me.speed > 12 && ahead > 4 && ahead < 18 &&
          abs(dot(diff, {f.z, 0, -f.x})) < 1.7 &&
          dot(f, forward(cars[j].yaw)) > .8)
        drafting = true;
    }
    burning = k.jumpHeld && boost > 0 && max(-k.ly, k.rt) > .2;
    boost = clamp(boost + dt * (burning    ? -1.f
                                : drafting ? .48f
                                           : 0.f),
                  0.f, 3.f);
    for (int i = 0; i < 12; i++) {
      cooldown[i] = max(0.f, cooldown[i] - dt);
      if (cooldown[i] > 0 || len(me.p - item(i)) > 1.7f)
        continue;
      cooldown[i] = 10;
      if (i % 2) {
        me.damage = min(100.f, me.damage + 7);
        me.v = me.v * .53f;
        fx(6);
      } else {
        if (i % 4)
          me.damage = max(0.f, me.damage - 22);
        else
          boost = 3;
        pickupSound();
      }
    }
    drive(me, max(-k.ly, k.rt), max(k.ly, k.lt), k.lx, k.hand);
    float slip = abs(dot(me.v, forward(me.yaw + 1.570796f)));
    if (slip > 3 && me.speed > 8) {
      for (float s : {-1.f, 1.f}) {
        Point q = me.p + forward(me.yaw + 1.570796f) * (s * .82f) -
                  forward(me.yaw) * 1.4f;
        Point a = q - me.v * (dt * 1.15f);
        a.y = elevation(a) + .042f;
        q.y = elevation(q) + .042f;
        rubber.push_back({a, q});
      }
      if (rubber.size() > 280)
        rubber.erase(rubber.begin(), rubber.begin() + 2);
    }
    if (me.speed > 10 && slip > 3 && impact <= 0)
      drift += int(slip);
    else if (drift) {
      if (impact <= 0 && drift >= 120) {
        banked += drift;
        boost = max(boost, min(3.f, drift / 350.f));
        fx(38);
      }
      drift = 0;
    }
    for (int i = 1; i < 4; i++)
      pilot(cars[i], i);
    for (int i = 0; i < 4; i++)
      for (int j = 0; j < i; j++) {
        auto &a = cars[i];
        auto &b = cars[j];
        // Three overlapping contact circles along each chassis.
        Point gap = a.p - b.p;
        for (int u = -1; u <= 1; u++)
          for (int v = -1; v <= 1; v++) {
            Point offset =
                a.p + forward(a.yaw) * (u * (models[a.id].length - 1)) - b.p -
                forward(b.yaw) * (v * (models[b.id].length - 1));
            if (dot(offset, offset) < dot(gap, gap))
              gap = offset;
          }
        float d = len(gap);
        if (d > .001 && d < 2.18) {
          Point n = gap * (1 / d);
          n.y = 0;
          float v = max(0.f, dot(b.v - a.v, n));
          a.v = a.v + n * (.65f * v);
          b.v = b.v - n * (.65f * v);
          a.p = a.p + n * ((2.18f - d) * .5f);
          b.p = b.p - n * ((2.18f - d) * .5f);
          crash(a, v * .5f);
          crash(b, v * .5f);
        }
      }
    rank = 1;
    for (int i = 1; i < 4; i++) {
      auto &c = cars[i];
      c.done |= c.progress >= laps() * N;
      if (c.done || c.progress > me.progress)
        rank++;
    }
    camera += angle(me.yaw - camera) * .105f;
    chaseDistance += (6.6f + abs(me.speed) * .023f - chaseDistance) * .07f;
    Point behind = me.p - forward(camera) * chaseDistance;
    chaseHeight += (elevation(behind) + 2.8f - chaseHeight) * .14f;
    if (me.progress >= laps() * N || me.damage >= 100) {
      screen = Results;
      if (me.damage < 100) {
        int t = int(time * 100);
        auto &pb = records.times[track];
        if (career && rank <= requiredRank() && banked >= driftGoal()) {
          purse = (records.events >> eventId & 1) ? 150 : 500 + 100 * eventId;
          records.events |= 1 << eventId;
          records.cash = min(1000000, records.cash + purse);
          save();
        }
        if (laps() == 2 && (!pb || t < pb))
          pb = t;
        markComplete(5);
      }
    }
  }
  void vehicle(Auto c, bool showroom = false) {
    auto &w = world;
    auto &m = models[c.id];
    float L = m.length;
    Color paint = mix(m.paint, 0x363436, c.damage * .006f);
    auto chassis = [&]() {
      w.pose({c.p.x, c.body, c.p.z}, c.yaw, atan(c.roll), atan(c.pitch));
    };
    chassis();
    auto q = [](float x, float y, float z) { return Point{x, y, z}; };
    auto panel = [&](Point a, Point b, Point d, Point e, Color col,
                     float shade = 1, int material = World::Enamel) {
      w.quad(a, b, d, e, material, col, shade);
    };
    float rear = c.id == 2 ? -1.57f : -.94f;
    float nose = L - c.damage * .003f;
    float zs[] = {-L, -L + .28f, rear, .54f, 1.18f, nose};
    float heights[] = {.78f, .92f, m.roof, m.roof - .04f, .83f, .64f};
    for (int i = 0; i < 5; i++) {
      float a = zs[i], b = zs[i + 1], ha = heights[i], hb = heights[i + 1];
      float wa = ha > 1 ? .71f : .95f, wb = hb > 1 ? .71f : .95f;
      panel(q(-wa, ha, a), q(wa, ha, a), q(wb, hb, b), q(-wb, hb, b),
            i == 1 || i == 3 ? 0x91aeca : paint, 1,
            i == 1 || i == 3 ? World::Glass : World::Enamel);
      if (i == 2 || i == 4) {
        for (float u : {-.2f, .08f})
          panel(q(u, ha + .009f, a), q(u + .12f, ha + .009f, a),
                q(u + .12f, hb + .009f, b), q(u, hb + .009f, b),
                c.id == 2 ? ink : 0xdceaff);
      }
      if (i == 1 || i == 3) {
        for (int j = 1; j < 6; j++) {
          float t = j / 6.f, u = wa + (wb - wa) * t - .04f,
                v = ha + (hb - ha) * t + .009f, z = a + (b - a) * t;
          panel(q(-u, v, z), q(u, v, z), q(u, v + .008f, z + .01f),
                q(-u, v + .008f, z + .01f), 0x7c97af);
        }
      }
      for (float s : {-1.f, 1.f}) {
        panel(q(s * wa, ha, a), q(s * wb, hb, b), q(s, .8, b), q(s, .8, a),
              i == 2 ? 0x8299b1 : paint, .81,
              i == 2 ? World::Glass : World::Enamel);
        panel(q(s, .8, a), q(s, .8, b), q(s, .38, b), q(s, .38, a), paint, .9,
              i == 2 ? World::Livery : World::Enamel);
        panel(q(s * 1.006f, .73, a), q(s * 1.006f, .73, b),
              q(s * 1.006f, .77, b), q(s * 1.006f, .77, a),
              mix(paint, white, .54));
        if (i == 2) {
          w.block({s * 1.01f, .85, .48}, .145, .085, .105, World::Enamel,
                  paint);
          w.block({s * 1.012f, .61, -.55}, .016, .045, .105, World::Mesh, ink);
          panel(q(s * .72f, ha, -.36), q(s * .72f, ha, -.29), q(s, .8, -.29),
                q(s, .8, -.36), 0x0b1820);
        }
        panel(q(s, .38, a), q(s, .38, b), q(s, .22, b), q(s, .22, a), 0x212334);
      }
    }
    for (float s : {-1.f, 1.f}) {
      float z = s < 0 ? -L : nose;
      panel(q(-1, .83, z), q(1, .83, z), q(1, .24, z), q(-1, .24, z), paint,
            .79);
      for (float t : {-1.f, 1.f}) {
        float x = t * .68f;
        panel(q(x - .26, .76, z + s * .012f), q(x + .26, .76, z + s * .012f),
              q(x + .26, .58, z + s * .012f), q(x - .26, .58, z + s * .012f),
              s > 0     ? 0xf0ffff
              : c.brake ? 0xff9880
                        : 0xff2630,
              1, World::Lens);
      }
      panel(q(-.44, .47, z + s * .02f), q(.44, .47, z + s * .02f),
            q(.42, .26, z + s * .02f), q(-.42, .26, z + s * .02f), 0x515465, 1,
            World::Mesh);
    }
    for (float s : {-1.f, 1.f}) {
      w.block({s * .68f, .26, -L - .03f}, .14, .102, .055, -1, 0x797a82);
      w.block({s * .68f, .28, -L - .09f}, .11, .064, .02, World::Mesh, ink);
      w.block({s * .68f, .675, -L - .02f}, .23, .032, .012, -1,
              c.brake ? white : 0xff987a);
    }
    w.block({0, .51, -L - .028f}, .22, .12, .02, -1, white);
    if (c.id == model && records.kits[model]) {
      auto tint = records.kits[model] == 1 ? cyan : 0xff379d;
      for (float s : {-1.f, 1.f}) {
        w.block({s, .19, 0}, .07, .09, 1.2, -1, tint);
        w.block({s * .42f, .32f, -L - .08f}, .26, .06, .05, -1, tint);
      }
    }
    if (burning && !showroom && c.id == model)
      for (float s : {-1.f, 1.f}) {
        w.orb({s * .68f, .32f, -L - .39f}, .108, .085,
              .36 + .13 * sin(elapsed * 60), cyan);
        w.orb({s * .68f, .32f, -L - .22f}, .116, .097, .19, white);
      }
    if (c.id == 0 || c.id == 1 || records.kits[c.id] == 2) {
      for (float s : {-1.f, 1.f})
        w.block({s * .66f, .8, -L + .16f}, .05, .32, .07, World::Mesh, ink);
      w.block({0, 1.12, -L + .16f}, 1.04, .075, .13, World::Enamel, paint);
    }
    for (int i = 0; i < 4; i++) {
      float side = i % 2 ? 1 : -1, z = i >= 2 ? 1.33f : -1.33f;
      Point hub = w.transform({side * .97f, .36f, z});
      if (!showroom)
        hub.y += clamp(c.wheel[i] + .36f - hub.y, -.13f, .10f);
      w.pose(hub, c.yaw + (i >= 2 ? c.steer * .36f : 0));
      for (int j = 0; j < 16; j++) {
        float a = c.spin + j * .392699f, b = a + .392699f;
        auto rim = [&](float x, float t, float radius) {
          return Point{x * side, radius * cos(t), radius * sin(t)};
        };
        panel(rim(.16, a, .36), rim(.16, b, .36), rim(-.16, b, .36),
              rim(-.16, a, .36), 0x30323a, 1, World::Tread);
        panel(rim(.16, a, .36), rim(.16, b, .36), rim(.16, b, .255),
              rim(.16, a, .255), 0x10111a);
        panel(rim(.16, a, .255), rim(.16, b, .255), {side * .16f, 0, 0},
              {side * .16f, 0, 0}, j % 2 ? 0xaab5c9 : 0x343947);
      }
      chassis();
    }
    w.pose({}, 0);
  }
  void map(float x, float y, float scale) {
    for (int i = 0; i < N; i++) {
      auto a = path[i], b = path[(i + 1) % N];
      for (int d = 0; d < 3; d++)
        line(x + a.x * scale + d, y - a.z * scale, x + b.x * scale + d,
             y - b.z * scale, i < 4 ? gold : cyan);
    }
    if (screen == Driving)
      for (int j = 3; j >= 0; j--)
        oval(x + cars[j].p.x * scale, y - cars[j].p.z * scale, j ? 2 : 4,
             j ? 2 : 4, j ? white : gold);
  }
  void road() {
    auto &w = world;
    auto &c = cars[0];
    float angleView = camera + (rear ? 3.14159265f : look);
    Point f = forward(angleView);
    float distance = chaseDistance + (viewMode == 1           ? 3.f
                                      : viewMode == 2         ? -3.f
                                      : records.setup[5] == 2 ? 2.f
                                                              : 0.f);
    Point eye = c.p - f * distance;
    eye.y = max(elevation(eye) + 2.1f, chaseHeight);
    w.begin(eye, angleView, atan2(eye.y - c.body - 1.46f, distance),
            track == 2 ? 0x0d0428 : 0x3766ac,
            track == 2   ? 0x562465
            : track == 1 ? 0xd8ecd9
                         : 0xffc1aa,
            175);
    w.focal = 271 - min(48.f, abs(c.speed));
    for (int i = 0; i < N; i++) {
      if (len(path[i] - eye) > 180)
        continue;
      auto strip = [&](float a, float b, float h, int tile, Color col) {
        Point dy{0, h, 0};
        w.quad(edge(i + 1, a) + dy, edge(i + 1, b) + dy, edge(i, b) + dy,
               edge(i, a) + dy, tile, col);
      };
      for (int k = -1; k < 2; k++)
        strip(k * 6 - 3, k * 6 + 3, 0, 13, white);
      if (i % 2 == 0)
        strip(-.09, .09, .035, -1, white);
      if (i == 0) {
        for (int j = 0; j < 18; j++)
          strip(j - 9, j - 8, .065, -1, j % 2 ? ink : white);
        for (float s : {-1.f, 1.f})
          w.block(edge(0, s * 9), .24, 6, .23, -1, ink);
        w.block(edge(0, 0) + Point{0, 5.6, 0}, 9.4, .7, .26, -1, cyan);
      }
      for (float s : {-1.f, 1.f}) {
        strip(8.6f * s, 8.94f * s, .045, -1, i % 2 ? gold : white);
        Point a = edge(i, s * 9), b = edge(i + 1, s * 9), up{0, .85, 0};
        w.quad(a + up, b + up, b, a, -1, i % 2 ? 0x384763 : 0x222b3b);
        w.quad(a + up, b + up, b + up * .84f, a + up * .84f, -1,
               track == 2 ? 0xff44d9 : cyan);
        strip(9 * s, 28 * s, -.06, track == 1 ? 4 : 14, white);
        if (track == 1) {
          if (i % 2 == 0)
            w.tree(edge(i, 15 * s));
          if (i % 5 == 0)
            w.orb(edge(i, 35 * s), 13, 16, 13, 0x4c7250);
        } else if (track == 2) {
          if (i % 3 == 0) {
            Point q = edge(i, s * 11);
            w.block(q, .32, 8, .32, 19);
            w.block(q + Point{0, 7, 0}, .37, .34, .37, -1, 0xff2cc9);
            if (s > 0)
              w.quad(q + up * 9, edge(i, -11) + up * 9, edge(i, -11) + up * 8.7,
                     q + up * 8.7, -1, i % 2 ? cyan : 0xe241ff);
          }
          if (i % 4 == 0)
            w.block(edge(i, s * 24), 6, 6 + i % 8, 5, 15);
        } else if (i % 3 == 0) {
          Point p = edge(i, 23 * s);
          for (int h = -4; h < 12 + (i * 13) % 37; h += 9)
            w.block(p + Point{0, float(h), 0}, 6, 9, 6, 12);
          if (i % 6 == 0)
            w.block(edge(i, 14 * s) + Point{0, 3, 0}, 1, 5, 3, 15);
        }
        if (i % 4 == 0) {
          Point p = edge(i, 10 * s);
          w.block(p, .11, 6, .11, -1, 0x303142);
          w.block(p + Point{0, 6, 0}, .34, .24, .34, -1, cyan);
        }
      }
    }
    for (auto &m : rubber) {
      Point diff = m.end - m.start;
      Point side = Point{diff.z, 0, -diff.x} * (.11f / max(.001f, len(diff)));
      w.quad(m.start + side, m.start - side, m.end - side, m.end + side, -1,
             0x171b26);
    }
    if (drift)
      for (int i = 0; i < 18; i++) {
        float a = fmod(elapsed * 1.8f + i * .37f, 1.f);
        Point q = c.p - c.v * (.28f * a) - forward(c.yaw) * 1.5f +
                  forward(c.yaw + 1.57f) * (i % 2 ? .9f : -.9f);
        q.y += .2f + a * .85f;
        w.opacity = .25f * (1 - a);
        w.orb(q, .17 + a * .38, .18 + a * .32, .23 + a * .35, 0xccdbed);
      }
    w.opacity = 1;
    for (int i = 0; i < 12; i++)
      if (cooldown[i] <= 0) {
        auto q = item(i);
        if (i % 2) {
          w.block(q, .83, .86, .47, -1, 0xff521a);
          for (float y : {.19f, .56f})
            w.block(q + Point{0, y, 0}, .85, .13, .49, -1, white);
        } else {
          q.y += 1.18f + .2f * sin(elapsed * 4);
          w.pose(q, elapsed * 3);
          w.orb({}, .59, .59, .59, i % 4 ? 0x56ff99 : cyan);
          w.block({0, -.08, 0}, .63, .16, .61, -1, ink);
          if (i % 4)
            w.block({0, -.4, 0}, .1, .8, .62, -1, white);
          w.pose({}, 0);
        }
      }
    for (int i = 0; i < 4; i++)
      if (len(cars[i].p - eye) < 145 &&
          (i == 0 || dot(cars[i].p - c.p, f) > -1.5f ||
           abs(dot(cars[i].p - c.p, {f.z, 0, -f.x})) > 2.8f))
        vehicle(cars[i]);
    w.present();
    for (int j = 0; j < 59; j++)
      box(0, 29 + j, 172 - j * .5f, 1, mix(0x293b67, ink, j / 59.f), 229);
    for (int j = 0; j < 7; j++)
      line(169 + j * 5, 31, 142 + j * 5, 87, j % 2 ? cyan : 0xe855ff);
    turbo(names[track], 320, 36, 1.55, cyan);
    box(256, 325, 128, 9, ink);
    for (int j = 0; j < 12; ++j)
      box(260 + j * 10, 327, 8, 5,
          j < boost * 4 ? (burning ? gold : cyan) : 0x354565);
    label(drafting  ? "SLIPSTREAM"
          : burning ? "NITRO"
                    : "A  NITRO",
          320, 338, 1.3, cyan);
    if (burning)
      for (int j = 0; j < 26; j++) {
        float a = j * 2.4f, t = fmod(time * 3 + j * .71f, 1.f);
        line(320 + cos(a) * (215 + 120 * t), 180 + sin(a) * (112 + 74 * t),
             320 + cos(a) * (246 + 120 * t), 180 + sin(a) * (134 + 74 * t),
             j % 3 ? cyan : white);
      }
    label("POS  " + num(rank) + " / 4", 85, 41, 1.9, gold);
    label("LAP " + num(clamp(1 + c.progress / N, 1, laps())) + " / " +
              num(laps()),
          85, 66);
    box(480, 31, 146, 39, ink, 210);
    label(num(max(0, int(time))) + "." + num(int(max(0.f, time) * 10) % 10) +
              " SEC",
          553, 42, 1.7);
    box(15, 188, 138, 136, ink, 175);
    map(84, 255, .38);
    for (int j = 0; j < 81; j++)
      box(445 - j * .58f, 244 + j, 195 + j * .58f, 1,
          mix(0x311450, ink, j / 81.f), 230);
    for (int j = 0; j < 30; j++)
      for (int k = 0; k < 9; k++)
        box(433 + j * 6 - k * .45f, 288 + k, 4, 1,
            j < 30 * abs(c.speed) / models[model].limit
                ? (j > 23 ? 0xff42da : cyan)
                : 0x444861);
    turbo((c.speed < -.5 ? "R " : "") + num(abs(c.speed) * 3.6) + " KM/H", 520,
          256, 2.4);

    box(453, 285, 133, 6, ink);
    box(453, 285, c.rpm / 8000 * 133, 6, c.rpm > 7000 ? 0xff3344 : cyan);
    if (records.setup[5] == 1)
      label("X DOWN   Y UP", 531, 213, 1.3, gold);
    label("G" + num(c.gear) + "   " + num(c.rpm) + " RPM", 520, 235, 1.3, gold);
    label("DAMAGE " + num(c.damage) + " %", 520, 304, 1.3, gold);
    if (time < 0)
      label(num(1 - int(time)), 320, 99, 7, gold);
    else if (time < .8)
      label("GO", 320, 104, 4, cyan);
    else if (dot(f, forward(atan2(-normal[c.segment].z, normal[c.segment].x))) <
             -.25)
      label("WRONG WAY", 320, 66, 2, gold);
  }
  void paint() {
    if (screen == Driving) {
      road();
      if (drift > 0)
        turbo("DRIFT +" + num(drift), 320, 93, 2, gold);
      return;
    }
    auto &w = world;
    w.begin({0, 2.7, -6.1}, 0, .305, 0x031125, 0x264977, 30);
    w.focal = 284;
    for (int i = -5; i <= 5; i++)
      for (int j = -2; j <= 4; j++)
        w.block({i * 3.f, -.21f, j * 3.f}, 1.495, .16, 1.495, -1, 0x172238);
    for (int i = 0; i < 56; i++) {
      float a = i * .1122f, b = a + .1122f;
      auto node = [](float t, float r, float y) {
        return Point{r * cos(t), y, r * sin(t)};
      };
      w.quad(node(a, 3, 0), node(b, 3, 0), {}, {}, -1, 0x313e50);
      w.quad(node(a, 3, 0), node(b, 3, 0), node(b, 3, -.05), node(a, 3, -.05),
             -1, i % 4 ? cyan : white);
    }
    Auto show;
    show.id = model;
    show.yaw = spin + .45;
    vehicle(show, true);
    w.present();
    box(0, 23, 640, 54, ink, 202);
    box(0, 76, 640, 2, cyan);
    for (int i = 0; i < 12; i++)
      line(268 + i * 7, 30, 240 + i * 7, 74, i % 2 ? cyan : 0xff3dbf);
    turbo("Y2K / RCR", 120, 36, 3.2, cyan);
    label(screen == Garage   ? "02   MOTOR POOL"
          : screen == Tracks ? "03   CIRCUITS"
          : screen == Home   ? "01   QUICK RACE"
                             : "04   RESULTS",
          490, 41, 1.85, gold);
    auto &m = models[model];
    box(0, 264, 640, 66, ink, 235);
    if (screen == Tracks) {
      box(434, 84, 192, 174, ink, 223);
      map(527, 171, .53);
      if (career) {
        turbo(num(eventId + 1) + " / 8   " + events[eventId], 205, 185, 1.9,
              gold);
        label(num(laps()) + " LAP   TOP " + num(requiredRank()) + "   DRIFT " +
                  num(driftGoal()),
              205, 213, 1.5, white);
      } else if (records.times[track])
        label("BEST " + num(records.times[track] / 100) + "." +
                  num(records.times[track] % 100) + " S",
              320, 244, 1.5, gold);
      label("<   " + names[track] + "   >", 184, 279, 2, cyan);
      label("A   START    /    B   BACK", 421, 309);
    } else if (screen == Garage) {
      label("<  " + m.make + "  " + m.name + "  >", 169, 277, 2.05, gold);
      label(string("X PAINT    Y TUNE   /   ") +
                (records.tune[model] == 1   ? "TURBO"
                 : records.tune[model] == 2 ? "GRIP"
                                            : "STOCK"),
            320, 244, 1.5, cyan);
      box(75, 207, 490, 25, ink, 222);
      label("CREDITS " + num(records.cash) + "    R1 ENGINE 500 CR    STAGE " +
                num(records.engines[model]) + "/3",
            320, 214, 1.45, gold);
      label(string("L1 KIT   ") + (records.kits[model] == 0   ? "STOCK"
                                   : records.kits[model] == 1 ? "ICE"
                                                              : "PULSE"),
            320, 171, 1.35, cyan);
      label(m.type, 169, 307, 1.45);
      for (int j = 0; j < 3; j++) {
        float y = 272 + j * 17;
        label(j == 0 ? "SPEED" : j == 1 ? "POWER" : "GRIP", 410, y, 1.2);
        box(455, y, 150, 8, 0x313949);
        box(455, y,
            150 * (j == 0   ? m.limit / 72
                   : j == 1 ? m.power / 16
                            : m.grip / 12),
            8, cyan);
      }
    } else if (screen == Results) {
      if (career)
        turbo(purse ? "EARNED " + num(purse) + " CR" : "TARGET MISSED", 320,
              213, 2, gold);
      label("DRIFT " + num(banked), 320, 244, 1.7, cyan);
      label(cars[0].damage >= 100 ? "WRECKED"
                                  : "FINISH   /   " + num(rank) + " OF 4    " +
                                        num(time) + " SEC",
            320, 274, 2.3, gold);
      label("A  GARAGE     X  RETRY", 320, 306);
    } else {
      label(career ? "<   CAREER    /   8 EVENTS   >"
                   : "<   QUICK RACE    /    2 LAPS   >",
            320, 273, 2.1);
      label("A    SELECT CAR", 320, 306, 1.65, cyan);
    }
  }
};
