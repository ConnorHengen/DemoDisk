#pragma once
struct Valley : Run {
  bool riding = false, started = false, won = false;
  Mount mount;
  bool called = false;
  int rollTicks = 0, found = records.shoes;
  int parcel = -1;
  Point stops[3] = {{-23, 0, 10}, {-12, 0, -12}, {24, 0, -18}};

  Point relics[5] = {
      {-18, 0, 19}, {29, 0, 24}, {-30, 0, -23}, {11, 0, -19}, {35, 0, -9}};
  Point flock[6] = {{4, 0, 1}, {4, 0, 4},  {-3, 0, 3},
                    {7, 0, 0}, {-6, 0, 2}, {-3, 0, -3}};
  Mount rivalHorse;
  Point rivalPos{};
  int rivalGate = 0;
  float rivalYaw = 0;
  const char *breed() const {
    return mount.model == 0   ? "BAY / AGILITY"
           : mount.model == 1 ? "PEARL / ENDURANCE"
                              : "ASH / SPEED";
  }

  float gaitSpeed = 0;
  Valley() {
    mount.model = records.breed;
    mount.level = clamp(records.trust, 0, 4);
  }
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
  int stage = 0;
  string note;
  float display = 0;
  Point posts[10] = {{0, 0, 15},  {-20, 0, 24}, {-32, 0, -6}, {-9, 0, -25},
                     {0, 0, 0},   {18, 0, 0},   {28, 0, -24}, {36, 0, 17},
                     {14, 0, 35}, {0, 0, 0}};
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
    return posts[stage];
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
    if (riding && display <= 0 && distance(p, merchant) < 2.6f && !started &&
        !training)
      return parcel == 3  ? "Y RETURN SATCHEL"
             : parcel < 0 ? "Y COURIER RUN"
                          : "DELIVER TO GOLD MARKER";
    if (parcel >= 0 && parcel < 3 && distance(p, stops[parcel]) < 3)
      return "Y DELIVER MAIL";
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
    return "";
  }
  void tick(Input k) {
    if (records.breed != mount.model || records.shoes != found) {
      records.breed = mount.model;
      records.shoes = found;
      save();
    }
    if (records.trust != mount.level) {
      records.trust = mount.level;
      save();
    }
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
    if (k.use && !training && !started) {
      if (parcel >= 0 && parcel < 3 && distance(p, stops[parcel]) < 3) {
        ++parcel;
        fx(4);
        tell(parcel == 3 ? "RETURN TO THE POSTMASTER" : "MAIL DELIVERED");
        return;
      }
      if (distance(p, merchant) < 2.6f) {
        if (parcel == 3) {
          records.delivery = 1;
          mount.level = min(4, mount.level + 1);
          mount.energy = 100;
          save();
          parcel = -1;
          fx(50);
          tell("EXPRESS SADDLE   CHEAPER SPRINTS");
        } else {
          if (parcel < 0)
            parcel = 0;
          tell("POSTMASTER   THREE LETTERS FOR THE RANCH");
        }
        return;
      }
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
    if (mount.mounted && k.b &&
        mount.energy >=
            (mount.model == 1 ? 12 : 18) - (records.delivery ? 4 : 0) &&
        sprint == 0) {
      sprint = 1.5;
      mount.energy -= (mount.model == 1 ? 12 : 18) - (records.delivery ? 4 : 0);
      fx(10);
    }
    if (!mount.mounted && k.action) {
      called = true;
      fx(50);
      tell("HORSE CALLED");
    }
    if (called && !mount.mounted) {
      float range = distance(p, horse);
      if (range < 1.75f) {
        called = false;
        mount.speed = 0;
      } else {
        horseYaw = atan2(p.x - horse.x, p.z - horse.z);
        Point q = horse + Point{sin(horseYaw), 0, cos(horseYaw)} * .13f;
        if (clear(q)) {
          horse = q;
          mount.speed = 7;
          mount.dist += .13f;
        } else {
          called = false;
          mount.speed = 0;
          tell("PATH BLOCKED");
        }
      }
    }
    for (auto &hen : flock) {
      float d = distance(p, hen);
      Point q =
          hen + (d < 3 ? (hen - p) * (.08f / max(.1f, d)) : hen * (-.001f));
      if (clear(q))
        hen = q;
    }
    for (int i = 0; i < 5; i++)
      if (!(found >> i & 1) && distance(p, relics[i]) < 1.6) {
        found |= 1 << i;
        fx(4);
        mount.energy = 100;
        if (found == 31) {
          mount.level = 4;
          tell("FIVE SHOES   MAX TRUST");
        } else
          tell("LUCKY SHOE   STAMINA RESTORED");
      }
    if (rollTicks)
      --rollTicks;
    if (!mount.mounted && k.a && distance(p, horse) > 3 && !rollTicks) {
      rollTicks = 22;
      fx(16);
    }
    if (k.aim || k.grip)
      yaw += atan2(sin(facing - yaw), cos(facing - yaw)) * .15f;
    Point delta = travel(k, yaw);
    float strength = hypot(delta.x, delta.z);
    if (strength > .01) {
      float desiredYaw = atan2(delta.x, delta.z);
      float angle = atan2(sin(desiredYaw - facing), cos(desiredYaw - facing));
      float turn =
          (mount.model == 0 ? .17f : .145f) - .004f * min(gaitSpeed, 20.f);
      facing = mount.mounted ? facing + clamp(angle, -turn, turn) : desiredYaw;
    }
    float speed = mount.mounted ? (mount.energy > 0
                                       ? (sprint > 0 ? 17 : 8) + mount.level +
                                             (mount.model == 2 ? 2 : 0)
                                       : 5)
                                : (k.fire ? 7.2f : 4.8f);
    Point next = p + delta * (speed / 60);
    if (rollTicks && !mount.mounted)
      next = p + Point{sin(facing), 0, cos(facing)} * .185f;
    if (mount.mounted) {
      float desired = k.fire ? 0 : speed * strength;
      gaitSpeed += clamp(desired - gaitSpeed, k.fire ? -1.2f : -.48f,
                         mount.model == 0 ? .33f : .26f);
      next = p + Point{sin(facing), 0, cos(facing)} * (gaitSpeed / 60);
      if (!clear(next))
        gaitSpeed *= .5f;
    } else
      gaitSpeed = 0;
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
        mount.speed = gaitSpeed;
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
              int ticks = int(clock * 100);
              if (!records.rails || ticks < records.rails)
                records.rails = ticks;
              records.trust = 4;
              save();
              fx(50);
              tell("GOLD CUP   MAX TRUST");
            }
          }
        }
        mount.energy =
            clamp(mount.energy + (strength > .75 ? -.046f : .17f), 0.f, 100.f);
        horse = p;
        horseYaw = facing;
        bool hurdle = false;
        for (auto rail : hurdles) {
          Point diff = rail - p;
          float along = diff.x * sin(facing) + diff.z * cos(facing);
          if (gaitSpeed > 5 && along > 0 && along < gaitSpeed * .25f &&
              abs(diff.x) < 1.75 && abs(cos(facing)) > .75)
            hurdle = true;
        }
        if ((k.a || hurdle) && jump == 0) {
          vy = .185;
          fx(16);
        }
        jump = max(0.f, jump + vy);
        vy = jump > 0 ? vy - .012f : 0;
        if (k.use && jump == 0) {
          if (!started && !training && !won && distance(p, guide) < 3) {
            started = true;
            rivalPos = p + Point{1.7, 0, 0};
            rivalGate = stage;
            rivalHorse.mounted = true;
            rivalHorse.model = (mount.model + 1) % 3;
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
        int finishGate = stage < 5 ? 5 : 10;
        if (rivalGate < finishGate) {
          Point dest = posts[rivalGate];
          float d = distance(dest, rivalPos);
          if (d < 1)
            rivalGate++;
          else {
            rivalYaw = atan2(dest.x - rivalPos.x, dest.z - rivalPos.z);
            rivalHorse.speed = stage < 5 ? 6.4f : 8.8f;
            float travel = rivalHorse.speed / 60;
            Point q = rivalPos + (dest - rivalPos) * (travel / d);
            if (!clear(q, .15f))
              q = rivalPos + Point{cos(rivalYaw), 0, -sin(rivalYaw)} * travel;
            if (clear(q, .1f))
              rivalPos = q;
            rivalHorse.dist += travel;
          }
        }
        if (rivalGate >= finishGate) {
          started = false;
          stage = finishGate - 5;
          tell("RIVAL WON   RETRY AT GUIDE");
        } else if (clock > 45) {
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
    float length = (mount.mounted ? 7 : 5) + (records.setup[2] == 1   ? 2
                                              : records.setup[2] == 2 ? -1
                                                                      : 0);
    for (float d = .45; d < length; d += .18) {
      Point q = origin + back * d;
      if (!clear(q, .14) && abs(q.x) < 47 && abs(q.z) < 47) {
        length = d;
        break;
      }
    }
    Point eye = origin + back * length;
    eye.y = max(eye.y, land(eye.x, eye.z) + .55f);
    float dusk = .5f - .5f * cos(elapsed * .02618f);
    w.begin(eye, yaw, pitch, mix(0x5289ce, 0x382659, dusk),
            mix(0xfff3cc, 0xff8052, dusk), 78);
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
    for (int i = 0; i < 5; i++)
      if (!(found >> i & 1)) {
        Point q = ground(relics[i]) + Point{0, 1 + .18f * sin(elapsed * 3), 0};
        for (int j = 0; j < 12; j++) {
          float t = j * .39f - .57f;
          w.orb(q + Point{.31f * cos(t), -.32f * sin(t), 0}, .09, .09, .08,
                gold);
        }
      }
    for (auto h : flock) {
      Point q = ground(h) + Point{0, .25f + .045f * sin(elapsed * 20 + h.x), 0};
      w.orb(q, .19, .17, .23, white);
      w.orb(q + Point{0, .19, .15}, .11, .13, .12, white);
      w.orb(q + Point{0, .31, .15}, .06, .055, .08, 0xc13022);
      w.orb(q + Point{0, .19, .27}, .045, .04, .07, gold);
    }
    if (started && !won) {
      w.pose(ground(rivalPos), rivalYaw);
      rivalHorse.horse({});
      w.pose({}, 0);
    }
    w.person(ground(merchant), 0xb94c31, .05f * sin(elapsed), -1);
    w.block(ground(merchant) + Point{1, 0, 0}, .09, 1.3, .09, 6);
    w.block(ground(merchant) + Point{1, 1.2, 0}, .38, .48, .29, -1, 0xb22211);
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
    }
    if (!mount.mounted) {
      w.pose(ground(p) + Point{0,
                               jump + .025f * sin(elapsed * 4) +
                                   (rollTicks ? .74f : 0.f),
                               0},
             facing, 0, rollTicks * .2856f);
      if (rollTicks) {
        w.orb({}, .4, .43, .49, 0x365782);
        w.orb({0, .35, .12}, .23, .22, .21, 0xdfa579);
      } else
        w.person({}, riding ? 0x365782 : 0x7393bb, .15 * sin(step),
                 riding ? -1 : sin(swing * 8.72f));
      w.pose({}, 0);
    }
    Point goal = target();
    if (riding && !started && !training && mount.mounted)
      goal = guide;
    if (!started && !training && parcel >= 0)
      goal = parcel < 3 ? stops[parcel] : merchant;
    w.orb(ground(goal) + Point{0, 2.8f + .17f * sin(elapsed * 4), 0}, .22, .34,
          .22, gold);
    w.present();
    if (riding) {
      box(9, 32, 248, 86, 0x342418, 195);
      for (int i = 0; i < 5; i++) {
        if (mount.energy > i * 20)
          icon(0, 30 + 34 * i, 53, 36);
        else
          oval(30 + 34 * i, 53, 6, 6, ink);
      }
      icon(1, 201, 54, 34);
      if (mount.mounted)
        label(gaitSpeed < .3   ? "REST"
              : gaitSpeed < 4  ? "WALK"
              : gaitSpeed < 7  ? "TROT"
              : gaitSpeed < 13 ? "CANTER"
                               : "GALLOP",
              530, 62, 1.25, gold);
      if (records.rails && distance(p, guide) < 3)
        label("RAILS PB " + num(records.rails / 100) + "." +
                  num(records.rails % 100) + " S",
              480, 92, 1.3);
      label(breed(), 110, 83, 1.24, gold);
      if (started && !won)
        label("RIVAL " + num(rivalGate) + "/10", 404, 68, 1.3, gold);
      for (int j = 0; j < 5; j++)
        oval(26 + j * 19, 107, 6, 6, found >> j & 1 ? gold : ink);
      label(num(mount.level), 235, 46, 1.7, gold);
      if (training || started) {
        icon(3, 316, 55, 40);
        label((training ? num(jumpsMade) + "/3" : num(stage) + "/10") + "   " +
                  num(clock) + " S",
              403, 47, 1.6);
      } else {
        box(264, 32, 208, 44, ink, 150);
        label(parcel >= 0 ? "MAIL   " + num(parcel) + "/3"
                          : "STABLE W   POST E",
              368, 48, 1.45, gold);
      }
    }
    oval(581, 113, 45, 45, 0x442d1d);
    oval(581, 113, 43, 43, gold);
    oval(581, 113, 41, 41, 0x334c35);
    auto dotMap = [&](Point q, float size, Color c, bool edge = false) {
      Point diff = q - p;
      float dist = distance(q, p);
      if (!edge && dist > 37)
        return;
      float scale = min(1.f, 37 / max(1.f, dist));
      float x = 581 + (diff.x * cos(yaw) - diff.z * sin(yaw)) * scale;
      float y = 113 - (diff.x * sin(yaw) + diff.z * cos(yaw)) * scale;
      oval(x, y, size + 1, size + 1, ink);
      oval(x, y, size, size, c);
    };
    dotMap(merchant, 3, 0xff6622);
    for (auto h : houses)
      dotMap(h, 3, 0xbc8166);
    for (int i = 0; i < 5; i++)
      if (!(found >> i & 1))
        dotMap(relics[i], 1.6, white);
    if (started)
      dotMap(rivalPos, 3, 0xff4325, true);
    if (!mount.mounted)
      dotMap(horse, 3, 0xcca0ff, true);
    dotMap(goal, 4, gold, true);
    line(577, 116, 581, 107, cyan);
    line(585, 116, 581, 107, cyan);
    label("N", 581 - 36 * sin(yaw), 109 - 36 * cos(yaw), 1, white);
    label(num(distance(p, goal)) + " M", 581, 162, 1.3);
    box(92, 294, 456, 31, ink, 200);
    label(prompt(), 320, 303, 1.45, gold);
  }
};
