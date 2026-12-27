// Portable equipment cases. Positions are centres, velocity is per 60 Hz step.
struct CaseBody {
  Point pos, velocity{};
};
CaseBody cargo[6] = {{{1.25, .4, 4.5}}, {{3, .4, 8}},   {{-3, .4, 12}},
                     {{2, 4.4, 17}},    {{2, .4, -16}}, {{-2, .4, -47}}};
int carried = -1;
float bearing = 0;
Point gaze() const {
  return {sin(yaw) * cos(pitch), -sin(pitch), cos(yaw) * cos(pitch)};
}
bool inside(const CaseBody &c, Point q, float pad = 0) const {
  Point d = q - c.pos;
  return max({abs(d.x), abs(d.z), abs(d.y)}) < .4f + pad;
}
bool cargoAt(Point q) const {
  for (auto &c : cargo)
    if (inside(c, q + Point{0, .39, 0}, .2f) && q.y < c.pos.y + .39f)
      return true;
  return false;
}
float footing(Point q) const {
  float f = floorAt(q);
  for (auto &c : cargo)
    if (abs(q.x - c.pos.x) < .57 && abs(q.z - c.pos.z) < .57 &&
        q.y >= c.pos.y + .37f)
      f = max(f, c.pos.y + .4f);
  return f;
}
int pickable() const {
  int index = -1;
  float best = .79f;
  for (int i = 0; i < 6; i++) {
    Point d = cargo[i].pos - eye();
    float len = sqrt(d.x * d.x + d.y * d.y + d.z * d.z);
    if (len > 3 || len < .1)
      continue;
    Point f = gaze();
    float score = (f.x * d.x + f.y * d.y + f.z * d.z) / len;
    bool visible = true;
    for (float t = .1; t < len; t += .1f)
      if (blocked(eye() + d * (t / len))) {
        visible = false;
        break;
      }
    if (score > best && visible) {
      index = i;
      best = score;
    }
  }
  return index;
}
void moveCargo(Input &k) {
  if (k.use && carried < 0 && nearDoor() < 0 && !panel() && !beacon() &&
      !callLift()) {
    carried = pickable();
    if (carried >= 0) {
      k.use = false;
      fx(32);
    }
  }
  if (carried >= 0 && (k.use || k.fire)) {
    cargo[carried].velocity = gaze() * (k.fire ? .5f : .04f);
    carried = -1;
    k.use = k.fire = false;
    cool = .28f;
    fx(35);
  }
  for (int i = 0; i < 6; i++) {
    auto &c = cargo[i];
    Point &v = c.velocity;
    if (i == carried) {
      v = (eye() + gaze() * 1.72f - Point{0, .18, 0} - c.pos) * .25f;
      if (v.x * v.x + v.y * v.y + v.z * v.z > 1) {
        carried = -1;
        v = {};
      }
    } else
      v.y -= .011f;
    Point q = c.pos + v;
    float floor = floorAt(q) + .4f;
    for (auto &b : cargo)
      if (&b != &c && abs(q.x - b.pos.x) < .8f && abs(q.z - b.pos.z) < .8f &&
          c.pos.y >= b.pos.y + .79f)
        floor = max(floor, b.pos.y + .8f);
    if (q.y < floor) {
      q.y = floor;
      v.y = 0;
      v.x *= .78f;
      v.z *= .78f;
    }
    bool stop = blocked(q, .4f) || blocked(q + Point{0, .38, 0}, .4f) ||
                abs(q.x) > 18 || q.z < -75 || q.z > 39;
    for (auto &b : cargo)
      if (&b != &c && inside(b, q, .399f))
        stop = true;
    if (stop) {
      v = {};
      if (i == carried)
        carried = -1;
      continue;
    }
    if (i != carried && v.x * v.x + v.y * v.y + v.z * v.z > .036f)
      for (auto &g : guards)
        if (g.hp > 0 && hypot(q.x - g.pos.x, q.z - g.pos.z) < .8f &&
            abs(q.y - g.pos.y - .9f) < 1.15f) {
          g.hp -= 4;
          g.stagger = .8f;
          g.windup = 0;
          v = v * (-.21f);
          fx(27);
          break;
        }
    c.pos = q;
  }
}
