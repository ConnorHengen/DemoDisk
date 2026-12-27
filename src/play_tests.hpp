bool playTests() {
#define CHECK(x)                                                               \
  if (!(x)) {                                                                  \
    cerr << "Gameplay failure at " << __LINE__ << " " << #x;                   \
    return false;                                                              \
  }
  Station puzzle;
  puzzle.cargo[0].pos = Station::plate + Point{0, .4f, 0};
  puzzle.tick({});
  CHECK(puzzle.power && puzzle.bypass);
  Summit gate;
  gate.d = 18.95f;
  gate.x = 4;
  gate.tick({});
  CHECK(gate.route == 1 && gate.score >= 250);
  Depths d;
  d.enter(0);
  d.x = 335;
  d.y = 238;
  d.vy = 4;
  d.tick({});
  CHECK(d.vy < 0 && d.bugs.front().hp == 0);
  d.enter(2);
  d.bugs.resize(1);
  d.bugs[0] = {0, 1, 110, 290, 110, 0};
  d.x = 35;
  d.y = 290;
  d.vy = 0;
  d.tick({.b = true});
  for (int i = 0; i < 10 && !d.result; i++)
    d.tick({});
  CHECK(!d.bugs[0].hp);
  Depths fall;
  fall.enter(0);
  fall.hp = 1;
  fall.x = 335;
  fall.tick({});
  CHECK(fall.death > 0 && !fall.result);
  for (int i = 0; i < 70; i++)
    fall.tick({});
  CHECK(fall.x == 35 && fall.hp == 8);
  Station cargo;
  cargo.p = {1.25f, 0, 3};
  cargo.pitch = .56f;
  cargo.tick({.use = true});
  CHECK(cargo.carried == 0);
  cargo.tick({.fire = true});
  CHECK(cargo.carried < 0 && cargo.ammo == 12 && cargo.cargo[0].velocity.z > 0);
  Station s;
  s.tick({.fire = true});
  CHECK(s.guards[0].hp == 0 && s.ammo == 11);
  s.tick({.b = true});
  for (int i = 0; i < 65; i++)
    s.tick({});
  CHECK(s.ammo == 12);
  s.p = {-6, 0, 4};
  for (int i = 0; i < 120; i++)
    s.tick({.ly = -1});
  CHECK(s.p.y > 3.9);
  s.p = {6, 0, 11};
  s.tick({.use = true});
  for (int i = 0; i < 95; i++)
    s.tick({});
  CHECK(s.p.y == 4);
  s.p = {0, 4, 17};
  s.tick({.use = true});
  CHECK(s.power);
  s.p = {0, 0, 19};
  s.guards[2].pos = {0, 0, 25};
  s.fire();
  CHECK(s.guards[2].hp == 3);
  s.tick({.use = true});
  s.fire();
  CHECK(s.guards[2].hp == 0);
  s.tick({.use = true});
  CHECK(!s.doors[1]);
  s.p = {0, 0, 36};
  s.tick({.use = true});
  CHECK(s.result == 1);
  Valley v;
  v.riding = true;
  v.tick({.b = true});
  v.tick({.a = true});
  v.tick({.use = true});
  CHECK(v.started && v.mount.level == 1);
  v.tick({.ly = -.5, .rx = .5});
  CHECK(v.p.z > 1 && v.p.z < 1.12 && v.yaw > 0);
  for (int i = 0; i < 10; i++) {
    v.p = v.posts[i];
    v.tick({});
    if (i == 4) {
      v.tick({.use = true});
      CHECK(v.started);
    }
  }
  CHECK(v.won && v.result == 1);
  Station door;
  door.p = {0, 0, 19};
  for (int i = 0; i < 25; i++)
    door.tick({.ly = -1});
  CHECK(door.p.z < 20);
  door.tick({.use = true});
  for (int i = 0; i < 25; i++)
    door.tick({.ly = -1});
  CHECK(door.p.z > 20);
  door.tick({.a = true, .ry = .5f, .aim = true});
  CHECK(door.p.y > 0 && door.aim && door.pitch > 0);
  Depths spring;
  spring.enter(0);
  spring.x = spring.px(2, 0);
  spring.y = spring.py(2);
  spring.tick({});
  CHECK(spring.vy < -10);
  for (int level = 0; level < 3; level++) {
    Depths run;
    run.enter(level);
    for (int t = 0; t < 5000 && !run.map; t++) {
      run.elapsed += 1.f / 60;
      Input move;
      move.dx = 1;
      move.a = run.vy == 0 || (run.vy > 1 && run.jumps == 1);
      move.b = t % 25 == 0;
      run.tick(move);
    }
    CHECK(run.map);
  }

  Station lab;
  lab.p = {0, 0, -6.5};
  lab.yaw = 3.1415926f;
  CHECK(lab.blocked({0, 1, -8}));
  lab.ammo = 0;
  for (auto &m : lab.mag)
    m = 0;
  for (auto &m : lab.reserve)
    m = 0;
  for (int i = 0; i < 3; i++)
    lab.tick({.action = true});
  CHECK(lab.weapon == 3);
  lab.tick({.fire = true});
  CHECK(!lab.props[2].broken && lab.props[2].damage == 1);
  lab.fire();
  CHECK(lab.props[2].broken && !lab.blocked({0, 1, -8}) && lab.ammo == 0);
  lab.p = {-2.8, 0, 5.1};
  lab.yaw = 0;
  lab.fire();
  CHECK(lab.props[0].broken);
  Valley farm;
  farm.riding = true;
  farm.p = {-9, 0, 4};
  farm.tick({.use = true});
  CHECK(farm.stable);
  farm.tick({.use = true});
  CHECK(!farm.stable);
  Station wing;
  wing.p = {6, 0, -43};
  wing.yaw = 1.5707963f;
  wing.fire();
  CHECK(wing.holes.size() == 1);
  CHECK(abs(wing.holes[0].center.x - 8.847f) < .001f);
  wing.p = {-3, 0, -38};
  wing.yaw = 3.1415926f;
  for (int i = 0; i < 76; i++)
    wing.tick({.ly = -1});
  CHECK(wing.p.z < -44 && wing.hp < 100);
  wing.fire();
  CHECK(wing.guards[8].hp < 6);
  wing.p = {0, 0, -72};
  wing.tick({});
  CHECK(wing.taken[7]);
  Depths arena;
  arena.enter(0);
  arena.bugs = {{4, 1, 80, 290, 80, 0}};
  arena.tick({.action = true});
  arena.tick({});
  CHECK(arena.bugs[0].open > 0 && arena.bugs[0].hp == 1);
  for (int j = 0; j < 10; j++)
    arena.tick({});
  for (int j = 0; j < 10; j++)
    arena.tick({.b = true});
  CHECK(!arena.bugs[0].hp);
  arena.x = arena.secret() - 32;
  arena.tick({.action = true});
  CHECK(arena.smash > 0);
  for (int i = 0; i < 34; i++)
    arena.tick({});
  arena.tick({.use = true});
  CHECK(arena.bonus > 0);
  for (int i = 0; i < 9; i++) {
    arena.x = 65 + i * 64;
    arena.y = arena.coinY(i) + 30;
    arena.vy = 0;
    arena.tick({});
  }
  CHECK(arena.prize > 0 && arena.wings > 0);
  Station equipment;
  equipment.p = {-6, 0, 3};
  equipment.yaw = -1.5707963f;
  equipment.fire();
  equipment.fire();
  CHECK(any_of(equipment.walls.begin(), equipment.walls.end(),
               [](auto &panel) { return panel.tile == 33; }));
  return true;
}
bool raceTest() {
  Race tour;
  tour.tick({.step = 1});
  tour.tick({.a = true});
  tour.tick({.a = true});
  tour.tick({.a = true});
  CHECK(tour.career && tour.laps() == 1 && tour.screen == Race::Driving);
  tour.time = 1;
  tour.tick({.rt = 1, .jumpHeld = true});
  CHECK(tour.burning && tour.boost < 1.5);
  Race g;
  g.tick({.a = true});
  g.tick({.step = 1});
  g.tick({.a = true});
  g.tick({.step = 1});
  g.tick({.a = true});
  if (g.model != 1 || g.track != 1 || g.screen != Race::Driving)
    return false;
  g.time = 0;
  auto &c = g.cars[0];
  for (int i = 0; i < 60; i++)
    g.tick({.rt = 1});
  if (c.speed < 6 || abs(c.pitch) < .00001)
    return false;
  for (int i = 0; i < 120; i++)
    g.tick({.lt = 1});
  if (c.speed >= 0)
    return false;
  c.p = g.edge(4, 10);
  c.v = g.normal[4] * 19;
  g.contact(c);
  if (c.damage <= 0)
    return false;
  for (int t = 0; t < 3; t++) {
    g.track = t;
    g.start();
    for (int i = 0; i < 10000 && c.progress < 320; i++) {
      g.pilot(c, 1);
      float mean = 0;
      for (float y : c.wheel)
        mean += y * .25f;
      if (!(abs(c.body - mean) < .161f))
        return false;
    }
    if (c.progress < 320) {
      cerr << "AI stalled on " << t << " at " << c.progress;
      return false;
    }
  }
  return true;
}
#undef CHECK
