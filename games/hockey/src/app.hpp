#include "view.hpp"
enum Screen {
  Home,
  Setup,
  Arena,
  Options,
  Controls,
  Roster,
  Bracket,
  Match,
  Paused,
  Result,
  Credits
};
const string modes[] = {"Exhibition", "Feudal Cup", "Practice", "Shootout"};
const string actions[] = {"Up",          "Down",  "Left",   "Right",
                          "Pass",        "Shoot", "Check",  "Sprint",
                          "Deke / poke", "Stop",  "Switch", "Lift puck"};
struct App : Art {
  Screen page = Home, back = Home;
  int row = 0, mode = 0, club[2]{9, 7}, venue = 9, humans = 1, length = 1,
      cam = 0, volume[3]{6, 8, 8}, res = 1;
  int keys[2][12] = {
      {SDL_SCANCODE_W, SDL_SCANCODE_S, SDL_SCANCODE_A, SDL_SCANCODE_D,
       SDL_SCANCODE_J, SDL_SCANCODE_K, SDL_SCANCODE_L, SDL_SCANCODE_LSHIFT,
       SDL_SCANCODE_U, SDL_SCANCODE_SPACE, SDL_SCANCODE_I, SDL_SCANCODE_O},
      {SDL_SCANCODE_UP, SDL_SCANCODE_DOWN, SDL_SCANCODE_LEFT,
       SDL_SCANCODE_RIGHT, SDL_SCANCODE_KP_1, SDL_SCANCODE_KP_2,
       SDL_SCANCODE_KP_3, SDL_SCANCODE_RSHIFT, SDL_SCANCODE_KP_4,
       SDL_SCANCODE_RCTRL, SDL_SCANCODE_KP_5, SDL_SCANCODE_KP_6}};
  int buttons[8] = {12, 6, 8, 16, 11, 10, 12, 9};
  bool flick[2]{};
  bool classic = false, capture = false, won = false, champ = false,
       quit = false;
  Game g;
  Cup cup;
  std::array<Command, 2> pending{};
  float held[2]{}, acc = 0;
  V focus;
  std::deque<V> trails;
  std::deque<Game> tape;
  float replay = -1;
  string path;
  int seconds() { return 30 << length; }
  void save() {
    Json data = {{"bracket", cup.field},    {"round", cup.round},
                 {"volume", volume},        {"keys", keys},
                 {"skillButtons", buttons}, {"camera", cam},
                 {"classic", classic},      {"length", length}};
    if (!test)
      std::ofstream(path) << data.dump(2);
  }
  void load() {
    path = savePath + ".ice";
    if (test)
      return;
    try {
      Json d;
      std::ifstream(path) >> d;
      cup.field = d.at("bracket").get<std::vector<int>>();
      cup.round = d.at("round");
      if (cup.round < 0 || cup.round > 3 ||
          (!cup.field.empty() &&
           cup.field.size() != std::array<size_t, 4>{10, 8, 4, 2}[cup.round]))
        cup.field.clear();
      for (int n : cup.field)
        if (n < 0 || n >= 10) {
          cup.field.clear();
          break;
        }
      for (int t = 0; t < 2; t++)
        for (int i = 0; i < 12; i++)
          keys[t][i] = clamp(d.at("keys").at(t).at(i).get<int>(), 1, 348);
      for (int j = 0; j < 8; j++)
        if (d.contains("skillButtons"))
          buttons[j] = clamp(d.at("skillButtons").at(j).get<int>(), 1, 17);
      for (int j = 0; j < 3; j++)
        volume[j] = clamp(d.at("volume").at(j).get<int>(), 0, 10);
      cam = clamp(d.at("camera").get<int>(), 0, 2);
      classic = d.at("classic");
      length = clamp(d.at("length").get<int>(), 0, 3);
    } catch (...) {
      cup.field.clear();
    }
  }
  void levels() {
    if (audio)
      for (int i = 0; i < 21; i++)
        SetSoundVolume(sounds[i], volume[i == 0 || (i >= 7 && i != 20) ? 0
                                         : i == 1 || i == 20           ? 2
                                                                       : 1] *
                                      (i == 20   ? .028f
                                       : i == 19 ? .038f
                                                 : .085f));
  }
  void go(Screen s) {
    page = s;
    row = 0;
    capture = false;
  }
  void bracket() {
    club[0] = cup.field[0];
    club[1] = cup.field[1];
    venue = club[1];
    mode = 1;
    humans = 1;
    go(Bracket);
  }
  void start() {
    if (audio) {
      for (int i = 0; i < 21; i++)
        if (IsSoundValid(sounds[i]))
          StopSound(sounds[i]);
    }
    go(Match);
    g = Game{};
    g.seed = GetRandomValue(1, 1000000000);
    g.practice = mode == 2;
    g.shootout = mode == 3;
    g.classic = classic;
    g.arenaId = venue;
    for (int t = 0; t < 2; t++)
      g.school[t] = club[t] % 4;
    g.duration = g.clock = seconds();
    g.reset();
    for (int i = 0; i < 12; i++) {
      auto &p = teams[club[i / 6]]["players"][i % 6];
      g.a[i].speed = p["speed"];
      g.a[i].power = p["power"];
    }
    Json balance;
    std::ifstream(asset("balance.json")) >> balance;
    g.grace = balance.value("cpu_grace", .82f);
    g.chaseSpeed = balance.value("cpu_speed", .85f);
    g.reaction = balance.value("cpu_reaction", .17f);
    g.pace = balance.at("skating_speed");
    g.sprint = balance.at("sprint_multiplier");
    g.penaltyTime = balance.at("penalty_seconds");
    g.passSpeed = balance.at("pass_speed");
    g.wrist = balance.at("wrist_speed");
    g.bonus = balance.at("charge_bonus");
    g.goalieSpeed = balance.at("goalie_speed");
    g.bufferTime = balance.at("shot_buffer");
    g.recovery = balance.at("check_recovery");
    pending = {};
    focus = {};
    held[0] = held[1] = acc = 0;
    trails.clear();
    tape.clear();
    replay = -1;
    champ = false;
  }
  void finish() {
    won = g.shootout ? g.duel[0] > g.duel[1] : g.score[0] > g.score[1];
    if (mode == 1) {
      if (won)
        cup.advance();
      champ = won && cup.field.size() == 1;
      if (champ || !won)
        cup.field.clear();
      save();
    }
    play(won ? 7 : 8);
    go(Result);
  }
  bool pad(int b) {
    return IsGamepadAvailable(0) && IsGamepadButtonPressed(0, b);
  }
  Command read(int t) {
    int id = humans == 2 && IsGamepadAvailable(0) && !IsGamepadAvailable(1)
                 ? (t ? 0 : -1)
                 : t;
    bool has = id >= 0 && IsGamepadAvailable(id);
    auto key = [&](int k, bool once = false) {
      return (once ? IsKeyPressed(keys[t][k]) : IsKeyDown(keys[t][k])) ||
             (k >= 4 && has &&
              (once ? IsGamepadButtonPressed(id, buttons[k - 4])
                    : IsGamepadButtonDown(id, buttons[k - 4])));
    };
    Command c;
    c.move = {float(key(3) - key(2)), float(key(1) - key(0))};
    V aim;
    if (has) {
      V axis = {GetGamepadAxisMovement(id, 0), GetGamepadAxisMovement(id, 1)};
      if (axis.len() > .2)
        c.move = axis;
      aim = {GetGamepadAxisMovement(id, 2), GetGamepadAxisMovement(id, 3)};
    }
    if (c.move.len() > 1)
      c.move = c.move.unit();
    if (cam != 2)
      c.move = {-c.move.z, c.move.x};
    c.pass = key(4, true);
    c.swap = key(10, true) && g.owner != g.active[t];
    c.brake = key(9);
    c.hit = key(6, true);
    c.trick = key(8, true);
    c.high = key(11);
    c.sprint = key(7);
    float forward = t ? aim.z : -aim.z;
    if (cam == 2)
      forward = t ? -aim.x : aim.x;
    if (aim.len() < .32)
      flick[t] = false;
    bool carrying = g.owner == g.active[t];
    if (!flick[t] && forward > .62f) {
      if (carrying) {
        c.shoot = true;
        c.charge = std::max(.28f, held[t]);
      } else
        c.hit = true;
      held[t] = 0;
      flick[t] = true;
    } else if (!flick[t] && fabsf(cam == 2 ? aim.z : aim.x) > .76f &&
               carrying) {
      c.trick = true;
      flick[t] = true;
    }
    if (key(5) || (forward < -.48f && !flick[t]))
      held[t] = std::min(1.f, held[t] + GetFrameTime() * 1.65f);
    else if (held[t] > 0) {
      c.shoot = true;
      c.charge = held[t];
      held[t] = 0;
    }
    return c;
  }
  void update() {
    if (replay >= 0) {
      replay += GetFrameTime() * 75;
      if (replay >= tape.size())
        replay = -1;
      return;
    }
    auto &cmd = pending;
    for (int t = 0; t < humans; t++) {
      Command old = cmd[t];
      cmd[t] = read(t);
      auto &now = cmd[t];
      now.pass |= old.pass;
      now.swap |= old.swap;
      now.hit |= old.hit;
      now.trick |= old.trick;
      if (old.shoot) {
        now.shoot = true;
        now.charge = old.charge;
      }
      if (cmd[t].brake && g.a[g.active[t]].v.len() > 6 && audio &&
          !IsSoundPlaying(sounds[5]))
        play(5);
    }
    acc += std::min(.15f, GetFrameTime());
    while (acc >= Game::dt) {
      acc -= Game::dt;
      if (g.phase == Drop)
        tape.clear();
      if (g.phase == Live) {
        tape.push_back(g);
        if (tape.size() > 250)
          tape.pop_front();
      }
      g.tick(cmd, humans);
      if (g.phase == Goal && g.event == 1 && !g.practice && tape.size() > 6) {
        tape.push_back(g);
        play(1);
        replay = 0;
        acc = 0;
        break;
      }
      for (auto &c : cmd)
        c.pass = c.swap = c.shoot = c.hit = c.trick = false;
      if (g.event)
        play(g.event);
      if (g.phase == Finished) {
        finish();
        return;
      }
    }
    if (g.phase == Live)
      for (int i = 0; i < 12; i++)
        if (g.present(i) && g.a[i].v.len() > 5) {
          trails.push_back(g.a[i].p);
          if (trails.size() > 450)
            trails.pop_front();
        }
    V target = g.puck + g.vel * .14f;
    if (cam != 2) {
      target.z *= .48f;
      target.x += clamp(g.puck.x * .19f, -2.45f, 2.45f);
    }
    target.x = clamp(target.x, -22.f, 22.f);
    target.z = clamp(target.z, -8.f, 8.f);
    focus = focus + (target - focus) * std::min(1.f, GetFrameTime() * 6);
  }
  void box(int x, int y, int w, int h, Color c = navy) {
    DrawRectangle(x - 2, y - 2, w + 4, h + 6, Fade(BLACK, .66f));
    DrawRectangleGradientV(x, y, w, h, ColorBrightness(c, .17f), c);
    DrawRectangleLines(x, y, w, h, gold);
    DrawRectangleLines(x + 3, y + 3, w - 6, h - 6, Fade(gold, .47f));
    for (int dx : {4, w - 4})
      for (int dy : {4, h - 4})
        DrawCircle(x + dx, y + dy, 2.7, gold);
  }
  void game() {
    bool review = replay >= 0;
    const auto &g = review ? tape[size_t(replay)] : this->g;
    V focus = review ? g.puck : this->focus;
    float elevation = cam == 1 ? 28.f : 20.4f;
    Camera3D camera{xyz(focus, elevation) +
                        Vector3{cam == 1 ? -6.f : -13.8f, 0, 0},
                    xyz(focus),
                    {0, 1, 0},
                    44,
                    CAMERA_PERSPECTIVE};
    if (cam == 2)
      camera.position = xyz(focus, 17) + Vector3{0, 0, 19};
    if (review)
      camera.position = xyz(focus, 8) + Vector3{5, 0, 11};
    ClearBackground({105, 141, 185, 255});
    BeginMode3D(camera);

    auto athlete = [&](int i) {
      int t = i / 6;
      skater(body[club[t]][t == 1 && club[t] == club[0]], g.a[i],
             g.time * 10 + i, i % 6 == 5,
             g.phase == Goal && g.puck.x * signFor(i) > 0, i % 2,
             i % 6 == 5 ? 1.44f : 1.28f + .06f * (i % 3), false,
             teams[club[t]]["players"][i % 6]["number"]);
    };
    arena(venue);
    if (g.hazards() && g.hazardPhase() > 4) {
      for (int s : {-1, 1}) {
        V c = g.trap(s);
        for (int j = 0; j < 16; j++) {
          float t = j * PI / 8;
          DrawSphereEx(xyz(c + V{cosf(t), sinf(t)} * 1.8f, .08), .12, 4, 3,
                       g.hazardPhase() > 6 ? wine : gold);
        }
        if (g.hazardPhase() > 6)
          for (int j = -1; j <= 1; j++)
            if (g.arenaId % 3 == 1)
              DrawSphereEx(xyz(c + V{float(j), 0}, .52), .6, 8, 6, gold);
            else
              DrawCylinder(xyz(c + V{float(j), 0}, .52), .28, .03, 1, 6,
                           g.arenaId % 3 == 2 ? snow : wine);
      }
    }
    if (!g.shootout) {
      Player referee;
      referee.face = {.23f, 1};
      referee.p = g.phase == Drop ? g.spot + V{0, -1.3f}
                                  : V{clamp(g.puck.x * .74f, -19.f, 19.f), -11};
      skater(ref, referee, 0, false, false, false, 1.16, true);
    }
    for (auto v : trails)
      DrawLine3D(xyz(v, .016), xyz(v + V{.23, .06}, .016), Fade(WHITE, .46));
    for (int i = 0; i < 12; i++)
      if (g.present(i)) {
        auto u = g.a[i];
        DrawCylinder(xyz(u.p, .04), .61, .61, .012, 14, Fade(navy, .24));
        for (int k = 1; k <= 3; k++)
          DrawCylinder(xyz(u.p + V{-.12f * k, .06f * k}, .045f + .004f * k),
                       .51f + k * .064f, .51f + k * .064f, .006f, 18,
                       Fade(navy, .066f));
        athlete(i);
        if (g.hazards() && g.spell[i / 6] > 0)
          for (int j = 0; j < 6; j++) {
            float a = g.time * 5 + j * PI / 3;
            DrawSphereEx(xyz(u.p + V{cosf(a), sinf(a)} * .82f,
                             .29f + .16f * sinf(2 * a)),
                         .07f, 4, 3,
                         g.school[i / 6] == 0   ? wine
                         : g.school[i / 6] == 1 ? snow
                                                : gold);
          }
        if (g.hazards() && u.down > .45f)
          for (int j = 0; j < 5; j++) {
            float a = 1.25f * j + u.down;
            DrawSphereEx(
                xyz(u.p + V{cosf(a), sinf(a)} * .88f, 1.1f + .3f * sinf(a * 3)),
                .1f, 4, 3, gold);
          }

        if (u.v.len() > 7)
          for (int n = 0; n < 11; n++) {
            float age = fmodf(g.time * 4 + n * .091f, 1.f);
            V spray = u.p - u.v * (age * .123f) +
                      u.face.side() * (sinf(n * 24.f) * (.31f + .42f * age));
            DrawSphereEx(xyz(spray, .06f + .29f * sinf(age * PI)),
                         .054f * (1 - age), 3, 3, WHITE);
          }
      }
    DrawCylinder(xyz(g.puck, .08f + g.height), .255, .255, .17, 16, BLACK);
    EndMode3D();
    auto point =
        GetWorldToScreenEx(xyz(g.puck, .3f + g.height), camera, 1280, 720);
    DrawCircle(point.x, point.y, 9, WHITE);
    DrawCircle(point.x, point.y, 7, BLACK);
    for (int t = 0; t < humans; t++) {
      auto u = g.a[g.active[t]];
      if ((g.practiceGoalie && t == 0) || (g.shootout && g.attempt % 2 != t))
        u = g.a[t * 6 + 5];
      if (g.present(g.active[t]) || g.shootout) {
        auto p = GetWorldToScreenEx(xyz(u.p, 2), camera, 1280, 720);
        p.y -= 30;
        DrawTriangle({p.x - 11, p.y}, {p.x, p.y + 16}, {p.x + 11, p.y},
                     t ? BLUE : RED);
      }
      if (held[t] > 0 || u.energy < .45) {
        auto p = GetWorldToScreenEx(xyz(u.p, 3.3f), camera, 1280, 720);
        DrawRectangle(p.x - 21, p.y - 4, 42, 5, navy);
        DrawRectangle(p.x - 20, p.y - 3,
                      40 * (held[t] > 0 ? held[t] : u.energy), 3, gold);
      }
    }
    box(21, 18, 421, 56);
    const char *codes[] = {"NOR", "BNE", "JST", "FRE", "REV",
                           "ARC", "CRM", "IRN", "AZR", "LYN"};
    for (int t = 0; t < 2; t++) {
      int x = 51 + 141 * t;
      shield(club[t], x, 46, 46);
      heading(codes[club[t]], x + 56, 28, 25, snow);
      heading(to_string(g.shootout ? g.duel[t] : g.score[t]), x + 102, 24, 32);
      DrawRectangle(x + 116, 24, 1, 44, gold);
      for (int i = t * 6; i < t * 6 + 5; i++)
        if (g.a[i].penalty > 0)
          text("Penalty  " + to_string(int(ceil(g.a[i].penalty))), x + 50, 80,
               22, wine);
    }
    if (g.hazards()) {
      const char *names[] = {"DRAGON", "FROST", "SIEGE", "SHIELD"};
      for (int t = 0; t < 2; t++) {
        int x = 460 + 205 * t;
        box(x, 18, 195, 59);
        text(string(names[g.school[t]]) +
                 (g.spell[t] > 0 ? "  " + to_string(int(ceil(g.spell[t]))) + "s"
                  : g.mana[t] >= 100 ? " READY"
                                     : ""),
             x + 97, 22, 19, gold);
        DrawRectangle(x + 10, 49, int(1.7 * g.mana[t]), 6, gold);
        for (int j = 0; j < 3 - g.armour[g.active[t]]; j++)
          DrawRectangle(x + 10 + j * 22, 60, 17, 6, snow);
      }
      if (g.mana[0] >= 100)
        text("BRAKE + POKE    /    CAST", 640, 92, 21, gold);
      if (g.hazardPhase() > 4)
        text(g.arenaId % 3 == 0   ? "SPIKES"
             : g.arenaId % 3 == 1 ? "ROLLING FIRE"
                                  : "FROST TRAP",
             1010, 27, 26, wine);
    }
    int sec = int(ceil(g.clock));
    heading(g.practice ? "Practice"
                       : TextFormat("%02i:%02i", sec / 60, sec % 60),
            375, 38, 23, WHITE);
    heading(g.shootout      ? "SO"
            : g.period == 4 ? "OT"
                            : "P" + to_string(g.period),
            375, 20, 16);
    if (review)
      text("REPLAY     /     Enter to skip", 640, 573, 29, gold);
    if (g.practice && page == Match)
      text(g.practiceGoalie ? "G   /   Return to skating"
                            : "G   /   Train in goal",
           640, 610, 25, navy);
    if (g.shootout && page == Match)
      text("Attempt " + to_string(g.attempt + 1) + "    /    " +
               team(club[g.attempt % 2]) +
               " attack    /    Move across goal to guard",
           640, 610, 25, navy);
    if (g.phase != Live && page == Match) {
      box(450, 142, 380, 70);
      text(g.notice, 640, 150, 49, gold);
    }
  }
  string binding(int k) { return SDL_GetScancodeName(SDL_Scancode(k)); }
  int col = 0;
  void menu() {
    bool ok = IsKeyPressed(SDL_SCANCODE_RETURN) || pad(7),
         esc = IsKeyPressed(SDL_SCANCODE_ESCAPE) || pad(6);
    int d = int(IsKeyPressed(SDL_SCANCODE_DOWN) || pad(3)) -
            int(IsKeyPressed(SDL_SCANCODE_UP) || pad(1));
    int h = int(IsKeyPressed(SDL_SCANCODE_RIGHT) || pad(2)) -
            int(IsKeyPressed(SDL_SCANCODE_LEFT) || pad(4));
    if (audio)
      for (int j : {19, 20}) {
        if (page == Match) {
          if (!IsSoundPlaying(sounds[j]))
            play(j);
        } else if (IsSoundPlaying(sounds[j]))
          StopSound(sounds[j]);
      }
    if (page == Match) {
      if (audio && IsSoundPlaying(sounds[0]))
        StopSound(sounds[0]);
      if (g.practice && humans > 0 && (IsKeyPressed(SDL_SCANCODE_G) || pad(13)))
        g.practiceGoalie = !g.practiceGoalie;
      if (replay >= 0 && ok)
        replay = -1;
      else if (esc || pad(15) || IsKeyPressed(SDL_SCANCODE_P))
        go(Paused);
      else
        update();
      return;
    }
    if (page == Controls && capture) {
      int k = col == 2 ? GetGamepadButtonPressed() : GetKeyPressed();
      if (esc) {
        capture = false;
        return;
      }
      if (k > 0) {
        if (col == 2)
          buttons[row - 4] = k;
        else
          keys[col][row] = k;
        capture = false;
        save();
      }
      return;
    }
    if (audio && page != Paused && page != Result && !IsSoundPlaying(sounds[0]))
      play(0);
    int n = page == Home       ? 8
            : page == Setup    ? (mode == 1 ? 3 : 4)
            : page == Arena    ? 4
            : page == Paused   ? 4
            : page == Options  ? 7
            : page == Controls ? 12
                               : 1;
    row = (row + d + n) % n;
    if (d || h || ok || esc)
      play(6);
    if (page == Home) {
      if (esc) {
        quit = true;
        return;
      }
      if (ok) {
        if (row < 4) {
          mode = row;
          go(Setup);
          if (mode == 1)
            humans = 1;
        } else if (row == 4) {
          if (!cup.field.empty())
            bracket();
        } else if (row == 5) {
          back = Home;
          go(Options);
        } else if (row == 6)
          go(Credits);
        else
          quit = true;
      }
    } else if (page == Setup) {
      int teamsCount = mode == 1 ? 1 : 2;
      if (esc)
        go(Home);
      else if (row < teamsCount) {
        if (h) {
          club[row] = (club[row] + 10 + h) % 10;
          venue = club[0];
          play(9 + club[row]);
        }
        if (ok)
          row++;
      } else if (ok && row == teamsCount + 1)
        go(Roster);
      else if (ok) {
        if (mode == 1) {
          cup.start(club[0]);
          save();
          bracket();
        } else
          go(Arena);
      }
    } else if (page == Arena) {
      if (esc)
        go(Setup);
      else if (row == 3 && ok)
        start();
      else {
        if (h) {
          if (row == 0)
            venue = (venue + 10 + h) % 10;
          if (row == 1)
            humans = (humans + h + 3) % 3;
          if (row == 2)
            length = (length + h + 4) % 4;
        }
        if (ok)
          row = (row + 1) % 4;
      }
    } else if (page == Paused) {
      if (esc || (ok && row == 0))
        go(Match);
      else if (ok && row == 1)
        start();
      else if (ok && row == 2) {
        back = Paused;
        go(Options);
      } else if (ok)
        go(Home);
    } else if (page == Options) {
      if (esc) {
        save();
        go(back);
        return;
      }
      if (ok && row == 6) {
        go(Controls);
        return;
      }
      if (ok && !h)
        h = 1;
      if (h) {
        if (row == 0)
          classic = !classic;
        if (row == 1)
          cam = (cam + h + 3) % 3;
        if (row >= 2 && row <= 4) {
          int &v = volume[row - 2];
          v = clamp(v + h, 0, 10);
          levels();
        }
        if (row == 5) {
          res = (res + h + 4) % 4;
          if (IsWindowFullscreen())
            ToggleFullscreen();
          if (res == 3)
            ToggleFullscreen();
          else
            SetWindowSize(960 + res * 320, 540 + res * 180);
        }
      }
    } else if (page == Controls) {
      col = (col + h + 3) % 3;
      if (col == 2 && row < 4)
        col = 0;
      if (esc)
        go(Options);
      else if (ok) {
        while (GetKeyPressed()) {
        }
        capture = true;
      }
    } else if (page == Bracket) {
      if (esc)
        go(Home);
      else if (ok)
        start();
    } else if (page == Result && (esc || ok)) {
      if (mode == 1 && won && !champ)
        bracket();
      else
        go(Home);
    } else if (esc || ok)
      go(page == Roster ? Setup : Home);
  }
  void list(std::vector<string> items, float x, float y, int width,
            int gap = 52) {
    for (int i = 0; i < int(items.size()); i++) {
      bool on = row == i;
      if (on)
        box(x - width / 2, y, width, gap - 4, wine);
      text(items[i], x, y + 5, 29, on ? gold : snow);
      y += gap;
    }
  }
  void draw() {
    ClearBackground(navy);
    if (page == Match || page == Paused || page == Result) {
      game();
      if (page == Match)
        return;
      DrawRectangle(0, 0, 1280, 720, Fade(navy, .68));
      for (int t = 0; t < 2; t++) {
        int x = 175 + 930 * t;
        box(x - 133, 230, 266, 230);
        shield(club[t], x, 276, 74);
        text("Attempts   " + to_string(g.attempts[t]), x, 335, 24, gold);
        text("Passes   " + to_string(g.passes[t]), x, 375, 24, snow);
        text("Checks   " + to_string(g.checks[t]), x, 415, 24, snow);
      }
    } else {
      DrawRectangleGradientV(0, 0, 1280, 720, {7, 15, 33, 255},
                             {51, 79, 106, 255});
      for (int j = 0; j < 220; j++)
        DrawCircle((j * 893) % 1280,
                   int(fmod(j * 178.3 + GetTime() * (12 + j % 31), 720)),
                   1 + j % 2, Fade(WHITE, .19));
      if (page == Home) {
        SDL_RenderTexture(r, splash, nullptr, nullptr);
        string names[] = {"Exhibition",
                          "Feudal Cup",
                          "Practice",
                          "Shootout",
                          cup.field.empty() ? "No saved Cup" : "Continue Cup",
                          "Options",
                          "Credits",
                          "Return to Demo Disk"};
        for (int j = 0; j < 8; j++) {
          int y = 260 + 51 * j;
          if (row == j)
            box(93, y, 374, 48, wine);
          if (row == j) {
            DrawPoly({119.f, float(y + 24)}, 4, 7, 0, gold);
            DrawPoly({441.f, float(y + 24)}, 4, 7, 0, gold);
          }
          heading(names[j], 280, y + 5, 28,
                  row == j                      ? gold
                  : j == 4 && cup.field.empty() ? GRAY
                                                : snow);
        }
        text("Enter  /  Cross     Select", 280, 682, 21, gold);
        return;
      }
      if (page == Arena) {
        ClearBackground({97, 133, 185, 255});
        Camera3D look = {
            {-20, 13, 10}, {19, 1, 0}, {0, 1, 0}, 49, CAMERA_PERSPECTIVE};
        BeginMode3D(look);

        arena(venue);
        EndMode3D();
        DrawRectangleGradientV(0, 0, 1280, 215, navy, BLANK);
        DrawRectangleGradientV(0, 395, 1280, 325, BLANK, navy);
        heading("Choose arena", 640, 29, 47);
        box(290, 436, 700, 232);
        shield(venue, 373, 541, 116);
        auto name = teams[venue]["arena"].get<string>();
        list({"<   " + name + "   >",
              humans == 0   ? "CPU vs CPU"
              : humans == 1 ? "Player vs CPU"
                            : "Local two player",
              to_string(seconds()) + " second periods", "Drop the puck"},
             706, 447, 517, 52);
        text("Left / Right   Change      Enter / Cross   Select      Esc / "
             "Circle   Back",
             640, 679, 22, gold);
        return;
      }
      if (page == Setup) {
        for (int t = 0; t < 2; t++) {
          int x = t * 640;
          DrawRectangleGradientV(x, 0, 640, 720,
                                 ColorBrightness(color(club[t]), -.32f), navy);
          shield(club[t], t ? 1150 : 130, 309, 203);
        }

        BeginMode3D({{0, 1.61f, 4.31f},
                     {0, 1.37f, 0},
                     {0, 1, 0},
                     36,
                     CAMERA_PERSPECTIVE});
        for (int t = 0; t < 2; t++) {
          float s = t ? 1 : -1;
          Player u;
          u.p = {s * 1.05f, 0};
          u.face = {-.46f * s + .07f * sinf(GetTime()), 1};

          skater(body[club[t]][t == 1 && club[t] == club[0]], u,
                 GetTime() * 1.7f, false, false, t == 1, 1.16, false,
                 club[t] * 10 + 1);
        }
        EndMode3D();
      }
    }
    DrawRectangle(20, 20, 1240, 2, gold);
    DrawRectangle(20, 698, 1240, 2, gold);
    string hint = "Arrows   /   Select     -     Enter   /   Confirm     -     "
                  "Esc   /   Back";
    if (page == Setup) {
      DrawRectangleGradientV(0, 400, 1280, 145, BLANK, navy);
      DrawRectangle(0, 545, 1280, 175, navy);
      box(400, 21, 480, 67);
      heading("Choose sides", 640, 26, 44);
      for (int t = 0; t < 2; t++) {
        int x = t ? 960 : 320;
        box(x - 281, 491, 562, 82, row == t && !(mode == 1 && t) ? wine : navy);
        heading(t ? "Away" : "Home", x, 495, 20);
        string name = mode == 1 && t ? "Cup draw" : team(club[t]);
        text(mode == 1 && t ? name : "<   " + name + "   >", x, 516, 38, snow);
      }
      heading("VS", 640, 298, 55);
      int n = mode == 1 ? 1 : 2;
      box(265, 592, 368, 47, row == n ? wine : navy);
      box(647, 592, 368, 47, row == n + 1 ? wine : navy);
      heading(mode == 1 ? "Begin Cup" : "Choose arena", 449, 598, 25);
      heading("Rosters", 831, 598, 25);
      hint =
          "Left / Right    Change         Enter / Cross    Confirm         Esc "
          "/ Circle    Back";
    } else if (page == Options) {
      text("Options", 640, 60, 72, gold);
      list({classic ? "Classic Hockey" : "Feudal Mayhem",
            cam == 0   ? "End to end"
            : cam == 1 ? "High arcade"
                       : "Side broadcast",
            "Music   " + to_string(volume[0]),
            "Effects   " + to_string(volume[1]),
            "Crowd   " + to_string(volume[2]),
            std::array<string, 4>{"960 x 540", "1280 x 720", "1600 x 900",
                                  "Fullscreen"}[res],
            "Controls"},
           640, 177, 470, 58);
      hint = "Rule changes apply to new matches.     F11    Fullscreen";
    } else if (page == Controls) {
      text("Controls", 640, 32, 55, gold);
      text("Action", 340, 107, 26);
      text("Home", 580, 107, 26);
      text("Away", 774, 107, 26);
      text("Gamepad", 960, 107, 26);
      for (int j = 0; j < 12; j++) {
        int y = 148 + 39 * j;
        text(actions[j], 340, y, 25, j == row ? gold : snow);
        for (int k = 0; k < 3; k++)
          text(capture && row == j && col == k ? "..."
               : k < 2                         ? binding(keys[k][j])
               : j < 4 ? "Left stick"
                       : "Button " + to_string(buttons[j - 4]),
               580 + 190 * k, y, 25, j == row && col == k ? gold : snow);
      }
      hint = "Enter to rebind    /    Right stick forward to shoot or check    "
             "/    Hold shoot and "
             "release";
    } else if (page == Roster) {
      for (int t = 0; t < 2; t++) {
        int x = t ? 929 : 351;
        text(team(club[t]), x, 60, 53, gold);
        text("Position     Name       Speed / Power", x, 168, 27);
        for (int j = 0; j < 6; j++) {
          auto p = teams[club[t]]["players"][j];
          text(std::array<string, 6>{"C", "LW", "RW", "LD", "RD", "G"}[j] +
                   "    " + p["name"].get<string>() + "     " +
                   TextFormat("%d / %d", int(100 * p["speed"].get<float>()),
                              int(100 * p["power"].get<float>())),
               x, 231 + j * 62, 33);
        }
      }
    } else if (page == Bracket) {
      text("Feudal Cup", 640, 43, 66, gold);
      text(std::array<string, 4>{"Qualifying round", "Quarterfinals",
                                 "Semifinals", "Final"}[cup.round],
           640, 132, 39);
      int pairs = cup.round == 0 ? 2 : cup.field.size() / 2;
      for (int i = 0; i < pairs; i++) {
        int a = cup.field[i * 2], b = cup.field[i * 2 + 1], y = 205 + i * 97;
        box(191, y, 898, 85, i ? navy : wine);
        shield(a, 254, y + 42, 71);
        shield(b, 1026, y + 42, 71);
        text(team(a) + "    vs    " + team(b), 640, y + 21, 35);
      }
      if (!cup.round)
        for (int i = 4; i < 10; i++)
          text(team(cup.field[i]) + "   (bye)", i % 2 ? 870 : 410,
               438 + (i - 4) / 2 * 52, 29);
      hint = "Enter    Play highlighted match        Esc    Save and return";
    } else if (page == Paused) {
      text("Paused", 640, 117, 75, gold);
      list({"Resume", "Restart", "Options", "Leave match"}, 640, 266, 360);
      hint = "J   Pass      K   Shoot      L   Check      I   Switch      U   "
             "Deke / poke";
    } else if (page == Result) {
      shield(club[!won], 640, 232, 227);
      text(champ ? "Feudal Cup Champions" : team(club[!won]) + " win!", 640,
           387, 65, gold);
      hint = "Enter    Continue";
    } else {
      text("Feudal Ice", 640, 140, 90, gold);
      text("Built with SDL3 and nlohmann JSON", 640, 308, 33);
      text("MedievalSharp by Wojciech Kalinowski", 640, 372, 33);
      text("Music and effects generated with Sound", 640, 436, 33);
    }
    text(hint, 640, 655, 22, gold);
  }
};
unique_ptr<App> app;
void start() {
  app = make_unique<App>();
  app->init();
  app->load();
  app->levels();
  input.poll();
}
} // namespace ice
