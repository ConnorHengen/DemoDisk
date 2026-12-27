// Included in Arcana so draft and constructed play use the same card
// definitions.
enum Table { Closed, Editor, Match, Summary } table = Closed;
int opponent = 0;
const char *houses[5] = {"EMBER", "TIDE", "THORN", "IRON", "ECLIPSE"};
string logbook[4];
int book = 0, cursor = 0, turn = 0, timer = 0, focus = 0;
bool cycling = false;
bool inspectDeck = false;
bool attacking = false, spent = false, retreated = false;
string notice;
struct Unit {
  int id, hp, charge = 0, ward = 0;
  explicit Unit(int n) : id(n), hp(38 + 6 * (n % 4)) {}
  int force() const { return 11 + 3 * (3 - id % 4) + min(4, charge) * 3; }
};
struct Team {
  vector<int> draw, grip;
  vector<Unit> field;
  int points = 0;
  void take() {
    if (!draw.empty() && grip.size() < 10) {
      grip.push_back(draw.back());
      draw.pop_back();
    }
  }
};
Team human, rival;
#include "pointer.hpp"
int *list() { return records.lists[book]; }
int quantity(int id) {
  return min(2, max(records.owned[id], records.cards[id] ? 1 : 0));
}
int countCards() {
  int total = 0;
  for (int i = 0; i < 78; i++)
    total += list()[i];
  return total;
}
bool legal() {
  bool major = false;
  for (int i = 0; i < 78; i++) {
    if (list()[i] < 0 || list()[i] > quantity(i))
      return false;
    if (i < 22 && list()[i])
      major = true;
  }
  return major && countCards() == 20;
}
void starter() {
  if (records.starter)
    return;
  for (int i = 0; i < 78; i++)
    if (i < 22 || (i - 22) % 14 < 4) {
      records.owned[i] = max(1, records.owned[i]);
      records.cards[i] |= 1;
    }
  records.starter = 1;
  save();
}
void assemble() {
  fill_n(list(), 78, 0);
  for (int base : {0, 22}) {
    vector<int> options;
    for (int i = base; i < (base ? 78 : 22); i++)
      for (int j = 0; j < quantity(i); j++)
        options.push_back(i);
    shuffle(options.begin(), options.end(), rng);
    for (int i = 0; i < min(int(options.size()), base ? 12 : 8); i++)
      list()[options[i]]++;
  }
  save();
}
void dealTeam(Team &side, bool player) {
  side = {};
  if (player) {
    for (int i = 0; i < 78; i++)
      for (int j = 0; j < list()[i]; j++)
        side.draw.push_back(i);
  } else {
    int lead = opponent * 4;
    for (int i = 0; i < 8; i++)
      side.draw.push_back((lead + i) % 22);
    for (int i = 0; i < 12; i++)
      side.draw.push_back(22 +
                          14 * (opponent == 4 ? i % 4
                                : i < 8       ? opponent
                                              : (opponent + 1) % 4) +
                          (i + opponent) % 14);
  }
  shuffle(side.draw.begin(), side.draw.end(), rng);
  auto it =
      find_if(side.draw.begin(), side.draw.end(), [](int n) { return n < 22; });
  side.field.emplace_back(*it);
  side.draw.erase(it);
  for (int i = 0; i < 4; i++)
    side.take();
}
void beginMatch() {
  for (auto &msg : logbook)
    msg.clear();
  dragging = -1;
  reviewLog = wardCast = false;
  dealTeam(human, true);
  dealTeam(rival, false);
  table = Match;
  turn = timer = focus = cursor = 0;
  spent = retreated = attacking = false;
  notice = "ATTACH ENERGY OR PLAY FROM HAND";
}
void playSupport(Team &side, Team &enemy, int n) {
  auto &u = side.field.front();
  auto &v = enemy.field.front();
  int strength = 4 + (n - 22) % 14;
  switch ((n - 22) / 14) {
  case 0:
    v.hp -= strength;
    break;
  case 1:
    u.hp = min(Unit(u.id).hp, u.hp + strength);
    break;
  case 2:
    v.ward = 0;
    v.hp -= strength / 2;
    break;
  case 3:
    u.ward += strength;
    break;
  }
}
bool knockout(Team &side, Team &enemy) {
  if (enemy.field.front().hp > 0)
    return false;
  enemy.field.erase(enemy.field.begin());
  side.points++;
  focus = 0;
  fx(49);
  if (side.points == 3 || enemy.field.empty()) {
    table = Summary;
    notice = &side == &human ? "VICTORY" : "DEFEAT";
    if (&side == &human) {
      auto prize = randomCard(theme);
      records.owned[prize.id] = min(2, quantity(prize.id) + 1);
      records.cards[prize.id] |= 1 << prize.rarity;
      notice += "   /   WON " + title(prize.id);
      save();
    }
    return true;
  }
  return false;
}
void hit(Team &side, Team &enemy) {
  auto &u = side.field.front();
  auto &v = enemy.field.front();
  if (&side == &human && wardCast) {
    u.ward = min(30, u.ward + 9);
    u.charge--;
    v.hp -= 6;
    notice = "AEGIS   6 PIERCE   +9 WARD";
    fx(36);
  } else {
    int damage = u.force() + ((u.id + 1) % 4 == v.id % 4 ? 5 : 0);
    // Each familiar has a signature attack rider.
    switch (u.id) {
    case 0:
      if (side.grip.empty())
        side.take();
      break;
    case 1:
      damage += side.grip.size() / 2;
      break;
    case 2:
      u.ward += u.charge;
      break;
    case 3:
      for (auto &ally : side.field)
        ally.hp = min(Unit(ally.id).hp, ally.hp + 2);
      break;
    case 4:
      damage += side.field.size();
      break;
    case 5:
      if (side.field.size() > 1)
        side.field[1].charge++;
      break;
    case 6:
      if (side.field.size() > 1)
        u.hp = min(Unit(u.id).hp, u.hp + 4);
      break;
    case 7:
      if (!side.points)
        damage += 4;
      break;
    case 8:
      if (u.hp < 20)
        damage += 8;
      break;
    case 9:
      if (side.field.size() == 1)
        u.ward += 6;
      break;
    case 10:
      damage += rng() % 8;
      break;
    case 11:
      damage += min(v.ward, 10);
      break;
    case 12:
      if (u.hp > 6) {
        u.hp -= 5;
        damage += 9;
      }
      break;
    case 13:
      if (v.hp <= 18)
        damage += 12;
      break;
    case 14:
      u.hp = min(Unit(u.id).hp, u.hp + 3);
      break;
    case 15:
      if (v.charge > 1)
        v.charge--;
      break;
    case 16:
      v.ward = 0;
      break;
    case 17:
      u.ward += 4;
      break;
    case 18:
      damage += min(6, v.charge * 2);
      break;
    case 19:
      if (turn % 2 == 0)
        damage += 6;
      break;
    case 20:
      damage += enemy.points * 4;
      break;
    case 21:
      if (side.draw.empty())
        damage += 12;
      break;
    }
    int soak = min(damage, v.ward);
    v.ward -= soak;
    v.hp -= damage - soak;
    notice = title(u.id) + "   /   " + num(damage - soak) + " DAMAGE";
    fx(37);
  }
  for (int i = 3; i > 0; i--)
    logbook[i] = logbook[i - 1];
  logbook[0] = string(&side == &human ? "YOU   " : "CPU   ") + notice;
}
bool wardCast = false, reviewLog = false;
void constructed(Input k) {
  if (table == Summary) {
    if (k.a || k.b) {
      table = Editor;
      notice = "";
      cursor = 0;
    }
    return;
  }
  if (table == Editor) {
    if (k.fire && !cycling)
      opponent = (opponent + 1) % 5;
    cycling = k.fire;
    inspectDeck = k.grip;
    if (inspectDeck)
      return;
    if (k.b) {
      table = Closed;
      return;
    }
    if (k.action) {
      book = (book + 1) % 3;
      notice = "";
    }
    if (k.step)
      cursor = (cursor + 78 + k.step * (k.dy ? 6 : 1)) % 78;
    int &n = list()[cursor];
    if (k.a) {
      if (n)
        n--;
      else
        notice = "NO COPY IN DECK";
      save();
    }
    if (k.x) {
      if (n < quantity(cursor) && countCards() < 20) {
        n++;
        notice = "";
        fx(36);
      } else
        notice = "LIMIT REACHED OR CARD UNOWNED";
      save();
    }
    if (k.use) {
      if (k.aim) {
        assemble();
        notice = "AUTO BUILT";
      } else if (legal())
        beginMatch();
      else
        notice = "NEED 20 CARDS AND A MAJOR";
    }
    return;
  }
  if (timer) {
    dragging = -1;
    if (--timer)
      return;
    if (attacking) {
      if (knockout(human, rival))
        return;
      for (int i = int(rival.grip.size()) - 1; i >= 0; i--)
        if (rival.grip[i] < 22 && rival.field.size() < 4) {
          rival.field.emplace_back(rival.grip[i]);
          rival.grip.erase(rival.grip.begin() + i);
        }
      rival.take();
      auto it = find_if(rival.grip.begin(), rival.grip.end(),
                        [](int n) { return n >= 22; });
      if (it != rival.grip.end()) {
        playSupport(rival, human, *it);
        rival.grip.erase(it);
        if (knockout(rival, human))
          return;
      }
      rival.field.front().charge++;
      hit(rival, human);
      attacking = false;
      timer = 38;
    } else {
      if (knockout(rival, human))
        return;
      spent = retreated = false;
      turn++;
      human.take();
      cursor = focus = 0;
    }
    return;
  }
  reviewLog = k.grip;
  if (reviewLog)
    return;
  wardCast = k.aim;
  int size = int(human.grip.size());
  if (k.step && size)
    cursor = (cursor + size + k.step) % size;
  if (k.action)
    focus = (focus + 1) % human.field.size();
  if (k.use && spent)
    notice = "ONE ENERGY PER TURN";
  if (k.use && !spent) {
    human.field[focus].charge++;
    spent = true;
    fx(36);
    notice = "ENERGY ATTACHED";
  }
  if (k.b)
    notice = !focus      ? "CHOOSE A RESERVE"
             : retreated ? "ALREADY RETREATED"
                         : "NEED ONE ENERGY";
  if (k.b && focus && !retreated && human.field[0].charge) {
    human.field[0].charge--;
    swap(human.field[0], human.field[focus]);
    retreated = true;
    focus = 0;
    notice = "RETREATED";
  }
  if (k.a && size) {
    dragging = -1;
    int n = human.grip[cursor];
    if (n < 22 && human.field[focus].id == n) {
      auto &u = human.field[focus];
      u.hp = min(Unit(n).hp, u.hp + 15);
      u.charge++;
      u.ward += 5;
      fx(49);
    } else if (n < 22) {
      if (human.field.size() >= 4) {
        notice = "RESERVES FULL";
        return;
      }
      human.field.emplace_back(n);
    } else
      playSupport(human, rival, n);
    human.grip.erase(human.grip.begin() + cursor);
    cursor = 0;
    fx(36);
    notice = title(n);
    if (knockout(human, rival))
      return;
  }
  if (k.x) {
    dragging = -1;
    attacking = true;
    timer = 38;
    if (human.field.front().charge)
      hit(human, rival);
    else
      notice = "PASS   /   NO ENERGY";
  }
}
string textFor(int n) {
  static const char *traits[] = {
      "DRAW IF EMPTY", "HAND POWER",   "ENERGY WARD",   "HEAL PARTY",
      "TEAM POWER",    "CHARGE BENCH", "BOND HEAL",     "FIRST BLOOD",
      "LOW HP RAGE",   "SOLO WARD",    "ROLL +0-7",     "PUNISH WARD",
      "PAY 5 HP",      "EXECUTE",      "HEAL 3",        "DRAIN ENERGY",
      "BREAK WARD",    "WARD 4",       "PUNISH ENERGY", "EVEN TURN",
      "REVENGE",       "EMPTY PILE"};
  if (n < 22)
    return title(n) + "   HP " + num(Unit(n).hp) + "   HIT " +
           num(Unit(n).force() + 3) + "   " + traits[n];
  string effects[] = {"DAMAGE", "HEAL", "BREAK WARD + HIT", "ARMOUR"};
  int value = 4 + (n - 22) % 14;
  return title(n) + "   " + effects[(n - 22) / 14] + " " +
         num((n - 22) / 14 == 2 ? value / 2 : value);
}
void displayTable() {
  box(10, 26, 620, 301, ink, 195);
  if (table == Summary) {
    turbo(notice, 320, 143, 2, gold);
    label("A    DECK EDITOR", 320, 220);
    return;
  }
  if (table == Editor && inspectDeck) {
    turbo("DECK 0" + num(book + 1) + "    /    " + num(countCards()) + " OF 20",
          320, 40, 2, gold);
    int cell = 0;
    for (int i = 0; i < 78; i++)
      if (list()[i]) {
        label(num(list()[i]) + "   " + title(i), cell < 10 ? 159 : 467,
              78 + 21 * (cell % 10), 1.5, i < 22 ? gold : white);
        cell++;
      }
    label("RELEASE L1 TO RETURN", 320, 301, 1.4, cyan);
    return;
  }
  if (table == Editor) {
    turbo("GRIMOIRE 0" + num(book + 1) + "    /    " + num(countCards()) +
              " OF 20",
          320, 37, 2, gold);
    label(string("R2  CPU   ") + houses[opponent], 540, 57, 1.18, cyan);
    int start = (cursor / 12) * 12;
    for (int i = start; i < min(start + 12, 78); i++) {
      float x = 58 + (i - start) % 6 * 74, y = 74 + (i - start) / 6 * 89;
      box(x - 34, y - 4, 68, 86,
          i == cursor ? gold
          : list()[i] ? cyan
                      : 0x48355a);
      box(x - 32, y - 2, 64, 82, ink);
      if (i < 22)
        creature(i, 0, x, y + 58, 58);
      else
        show({i, theme, 0}, x, y, .42, false);
      label(num(list()[i]) + " / " + num(quantity(i)), x, y + 63, 1.2,
            quantity(i) ? white : 0x786888);
    }
    if (cursor < 22)
      creature(cursor, 0, 540, 225, 151);
    else
      show({cursor, theme, 0}, 540, 77, 1, true);
    label(textFor(cursor), 320, 253, 1.55, gold);
    label(notice.empty() ? "IN / OWNED   R1 SWITCH   HOLD L1 LIST" : notice,
          320, 282, 1.28, cyan);
    label("X ADD    A REMOVE    L2 + Y AUTO    Y DUEL    B BACK", 320, 305,
          1.28);
    return;
  }
  for (int j = 0; j < 2; j++) {
    auto &s = j ? rival : human;
    float x = j ? 475 : 165;
    auto &u = s.field.front();
    label(string(j ? "RIVAL   " : "YOU   ") + num(s.points) + " / 3    " +
              title(u.id),
          x, 36, 1.5, gold);
    bool casting = timer > 0 && attacking != bool(j);
    creature(u.id, j, x, 180, 121, casting);
    box(x - 68, 174, 136, 5, 0x541931);
    box(x - 68, 174, 136.f * min(Unit(u.id).hp, max(0, u.hp)) / Unit(u.id).hp,
        5, j ? 0xff7353 : cyan);
    if (casting)
      for (int k = 0; k < 10; k++) {
        float f = clamp((38 - timer - k) / 26.f, 0.f, 1.f);
        oval(x + (j ? -310 : 310) * f, 132 - 47 * sin(f * 3.14159f) + k,
             6 - k * .45, 4, j ? gold : cyan);
      }
    label("HP " + num(max(0, u.hp)) + "   WARD " + num(u.ward) + "   ENERGY " +
              num(u.charge),
          x, 183, 1.23, !j && !focus ? cyan : white);
    for (int i = 1; i < int(s.field.size()); i++) {
      float pos = j ? 600 : 40, base = 86 + i * 39;
      if (!j && i == focus)
        box(pos - 19, base - 36, 38, 38, 0x315771);
      creature(s.field[i].id, j, pos, base, 36);
    }
  }
  if (dragging >= 0 && dragging < int(human.grip.size())) {
    int id = human.grip[dragging];
    box(pointerX - 28, pointerY - 43, 56, 86, ink, 228);
    if (id < 22)
      creature(id, 0, pointerX, pointerY + 28, 61);
    else
      show({id, theme, 0}, pointerX, pointerY - 39, .58, true);
  }
  label("TURN " + num(turn + 1), 320, 60, 1.4);
  label(spent ? "USED" : "ENERGY", 320, 95, 1.3, cyan);
  if (!timer) {
    auto &u = human.field.front();
    auto &v = rival.field.front();
    int base = u.force() + ((u.id + 1) % 4 == v.id % 4 ? 5 : 0);
    label(!u.charge  ? "PASS"
          : wardCast ? "PIERCE 6"
                     : "BASE " + num(max(0, base - v.ward)),
          320, 126, 1.15, gold);
  }
  label("PILE " + num(human.draw.size()), 320, 156, 1.1);
  label(wardCast ? "AEGIS 6 +9" : "L2 AEGIS", 320, 174, 1.12, gold);
  label(notice, 320, 202, 1.35, gold);
  int n = human.grip.size();
  for (int i = 0; i < n; i++) {
    int id = human.grip[i];
    float x = 320 + (i - (n - 1) * .5f) * 56;
    if (i == cursor)
      box(x - 25, 220, 50, 58, gold);
    if (id < 22)
      creature(id, 0, x, 273, 47);
    else
      show({id, theme, 0}, x, 223, .36, false);
  }
  if (n)
    label(human.grip[cursor] == human.field[focus].id
              ? "FUSE   HEAL 15   ENERGY +1   WARD +5"
              : textFor(human.grip[cursor]),
          320, 283, 1.3);
  label("A PLAY   R1 TARGET   Y ENERGY   B SWAP   X ATTACK / PASS", 320, 306,
        1.25, cyan);
  if (reviewLog) {
    box(68, 72, 504, 198, ink, 243);
    turbo("LAST STRIKES", 320, 91, 2, gold);
    for (int i = 0; i < 4; i++)
      label(logbook[i], 320, 130 + i * 30, 1.6);
  }
}
