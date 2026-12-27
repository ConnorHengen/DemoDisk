#pragma once
#include <algorithm>
#include <array>
#include <cmath>
#include <string>
#include <vector>
using std::clamp;
struct V {
  float x = 0, z = 0;
  V operator+(V b) const { return {x + b.x, z + b.z}; }
  V operator-(V b) const { return {x - b.x, z - b.z}; }
  V operator*(float a) const { return {x * a, z * a}; }
  float dot(V b) const { return x * b.x + z * b.z; }
  float len() const { return sqrtf(dot(*this)); }
  V unit() const { return *this * (1 / std::max(.0001f, len())); }
  V side() const { return {-z, x}; }
};
struct Command {
  V move;
  bool pass = false, shoot = false, hit = false, sprint = false, trick = false,
       brake = false, swap = false, high = false;
  float charge = 0;
};
struct Player {
  V p, v, face;
  float buffer = 0, stored = 0;
  bool blocking = false;
  float speed = 1, power = 1, down = 0, penalty = 0, cool = 0, swing = 0,
        energy = 1, dodge = 0;
};
inline float signFor(int i) { return i < 6 ? 1 : -1; }
inline float distance(V a, V b) { return (a - b).len(); }
inline bool boards(V &p, V &v, float r = 0) {
  V core{clamp(p.x, -25.f, 25.f), clamp(p.z, -9.f, 9.f)};
  V d = p - core;
  if (d.len() <= 5 - r)
    return false;
  V n = d.unit();
  p = core + n * (5 - r);
  v = v - n * (1.83f * std::max(0.f, n.dot(v)));
  return true;
}
enum Phase { Drop, Live, Goal, Break, Whistle, Finished };
struct Game {
  static constexpr float dt = 1.f / 120;
  Player a[12];
  V puck, vel, spot;
  int arenaId = 0, school[2]{};
  float mana[2]{50, 50}, spell[2]{}, armour[12]{};
  bool activeSpell(int team, int kind) const {
    return spell[team] > 0 && school[team] == kind;
  }
  void magic(int t) {
    if (mana[t] < 100 || !hazards() || spell[t] > 0)
      return;
    mana[t] = 0;
    spell[t] = 5;
    event = 4;
  }

  float hazardPhase() const { return fmodf(time, 8.f); }
  bool hazards() const {
    return !classic && !shootout && !practice && phase == Live;
  }
  V trap(int sign) const {
    return {float(sign * (7 + arenaId % 5)) +
                (arenaId % 3 == 1 ? sin(time * 1.6f) * 4.f : 0.f),
            float(sign * (arenaId % 3 - 1) * 4)};
  }
  int drops = 0, attempts[2]{}, passes[2]{}, checks[2]{};
  int score[2]{}, active[2]{0, 6}, owner = -1, last = -1, period = 1,
                                   attempt = 0, duel[2]{}, event = 0;
  float duration = 60, clock = 60, pause = 1.4, height = 0, vertical = 0,
        lock = 0, time = 0, pace = 10;
  float sprint = 1.29f, penaltyTime = 12, passSpeed = 20, wrist = 23,
        bonus = 12, goalieSpeed = 4.1f, bufferTime = .25f, recovery = 1.16f;
  bool practiceGoalie = false;
  bool classic = false, practice = false, shootout = false, icing = false;
  Phase phase = Drop;
  std::string notice;
  Game() { reset(); }
  void reset() {
    owner = last = carrier = -1;
    possession = 0;
    for (auto &r : reads)
      r = {};
    vel = {};
    height = vertical = lock = 0;
    icing = false;
    phase = Drop;
    pause = 1.15;
    notice = "Faceoff";
    puck = spot;
    if (shootout) {
      for (auto &skater : a)
        skater.penalty = 0;
      clock = 8;
      puck = {};
      notice = "Penalty shot";
    }
    for (int i = 0; i < 12; i++) {
      float s = signFor(i);
      int k = i % 6;
      V line[] = {{-1, 0}, {-4, -6}, {-4, 6}, {-11, -4}, {-11, 4}, {-25, 0}};
      auto &u = a[i];
      u.v = {};
      u.face = {s, 0};
      u.buffer = 0;
      u.blocking = false;
      u.down = u.swing = u.cool = u.dodge = 0;
      u.p = line[k] * s + (k == 5 ? V{} : spot);
      boards(u.p, u.v, .6);
      if (shootout && k == 0)
        u.p = {-s, 0};
    }
    active[0] = 0;
    active[1] = 6;
  }
  bool present(int i) const {
    return a[i].penalty <= 0 && (!shootout || i == 6 * (attempt % 2) ||
                                 i == 6 * (1 - attempt % 2) + 5);
  }
  int nearest(int team, int avoid = -1) const {
    float best = 999;
    int id = team * 6;
    for (int i = team * 6; i < team * 6 + 5; i++)
      if (present(i) && i != avoid) {
        float d = distance(a[i].p, puck) + a[i].down * 8;
        if (d < best) {
          best = d;
          id = i;
        }
      }
    return id;
  }
  void stop(Phase q, std::string msg, float seconds) {
    phase = q;
    pause = seconds;
    notice = msg;
    event = q == Goal ? 1 : 4;
  }
  void endShot(bool goal) {
    if (goal)
      duel[attempt % 2]++;
    stop(goal ? Goal : Whistle, goal ? "Goal!" : "Denied", 1.5);
  }
  void goal(int t) {
    if (phase != Live)
      return;
    if (shootout) {
      endShot(t == attempt % 2);
      return;
    }
    score[t]++;
    spot = {};
    stop(Goal, "Goal!", 2.1);
    for (int i = (1 - t) * 6; i < (1 - t) * 6 + 5; i++)
      if (a[i].penalty > 0) {
        a[i].penalty = 0;
        break;
      }
  }
  void release(V v, float lift) {
    last = owner;
    owner = -1;
    vel = v;
    vertical = lift;
    lock = .19;
    event = 2;
    icing = classic && !shootout && last >= 0 && puck.x * signFor(last) < 0 &&
            v.x * signFor(last) > 14;
  }
  void physics() {
    V before = puck;
    if (owner >= 0) {
      auto &u = a[owner];
      puck = u.p + u.face * 1.48f +
             u.face.side() *
                 ((owner % 2 ? 1.f : -1.f) * (u.dodge > 0 ? 1.08f : .49f));
      vel = u.v;
      height = vertical = 0;
      boards(puck, vel, .12);
    } else {
      puck = puck + vel * dt;
      vel = vel * (1 - .28f * dt);
      height += vertical * dt;
      vertical -= 16 * dt;
      if (height < 0) {
        height = 0;
        vertical = vertical < -.8 ? -vertical * .38f : 0;
      }
      if (boards(puck, vel, .12)) {
        if (height > 1.4 && !shootout) {
          spot = {};
          stop(Whistle, "Out of play", 1);
          return;
        }
        event = 2;
      }
    }
    for (float s : {1.f, -1.f}) {
      if (before.x * s < 26.255f && puck.x * s >= 26.255f) {
        float z = before.z + (puck.z - before.z) * (26.255f * s - before.x) /
                                 (puck.x - before.x);
        if (fabsf(z) < 1.75 && height < 1.43) {
          goal(s > 0 ? 0 : 1);
          return;
        }
        if (icing && signFor(last) == s) {
          spot = {-17 * s, 0};
          stop(Whistle, "Icing", 1);
          return;
        }
      }
      if ((before.x * s >= 26.255f || fabsf(puck.z) >= 1.75f ||
           height >= 1.43f) &&
          puck.x * s >= 26 && puck.x * s < 27.6 && fabsf(puck.z) < 2.08 &&
          height < 1.55) {
        puck = before;
        vel = vel * (-.65);
        event = 2;
      }
      if (classic && !shootout && owner >= 0 && signFor(owner) == s &&
          before.x * s < 10 && puck.x * s >= 10) {
        for (int i = owner / 6 * 6; i < owner / 6 * 6 + 5; i++)
          if (i != owner && present(i) && a[i].p.x * s > 10.5) {
            spot = {7 * s, 0};
            stop(Whistle, "Offside", 1);
            return;
          }
      }
    }
    for (int slot = 0; slot < 12; slot++) {
      int i = (slot + (drops % 2 == 0 ? 6 : 0)) % 12;
      if (!present(i) || a[i].down > 0 || i == owner)
        continue;
      auto &u = a[i];
      float d = distance(puck, u.p);
      if (i % 6 == 5 && d < 1.02 && height < 1.17 && lock < .11 &&
          vel.x * signFor(i) < 0) {
        if (shootout) {
          endShot(false);
          return;
        }
        if (classic && vel.len() < 9) {
          spot = {-16 * signFor(i), 0};
          stop(Whistle, "Frozen puck", 1);
          return;
        }
        vel = {signFor(i) * 12, puck.z >= u.p.z ? 9.f : -9.f};
        lock = .2;
        owner = -1;
        last = i;
        icing = false;
        event = 2;
        return;
      }
      if (owner < 0 && i % 6 != 5 && height < (u.blocking ? 1.05 : .48) &&
          d < (u.blocking ? 1.55 : 1.07) &&
          (lock <= 0 || (last >= 0 && last / 6 == i / 6 && last != i))) {
        if (vel.len() > 19 && last / 6 != i / 6) {
          vel = vel * (-.41);
          lock = .1;
          last = i;
          event = 2;
          return;
        }
        owner = i;
        active[i / 6] = i;
        icing = false;
        return;
      }
    }
  }
  // Each player commits to a skating line between staggered reads of the play.
  float grace = .82f, reaction = .17f, chaseSpeed = .85f;
  struct Read {
    V line;
    float think = 0, challenge = 0;
  };
  Read reads[12]{};
  int carrier = -1;
  float possession = 0;
  unsigned seed = 81231;
  float chance() {
    seed = 1664525 * seed + 1013904223;
    return (seed >> 8) / 16777216.f;
  }
  float pressure(V p, int team) const {
    float best = 30;
    for (int j = 6 * (1 - team); j < 6 * (1 - team) + 5; j++)
      if (present(j) && a[j].down <= 0)
        best = std::min(best, distance(a[j].p, p));
    return best;
  }
  Command bot(int i, int chase, bool gentle = false) {
    auto &u = a[i];
    auto &r = reads[i];
    int k = i % 6, t = i / 6;
    float s = signFor(i), lane = k % 2 ? -1.f : 1.f;
    bool support = owner >= 0 && owner / 6 == t;
    Command c;
    r.think -= dt;
    r.challenge -= dt;
    if (r.think > 0) {
      c.move = r.line;
      return c;
    }
    r.think = (gentle ? reaction : .105f) + chance() * .13f;
    float progress = s * puck.x;
    V target = puck;
    if (owner == i) {
      float space = pressure(u.p, t);
      target = {24 * s, clamp(-u.p.z * .28f, -3.f, 3.f)};
      if (shootout) {
        if (u.p.x * s > 15) {
          c.shoot = true;
          c.charge = .8;
          c.move = {s, attempt % 4 == 2 ? 0.f : (attempt % 2 ? .84f : -.84f)};
          return c;
        }
      } else {
        float best = 0;
        int receiver = -1;
        for (int j = 6 * t; j < 6 * t + 5; j++)
          if (j != i && present(j) && a[j].down <= 0) {
            V lead = a[j].p + a[j].v * .18f, d = lead - u.p;
            if (d.len() < 3 || d.len() > 19)
              continue;
            float room = std::min(6.f, pressure(lead, t)), gap = 6;
            for (int h = (1 - t) * 6; h < (1 - t) * 6 + 5; h++)
              if (present(h)) {
                V delta = a[h].p - u.p;
                gap = std::min(
                    gap, distance(delta, d * clamp(delta.dot(d) / d.dot(d), 0.f,
                                                   1.f)));
              }
            float value = room + .48f * d.x * s + std::min(3.f, gap) -
                          .18f * d.len() - (gap < 1.15 ? 10 : 0);
            if (value > best) {
              best = value;
              receiver = j;
            }
          }
        bool ready = possession > (gentle ? .47f : .28f);
        if (ready && progress > 14 + chance() * 4 && fabsf(u.p.z) < 7) {
          c.shoot = true;
          c.charge = .35f + .6f * chance();
          float side = a[t ? 5 : 11].p.z > 0 ? -1.f : 1.f;
          c.move = {s * .6f,
                    side * (chance() < (gentle ? .42f : .19f) ? .12f : .77f)};
          return c;
        }
        if (ready && receiver >= 0 && best > (space < 3 ? 4.2f : 8.f) &&
            chance() < .65) {
          c.pass = true;
          c.move = (a[receiver].p - u.p).unit();
          return c;
        }
        if (progress < 14) {
          target = {s * (progress + 7),
                    clamp(.67f * u.p.z + 3 * sinf(.86f * time + i), -9.f, 9.f)};
          if (space < 3)
            target.z += u.p.z > 0 ? -3 : 3;
        } else if (progress > 23)
          target = {s * 18, 0};
      }
    } else if (i == chase && !support) {
      float gap = distance(u.p, puck);
      target = puck + vel * clamp(gap * .017f, .04f, .24f);
      if (owner >= 0) {
        target.x -= s * (gap > 4 ? 1.7f : .15f);
        if (gap < 2.15f && possession > (gentle ? grace : .46f) &&
            r.challenge <= 0) {
          r.challenge = .85f + chance();
          float roll = chance();
          c.hit =
              roll < (gentle ? .14f : .32f) && distance(a[owner].p, u.p) < 2;
          c.trick = !c.hit && roll < (gentle ? .56f : .83f);
        }
      }
    } else if (support) {
      // Weak-side winger drives the back post, strong-side winger offers an
      // outlet.
      if (k >= 3)
        target = {s * clamp(progress - 9, -22.f, 11.f),
                  lane * 5 + .15f * puck.z};
      else if (k == 0)
        target = {s * std::min(21.f, progress + 4), -puck.z * .34f};
      else
        target = {s * std::min(23.f, progress + (lane * puck.z < 0 ? 7 : 2)),
                  lane * (progress > 14 && lane * puck.z < 0 ? 2.8f : 8.f)};
      if (classic && progress < 10)
        target.x = s * std::min(9.2f, s * target.x);
    } else {
      if (k >= 3)
        target = {s * clamp(progress - 7, -22.f, 7.f),
                  lane * 3 + .24f * puck.z};
      else
        target = {
            s * clamp(progress + (k ? 1.f : -4.f), k ? -14.f : -18.f, 19.f),
            k ? lane * 6 + .19f * puck.z : puck.z * .45f};
    }
    if (i != chase && i != owner)
      target.z += .78f * sinf(time * 1.7f + i);
    for (int j = t * 6; j < t * 6 + 5; j++)
      if (j != i && present(j)) {
        V gap = u.p - a[j].p;
        if (gap.len() < 2.6f)
          target = target + gap.unit() * (2.6f - gap.len());
      }
    V d = target - u.p;
    r.line = d * ((gentle ? chaseSpeed : 1.f) / std::max(1.85f, d.len()));
    c.move = r.line;
    if (!support && owner != i && i != chase && k >= 3 && d.len() < 4)
      u.face = (puck - u.p).unit();
    return c;
  }
  void act(int i, Command c) {
    auto &u = a[i];
    float s = signFor(i);
    u.buffer -= dt;
    u.blocking = c.brake && u.down <= 0;
    if (c.shoot) {
      u.buffer = bufferTime;
      u.stored = c.charge;
    }
    bool timer = owner == i && !c.shoot && u.buffer > 0;
    if (timer) {
      c.shoot = true;
      c.charge = std::max(.74f, u.stored);
    }
    u.down -= dt;
    u.cool -= dt;
    u.swing -= dt;
    u.dodge -= dt;
    if (u.down <= 0) {
      bool fast = c.sprint && u.energy > .08;
      u.energy = clamp(u.energy + dt * (fast ? -.19f : .105f), 0.f, 1.f);
      if (c.move.len() > .1)
        u.face = (u.face * .80f + c.move * .32f).unit();
      if (c.brake && c.move.x * s < 0)
        u.face = {s, 0};
      if (u.face.len() < .5)
        u.face = {s, 0};
      V wanted = c.move * (activeSpell(1 - i / 6, 1) ? .68f : 1.f) *
                 (pace * u.speed * (fast ? sprint : 1.f));
      u.v = u.v + (wanted - u.v) * (dt * (c.brake             ? 13.f
                                          : c.move.len() > .1 ? 4.7f
                                                              : 1.65f));
      if (c.trick && c.high && u.cool <= 0 && owner >= 0 &&
          owner / 6 != i / 6 && distance(u.p, a[owner].p) < 1.75) {
        a[owner].cool = .55;
        u.swing = .3;
        u.cool = .6;
        release(u.face * 3, 3);
      } else if (c.trick && u.cool <= 0) {
        u.dodge = .32;
        u.cool = .7;
        u.v = u.v + u.face.side() * 5;
        if (owner >= 0 && owner / 6 != i / 6 && distance(u.p, puck) < 2.3) {
          release(u.face * 8, 1);
          u.swing = .3;
        }
      }
      if (owner == i && (c.pass || c.shoot)) {
        u.buffer = 0;
        V aim = {26 * s, clamp(c.move.z * 2.f, -1.72f, 1.72f)};
        if (c.pass) {
          float best = 999;
          for (int j = i / 6 * 6; j < i / 6 * 6 + 5; j++)
            if (j != i && present(j)) {
              V d = a[j].p - u.p;
              float rank =
                  d.len() -
                  17 * d.unit().dot(c.move.len() > .1 ? c.move : u.face);
              if (rank < best) {
                best = rank;
                aim = a[j].p + a[j].v * (d.len() / 19);
              }
            }
          passes[i / 6]++;
          release((aim - puck).unit() * passSpeed, c.high ? 3.6f : .5f);
        } else {
          attempts[i / 6]++;
          mana[i / 6] = std::min(100.f, mana[i / 6] + 10);
          release((aim - puck).unit() *
                      ((wrist + bonus * c.charge) *
                       (activeSpell(i / 6, 0) ? 1.48f : 1.f) * u.power *
                       (timer                 ? 1.14f
                        : c.move.x * s < -.2f ? .82f
                                              : 1.f)),
                  c.high ? 5.f : 1.6f + c.charge);
        }
        u.swing = .29;
        u.cool = .44;
      } else if (c.hit && u.cool <= 0) {
        u.cool = .72;
        u.swing = .32;
        u.v = u.v + u.face * (activeSpell(i / 6, 2) ? 9.f : 4.f);
        for (int j = (1 - i / 6) * 6; j < (1 - i / 6) * 6 + 5; j++)
          if (present(j) && distance(u.p, a[j].p) < 2.05 && a[j].dodge <= 0 &&
              a[j].down <= 0) {
            if (classic && owner != j && !shootout) {
              u.penalty = penaltyTime;
              spot = {};
              stop(Whistle, "Interference", 1.4);
              return;
            }
            if (owner == j)
              release(u.face * 10, 2);
            checks[i / 6]++;
            mana[i / 6] = std::min(100.f, mana[i / 6] + 25);
            if (hazards() && !activeSpell(j / 6, 3))
              armour[j] = std::min(3.f, armour[j] + 1);
            float crush = activeSpell(j / 6, 3)
                              ? .12f
                              : 1.f + armour[j] * .18f +
                                    (activeSpell(i / 6, 2) ? .8f : 0.f);
            a[j].down = (classic ? .55f : recovery) * u.power * crush;
            a[j].v = (c.brake ? u.face.side() : (a[j].p - u.p).unit()) * 12 *
                     crush * u.power;
            event = 3;
            break;
          }
      }
    } else
      u.v = u.v * .982f;
    u.p = u.p + u.v * dt;
    if (boards(u.p, u.v, .51) && u.down > 0) {
      event = 3;
      u.v = u.v * .5f;
    }
    if (fabsf(u.p.x) > 25.55 && fabsf(u.p.x) < 28 && fabsf(u.p.z) < 2.4)
      u.p.x = copysignf(fabsf(u.p.x) > 27 ? 28.f : 25.55f, u.p.x);
  }
  void tick(std::array<Command, 2> inputs = {}, int humans = 0) {
    event = 0;
    if (phase == Finished)
      return;
    if (phase != Live) {
      pause -= dt;
      if (pause > 0)
        return;
      if (phase == Drop) {
        phase = Live;
        event = 4;
        drops++;
        if (shootout)
          owner = 6 * (attempt % 2);
        return;
      }
      if (shootout) {
        attempt++;
        if (attempt >= 6 && attempt % 2 == 0 && duel[0] != duel[1]) {
          phase = Finished;
          return;
        }
      } else if (phase == Goal && period == 4) {
        phase = Finished;
        return;
      } else if (phase == Break) {
        if (period >= 3 && score[0] != score[1]) {
          phase = Finished;
          return;
        }
        if (period == 4)
          shootout = true;
        else
          period++;
        clock = duration;
        spot = {};
      }
      reset();
      return;
    }
    time += dt;
    if (hazards())
      for (int t = 0; t < 2; t++) {
        spell[t] = std::max(0.f, spell[t] - dt);
        mana[t] = std::min(100.f, mana[t] + dt * 4);
        if (t >= humans ? mana[t] >= 100 && owner >= 0
                        : inputs[t].trick && inputs[t].brake)
          magic(t);
      }
    if (owner != carrier) {
      carrier = owner;
      possession = 0;
      if (owner >= 0)
        reads[owner].think = 0;
    } else
      possession += dt;
    lock -= dt;
    if (!practice && (clock -= dt) <= 0) {
      clock = 0;
      if (shootout)
        endShot(false);
      else
        stop(Break, "Period over", 1.8);
      return;
    }
    for (int t = 0; t < 2; t++) {
      int chase = nearest(t);
      if (!present(active[t]))
        active[t] = chase;
      if (inputs[t].swap && owner != active[t] && !shootout)
        active[t] = nearest(t, active[t]);
      for (int i = t * 6; i < t * 6 + 6; i++) {
        auto &u = a[i];
        u.penalty -= dt;
        if (!present(i))
          continue;
        if (hazards() && !activeSpell(t, 3) && hazardPhase() > 6 &&
            i % 6 != 5 && u.down <= 0 && u.dodge <= 0) {
          for (int s : {-1, 1})
            if ((u.p - trap(s)).len() < 1.85f) {
              if (owner == i)
                release(V{float(s * 8), 3}, 2);
              u.v = V{float(s * 7), float(s * 4)};
              u.down = arenaId % 3 == 2 ? .45f : 1.12f;
              if (arenaId % 3 == 2) {
                u.energy = 0;
                u.cool = 2;
              }
              u.energy *= .65f;
              event = 4;
            }
        }
        if (i % 6 == 5) {
          float target = clamp(.68f * puck.z + vel.z * .04f, -1.46f, 1.46f);
          if (shootout || (practiceGoalie && t == 0)) {
            if (t < humans)
              target = inputs[t].move.z * 1.65f;
            else if (owner < 0)
              target = (attempt % 3 == 0 ? 1.f : -1.f) * 1.44f;
            else
              target = 0;
          }
          u.p.z += clamp(target - u.p.z, -goalieSpeed * dt, goalieSpeed * dt);
          continue;
        }
        act(i, (humans > t && i == active[t] && !(practiceGoalie && t == 0))
                   ? inputs[t]
                   : bot(i, chase, humans == 1 && t == 1));
        if (phase != Live)
          return;
        for (int j = 0; j < i; j++)
          if (present(j) && j % 6 != 5) {
            V d = u.p - a[j].p;
            if (d.len() < 1.08) {
              V push = d.unit() * ((1.08f - d.len()) * .5f);
              u.p = u.p + push;
              a[j].p = a[j].p - push;
            }
          }
      }
    }
    physics();
    if (shootout && phase == Live && owner < 0 && last >= 0 &&
        vel.x * signFor(last) < 0)
      endShot(false);
  }
};
