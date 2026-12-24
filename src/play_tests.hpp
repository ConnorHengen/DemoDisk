bool playTests() {
#define CHECK(x)                                                               \
  if (!(x)) {                                                                  \
    cerr << "Gameplay failure at " << __LINE__ << " " << #x;                   \
    return false;                                                              \
  }
  Depths d;
  d.x = 335;
  d.y = 238;
  d.vy = 4;
  d.tick({});
  CHECK(d.vy < 0 && d.bugs.front().hp == 0);
  d.enter(14);
  d.bugs.resize(1);
  d.bugs[0] = {0, 1, 110, 290, 110, 0};
  d.x = 35;
  d.y = 290;
  d.vy = 0;
  d.tick({.b = true});
  for (int i = 0; i < 10 && !d.result; i++)
    d.tick({});
  CHECK(d.result == 1);
  Depths fall;
  fall.hp = 1;
  fall.x = 335;
  fall.tick({});
  CHECK(fall.death > 0 && !fall.result);
  for (int i = 0; i < 70; i++)
    fall.tick({});
  CHECK(fall.result == -1);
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
  Valley q;
  q.tick({.use = true});
  CHECK(q.started);
  q.p = q.target();
  q.tick({.use = true});
  CHECK(q.enemy > 0);
  q.tick({.b = true});
  CHECK(q.enemy == 3);
  for (int i = 0; i < 10; i++) {
    v.p = v.posts[i];
    v.tick({});
    if (i == 4) {
      v.tick({.use = true});
      CHECK(v.started);
    }
  }
  CHECK(v.won && v.result == 1);
  for (int i = 0; i < 6; i++) {
    if (!q.enemy) {
      q.p = q.target();
      q.tick({.use = true});
    }
    for (int j = 0; j < 300 && q.enemy; j++)
      q.tick({.a = true});
    CHECK(!q.enemy);
  }
  CHECK(q.won && q.result == 1);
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
  spring.x = spring.px(2, 0);
  spring.y = spring.py(2);
  spring.tick({});
  CHECK(spring.vy < -10);
#undef CHECK
  return true;
}
