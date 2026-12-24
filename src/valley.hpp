#pragma once
struct Valley : Run {
  bool riding = false, started = false, won = false;
  Course mount;
  Point p{}, horse{1, 0, 1}, guide{-1, 0, 2}, merchant{12, 0, 6}, foe{};
  float yaw = 0, pitch = .28, facing = 0, horseYaw = 0, step = 0, hit = 0,
        cool = 0, clock = 0, jump = 0, vy = 0;
  int stage = 0, hp = 100, mp = 6, weapon = 0, coins = 0, enemy = 0;
  string note;
  float display = 0;
  Point posts[10] = {{0, 0, 15},  {-20, 0, 24}, {-32, 0, -6}, {-9, 0, -25},
                     {0, 0, 0},   {18, 0, 0},   {28, 0, -24}, {36, 0, 17},
                     {14, 0, 35}, {0, 0, 0}};
  Point seals[6] = {{0, 0, 15},   {-20, 0, 24}, {-32, 0, -6},
                    {-9, 0, -25}, {28, 0, -24}, {14, 0, 35}};
  Point houses[5] = {
      {-9, 0, 7}, {15, 0, 10}, {24, 0, -14}, {-23, 0, 14}, {-12, 0, -16}};
  static float distance(Point a, Point b) {
    return hypot(a.x - b.x, a.z - b.z);
  }
  float land(float x, float z) const {
    return 1.4f * sin(x * .13f) * sin(z * .12f);
  }
  Point ground(Point q) const { return {q.x, land(q.x, q.z), q.z}; }
  Point target() const {
    if (won)
      return guide;
    if (!started)
      return riding ? horse : guide;
    return riding ? posts[stage] : enemy ? foe : seals[stage];
  }
  bool clear(Point q, float size = .5) const {
    if (abs(q.x) > 47 || abs(q.z) > 47)
      return false;
    for (auto h : houses)
      if (abs(q.x - h.x) < 3 + size && abs(q.z - h.z) < 2.5 + size)
        return false;
    return true;
  }
  void tell(string text) {
    note = text;
    display = 2;
  }
  string prompt() const {
    if (display > 0)
      return note;
    if (riding) {
      if (!mount.mounted && distance(p, horse) < 3)
        return "A MOUNT   B GROOM   X COAT";
      if (mount.mounted && distance(p, guide) < 3 && !started && !won)
        return "Y START TRIAL";
      return mount.mounted ? "A JUMP    Y DISMOUNT" : "FIND YOUR HORSE";
    }
    if (distance(p, merchant) < 3)
      return "Y TRADE ONE COIN FOR TONIC";
    if (distance(p, guide) < 3)
      return started ? "Y REST AT CAMP" : "Y TALK TO GARDENER";
    if (!enemy && started && !won && distance(p, target()) < 3)
      return "Y BREAK SEAL";
    return enemy ? "A STRIKE   B SPELL" : "FOLLOW THE GOLD MARKER";
  }
  void tick(Input k) {
    yaw += k.rx * .049f;
    pitch = clamp(pitch + k.ry * .031f, .06f, 1.05f);
    display -= .01667f;
    hit -= .01667f;
    cool -= .01667f;
    Point delta = travel(k, yaw);
    float strength = hypot(delta.x, delta.z);
    if (strength > .01)
      facing = atan2(delta.x, delta.z);
    float speed =
        mount.mounted ? (mount.energy > 0 ? 10 + mount.level : 5) : 4.8f;
    Point next = p + delta * (speed / 60);
    if (clear({next.x, 0, p.z}))
      p.x = next.x;
    if (clear({p.x, 0, next.z}))
      p.z = next.z;
    step += strength * .2f;
    if (riding) {
      bool near = distance(p, horse) < 3;
      if (!mount.mounted) {
        if (near && k.b) {
          mount.level = min(4, mount.level + 1);
          mount.energy = 100;
          tell("GROOMED   TRUST " + num(mount.level));
        }
        if (near && k.x)
          mount.model = (mount.model + 1) % 3;
        if (near && (k.a || k.use)) {
          mount.mounted = true;
          p = horse;
          facing = horseYaw;
        }
      } else {
        mount.speed = speed * strength;
        mount.dist += mount.speed / 60;
        mount.energy =
            clamp(mount.energy + (strength > .75 ? -.046f : .17f), 0.f, 100.f);
        horse = p;
        horseYaw = facing;
        if (k.a && jump == 0)
          vy = .185;
        jump = max(0.f, jump + vy);
        vy = jump > 0 ? vy - .012f : 0;
        if (k.use && jump == 0) {
          if (!started && !won && distance(p, guide) < 3) {
            started = true;
            clock = 0;
            tell("RIDE THROUGH FIVE ARCHES");
          } else {
            mount.mounted = false;
            mount.speed = 0;
            if (clear(p + Point{-1.5, 0, 0}))
              p.x -= 1.5;
          }
        }
      }
      if (started && !won) {
        clock += .01667f;
        if (clock > 45) {
          started = false;
          stage -= stage % 5;
          tell("TIME UP   RETURN TO GUIDE");
        } else if (mount.mounted && distance(p, target()) < 2.6) {
          if (++stage == 10) {
            won = true;
            result = 1;
          } else if (stage == 5) {
            started = false;
            tell("TRAIL TWO   Y AT GUIDE");
          }
        }
      }
      return;
    }
    if (k.x)
      weapon = (weapon + 1) % 3;
    if (k.use) {
      if (distance(p, merchant) < 3) {
        if (coins) {
          coins--;
          hp = min(100, hp + 40);
          mp += 3;
          tell("TONIC RESTORED LIFE AND MAGIC");
        } else
          tell("EARN COINS AT THE SEALS");
      } else if (distance(p, guide) < 3) {
        started = true;
        hp = 100;
        mp = 6;
        tell("BREAK SIX SEALS TO FREE THE VALLEY");
      } else if (started && !won && !enemy && distance(p, target()) < 3) {
        foe = target();
        enemy = stage == 5 ? 115 : 25 + stage * 7;
        tell(stage == 5 ? "THE ROOT KING" : "GUARDIAN AWAKENS");
      }
    }
    if (!enemy)
      return;
    float d = distance(p, foe);
    if (d > 1.35) {
      Point q = foe + (p - foe) * ((.035f + stage * .006f) / d);
      if (clear(q))
        foe = q;
    } else if (cool <= 0) {
      hp -= 6 + stage;
      cool = .9;
      if (hp <= 0)
        result = -1;
    }
    if (hit <= 0) {
      if (k.a && d < 3 + weapon * .45f) {
        enemy -= weapon == 1 ? 20 : 10;
        hit = weapon == 1 ? .55 : .29;
      } else if (k.b && mp && d < 12) {
        mp--;
        hit = .4;
        enemy -= weapon == 0 ? 22 : 12;
        if (weapon == 1)
          hp = min(100, hp + 14);
        if (weapon == 2)
          cool = 2;
      }
    }
    if (enemy <= 0) {
      enemy = 0;
      coins++;
      if (++stage == 6) {
        won = true;
        result = 1;
      } else
        tell("SEAL BROKEN   +1 COIN");
    }
  }
  void paint() {
    auto &w = world;
    Point origin = ground(p) + Point{0, mount.mounted ? 1.7f : 1.2f, 0};
    Point back{-sin(yaw) * cos(pitch), sin(pitch), -cos(yaw) * cos(pitch)};
    float length = mount.mounted ? 7 : 5;
    for (float d = .45; d < length; d += .18) {
      Point q = origin + back * d;
      if (!clear(q, .14) && abs(q.x) < 47 && abs(q.z) < 47) {
        length = d;
        break;
      }
    }
    Point eye = origin + back * length;
    eye.y = max(eye.y, land(eye.x, eye.z) + .55f);
    w.begin(eye, yaw, pitch, riding ? 0x5289ce : 0x695981,
            riding ? 0xfff3cc : 0xffc697, 78);
    for (int i = -14; i < 14; i++)
      for (int j = -14; j < 14; j++) {
        float x = i * 4, z = j * 4;
        int tile = abs(x + 2) < 3 || abs(z + 2) < 3 ? (riding ? 5 : 9) : 4;
        w.quad(ground({x, 0, z + 4}), ground({x + 4, 0, z + 4}),
               ground({x + 4, 0, z}), ground({x, 0, z}), tile);
      }
    for (int i = 0; i < 64; i++) {
      float a = i * .098175f;
      Point q{54 * sin(a), 0, 54 * cos(a)};
      w.orb(q, 10, 7 + i % 9, 10, riding ? 0x60854a : 0x66537c);
      if (i % 2 == 0)
        w.tree(ground(q * .84f));
    }
    for (auto h : houses) {
      Point q = ground(h);
      w.block(q - Point{0, 1, 0}, 3, 5, 2.5, riding ? 6 : 8);
      w.block(q + Point{0, 4, 0}, 3.5, 2.9, 3, 10, white, .12);
      w.block(q + Point{0, -.3, -2.55}, .84, 3, .1, 11);
      for (float s : {-1.f, 1.f})
        w.block(q + Point{2 * s, 1, -2.55}, .45, .83, .08, -1, gold);
      w.tree(ground(h + Point{4, 0, 2}));
    }
    w.person(ground(guide), 0x39874e, 0, -1);
    if (riding) {
      w.pose(ground(horse) + Point{0, jump, 0}, horseYaw);
      mount.horse({});
      w.pose({}, 0);
      if (started && !won) {
        Point q = ground(target());
        for (float s : {-1.f, 1.f})
          w.block(q + Point{2.6f * s, -.6, 0}, .18, 5, .18, 6);
        w.block(q + Point{0, 4.4, 0}, 2.8, .41, .22, -1, gold);
      }
    } else {
      w.person(ground(merchant), 0xa05d29, 0, -1);
      for (int i = stage; i < 6; i++) {
        Point q = ground(seals[i]);
        w.block(q, .55, 1.3, .55, 8);
        w.orb(q + Point{0, 1.8f + .1f * sin(elapsed * 3), 0}, .3, .46, .3,
              i == stage ? gold : 0x873e88);
      }
      if (enemy) {
        w.pose(ground(foe), atan2(p.x - foe.x, p.z - foe.z));
        w.person({}, 0xa92837, .14 * sin(elapsed * 8));
        if (stage == 5)
          w.orb({0, 2, 0}, .44, .5, .43, 0x673250);
        w.pose({}, 0);
      }
      if (hit > 0)
        for (int i = 0; i < 12; i++)
          w.orb(ground(p) + Point{sin(i * 2.f) * hit * 5,
                                  1 + cos(i * 2.f) * hit * 2,
                                  cos(i * 2.f) * hit * 5},
                .08, .08, .08, gold);
    }
    if (!mount.mounted) {
      w.pose(ground(p), facing);
      w.person({}, riding ? 0x365782 : 0x7393bb, .15 * sin(step),
               riding ? -1 : 0);
      w.pose({}, 0);
    }
    Point goal = target();
    if (riding && !started && mount.mounted)
      goal = guide;
    w.orb(ground(goal) + Point{0, 2.8f + .17f * sin(elapsed * 4), 0}, .22, .34,
          .22, gold);
    w.present();
    box(0, 26, 640, 28, ink, 195);
    string weapons[] = {"RAPIER", "AXE", "STAFF"};
    label(riding ? ("TRUST " + num(mount.level) + "   STAMINA " +
                    num(mount.energy) + "   GATES " + num(stage) + " / 10   " +
                    num(clock) + " S")
                 : ("HP " + num(hp) + "   MP " + num(mp) + "   " +
                    weapons[weapon] + "   COINS " + num(coins) + "   " +
                    (enemy ? "FOE " + num(enemy) : "SEALS " + num(stage))),
          320, 34, 1.45);
    oval(581, 113, 43, 43, ink);
    Point diff = goal - p;
    float scale = min(1.f, 37 / max(1.f, distance(goal, p)));
    oval(581 + (diff.x * cos(yaw) - diff.z * sin(yaw)) * scale,
         113 - (diff.x * sin(yaw) + diff.z * cos(yaw)) * scale, 4, 4, gold);
    oval(581, 113, 3, 3, cyan);
    label(num(distance(p, goal)) + " M", 581, 162, 1.3);
    box(92, 294, 456, 31, ink, 200);
    label(prompt(), 320, 303, 1.45, gold);
  }
};
