#pragma once
struct Valley : Run {
  bool riding = false, started = false, won = false;
  Mount mount;
  bool stable = false, training = false;
  int jumpsMade = 0;
  float hoof = 0, sprint = 0, carrots[8] = {}, swing = 0;
  Point food[8] = {{0, 0, 7}, {-9, 0, 17},  {-26, 0, 10}, {-20, 0, -14},
                   {8, 0, 0}, {22, 0, -11}, {34, 0, 5},   {25, 0, 26}};
  Point hurdles[3] = {{5, 0, 12}, {5, 0, 22}, {5, 0, 32}};
  bool atStable() const { return distance(p, {-9, 0, 4}) < 2.8; }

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
    if (training)
      return hurdles[jumpsMade];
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
    if (riding && atStable())
      return "Y   ENTER STABLE";
    if (display > 0)
      return note;
    if (riding) {
      if (!mount.mounted && distance(p, horse) < 3)
        return "A MOUNT   B GROOM   X COAT";
      if (mount.mounted && distance(p, guide) < 3 && !started && !won)
        return "Y CIRCUIT   X HURDLES";
      return mount.mounted ? "A JUMP    B SPRINT    Y DISMOUNT"
                           : "FIND YOUR HORSE";
    }
    if (distance(p, merchant) < 3)
      return "Y TRADE ONE COIN FOR TONIC";
    if (distance(p, guide) < 3)
      return started ? "Y REST AT CAMP" : "Y TALK TO GARDENER";
    if (!enemy && started && !won && distance(p, target()) < 3)
      return "Y BREAK SEAL";
    return enemy ? "A STRIKE   B SPELL   RB JUMP"
                 : "A STRIKE   B SPELL   RB JUMP";
  }
  void tick(Input k) {
    yaw += k.rx * .049f;
    pitch = clamp(pitch + k.ry * .031f, .06f, 1.05f);
    display -= .01667f;
    hit -= .01667f;
    cool -= .01667f;
    swing = max(0.f, swing - .01667f);
    if (stable) {
      if (k.x)
        mount.model = (mount.model + 1) % 3;
      if (k.b) {
        mount.energy = 100;
        mount.level = min(4, mount.level + 1);
        fx(11);
        tell("FED AND RESTED");
      }
      if (k.use || k.a) {
        stable = false;
        fx(12);
        p = {-9, 0, 3};
        horse = {-7.5, 0, 3};
      }
      return;
    }
    if (riding && atStable() && k.use) {
      mount.mounted = false;
      stable = true;
      display = 0;
      training = false;
      started = false;
      jump = vy = 0;
      mount.speed = 0;
      fx(12);
      return;
    }
    sprint = max(0.f, sprint - .01667f);
    if (mount.mounted && k.b && mount.energy >= 18 && sprint == 0) {
      sprint = 1.5;
      mount.energy -= 18;
      fx(10);
    }
    if (!riding) {
      if (k.action && jump == 0) {
        vy = .16;
        fx(16);
      }
      jump = max(0.f, jump + vy);
      vy = jump > 0 ? vy - .012f : 0;
    }
    Point delta = travel(k, yaw);
    float strength = hypot(delta.x, delta.z);
    if (strength > .01)
      facing = atan2(delta.x, delta.z);
    float speed =
        mount.mounted
            ? (mount.energy > 0 ? (sprint > 0 ? 17 : 8) + mount.level : 5)
            : 4.8f;
    Point next = p + delta * (speed / 60);
    if (clear({next.x, 0, p.z}))
      p.x = next.x;
    if (clear({p.x, 0, next.z}))
      p.z = next.z;
    step += strength * .2f;
    if (riding) {
      for (int i = 0; i < 8; i++) {
        carrots[i] -= .01667f;
        if (carrots[i] <= 0 && distance(p, food[i]) < 1.6) {
          mount.energy = min(100.f, mount.energy + 28);
          carrots[i] = 15;
          fx(11);
          tell("CARROT   +28 ENERGY");
        }
      }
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
          fx(10);
          p = horse;
          facing = horseYaw;
        }
      } else {
        mount.speed = speed * strength;
        mount.dist += mount.speed / 60;
        hoof -= .01667;
        if (hoof <= 0 && mount.speed > .6) {
          fx(9);
          hoof = clamp(3.5f / mount.speed, .22f, .6f);
        }
        if (k.x && distance(p, guide) < 3 && !started) {
          training = true;
          jumpsMade = 0;
          clock = 0;
          tell("JUMP THREE RAILS");
        }
        if (training) {
          clock += .01667f;
          if (clock > 50) {
            training = false;
            tell("TIME UP");
          } else if (distance(p, hurdles[jumpsMade]) < 1.6 && jump > .64) {
            fx(4);
            if (++jumpsMade == 3) {
              training = false;
              mount.level = 4;
              tell("GOLD CUP   MAX TRUST");
            }
          }
        }
        mount.energy =
            clamp(mount.energy + (strength > .75 ? -.046f : .17f), 0.f, 100.f);
        horse = p;
        horseYaw = facing;
        if (k.a && jump == 0) {
          vy = .185;
          fx(16);
        }
        jump = max(0.f, jump + vy);
        vy = jump > 0 ? vy - .012f : 0;
        if (k.use && jump == 0) {
          if (!started && !training && !won && distance(p, guide) < 3) {
            started = true;
            clock = 0;
            tell("RIDE THROUGH FIVE ARCHES");
          } else {
            mount.mounted = false;
            mount.speed = 0;
            training = false;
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
    bool strike = (k.a || k.fire) && hit <= 0;
    bool cast = k.b && mp && hit <= 0;
    if (strike || cast) {
      swing = .36;
      fx(cast ? 15 : 13);
    }
    if (!enemy) {
      if (strike || cast)
        hit = .35;
      return;
    }
    float d = distance(p, foe);
    if (d > 1.35) {
      Point q = foe + (p - foe) * ((.035f + stage * .006f) / d);
      if (clear(q))
        foe = q;
    } else if (cool <= 0 && jump < .5) {
      hp -= 6 + stage;
      cool = .9;
      if (hp <= 0)
        result = -1;
    }
    if (hit <= 0) {
      if (strike && d < 3 + weapon * .45f) {
        fx(14);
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
    if ((strike || cast) && hit <= 0)
      hit = .35f;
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
    if (stable) {
      w.begin({0, 2.2, -5}, 0, .19, ink, 0x754630, 22);
      w.block({0, -.2, 0}, 6, .2, 6, 6);
      w.block({0, 0, 4}, 6, 5, .1, 6);
      for (float side : {-1.f, 1.f}) {
        w.block({side * 4, 0, 0}, .1, 5, 5, 6);
        w.block({side * 2, 0, 0}, .12, 1, 3, 6);
      }
      w.pose({}, 1.05f);
      mount.horse({});
      w.pose({}, 0);
      w.present();
      box(0, 254, 640, 75, ink, 225);
      icon(2, 75, 289, 54);
      label(display > 0 ? note : "WILLOW STABLE", 320, 265, 2.2, gold);
      label("B FEED   X COAT   Y LEAVE", 320, 302);
      return;
    }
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
      for (int i = 0; i < 8; i++)
        if (carrots[i] <= 0) {
          Point q =
              ground(food[i]) + Point{0, .86f + .12f * sin(elapsed * 4), 0};
          w.block(q - Point{0, .5, 0}, .06, .55, .06, -1, 0xff8613, 3.5);
          w.orb(q + Point{0, .16, 0}, .17, .22, .14, 0x72e637);
        }
      for (int i = 0; i < 3; i++) {
        Point q = ground(hurdles[i]);
        for (float s : {-1.f, 1.f})
          w.block(q + Point{s * 2, -.3, 0}, .11, 1.65, .11, 6);
        w.block(q + Point{0, .77, 0}, 2, .15, .1, -1,
                training && i == jumpsMade ? gold : 0xb84b26);
      }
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
      w.pose(ground(p) + Point{0, jump + .025f * sin(elapsed * 4), 0}, facing);
      w.person({}, riding ? 0x365782 : 0x7393bb, .15 * sin(step),
               riding ? -1 : sin(swing * 8.72f));
      w.pose({}, 0);
    }
    Point goal = target();
    if (riding && !started && !training && mount.mounted)
      goal = guide;
    w.orb(ground(goal) + Point{0, 2.8f + .17f * sin(elapsed * 4), 0}, .22, .34,
          .22, gold);
    w.present();
    if (riding) {
      box(9, 32, 248, 44, 0x342418, 195);
      for (int i = 0; i < 5; i++) {
        if (mount.energy > i * 20)
          icon(0, 30 + 34 * i, 53, 36);
        else
          oval(30 + 34 * i, 53, 6, 6, ink);
      }
      icon(1, 201, 54, 34);
      label(num(mount.level), 235, 46, 1.7, gold);
      if (training || started) {
        icon(3, 316, 55, 40);
        label((training ? num(jumpsMade) + "/3" : num(stage) + "/10") + "   " +
                  num(clock) + " S",
              403, 47, 1.6);
      } else
        label("STABLE   /   WEST", 368, 48, 1.5, gold);
    } else {
      box(10, 31, 212, 63, 0x211629, 219);
      for (int i = 0; i < 2; i++) {
        icon(4 + i, 31, 48 + i * 29, 29);
        box(50, 41 + i * 29, 155, 12, 0x544439);
        box(52, 43 + i * 29, 151 * (i ? min(6, mp) / 6.f : hp / 100.f), 8,
            i ? 0x429aff : 0xef4445);
      }
      icon(6, 258, 48, 29);
      label(num(coins), 286, 42, 1.5, gold);
      string weapons[] = {"RAPIER", "AXE", "STAFF"};
      icon(7, 54, 262, 46);
      label(weapons[weapon], 111, 258, 1.5, gold);
      label(enemy ? "GUARDIAN " + num(enemy) : "SEALS " + num(stage) + "/6",
            392, 47, 1.55, gold);
    }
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
