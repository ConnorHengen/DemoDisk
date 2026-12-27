#define STB_IMAGE_STATIC
#include <SDL3/SDL_main.h>
#define STB_IMAGE_IMPLEMENTATION
#define STBI_ONLY_PNG
#include "stb_image.h"
#include "games.hpp"

#include "../games/summit/summit.hpp"
#include "../games/yokai/yokai.hpp"
#include <filesystem>
#include <iostream>
#include <span>
#include <variant>
using Game = variant<Arcana, Station, Race, Valley, Depths, Summit, Yokai>;
Game game;
enum Mode { Boot, Menu, Card, Play, End, Settings, Pause };
Mode mode = Boot;
float timer = 0, angle = 1.8, target = -1.570796;
int slot = 0, completed = 0, volume = 5;
bool running = true, debug = false, scan = false, test = false;
string savePath, basePath;
int profile = 0, option = 0, music = 8, sensitivity = 10, deadzone = 15;
bool invert = false;
void loadProfile(int index) {
  profile = index;
  savePath = basePath + (index ? num(index + 1) : "");
  completed = unlocked = 0;
  volume = 5;
  scan = invert = false;
  music = 8;
  sensitivity = 10;
  deadzone = 15;
  records = {};
  ifstream in(savePath);
  in >> completed >> volume >> scan >> unlocked;
  unlocked = clamp(unlocked, 0, 2);
  volume = clamp(volume, 0, 10);
  string version;
  if (in >> version && (version == "v2" || version == "v3")) {
    in >> music >> sensitivity >> deadzone >> invert >> records.vaults >>
        records.score >> records.metres >> records.champions >> records.trust >>
        records.rails;
    for (auto group :
         {std::span(records.times, 3), std::span(records.paint, 4),
          std::span(records.tune, 4), std::span(records.cards, 78)})
      for (auto &n : group)
        in >> n;
    if (version == "v3") {
      in >> records.starter;
      for (auto &n : records.owned) {
        in >> n;
        n = clamp(n, 0, 2);
      }
      for (auto &row : records.lists)
        for (auto &n : row) {
          in >> n;
          n = clamp(n, 0, 2);
        }
    }
    if (version == "v3" && in >> records.events >> records.cash) {
      records.events = clamp(records.events, 0, 255);
      records.cash = clamp(records.cash, 0, 1000000);
      for (int &v : records.engines) {
        in >> v;
        v = clamp(v, 0, 3);
      }
    }
    for (int &v : records.setup)
      if (in >> v)
        v = clamp(v, 0, 2);
    for (int &v : records.mixLevel)
      if (in >> v)
        v = clamp(v, 0, 10);
    for (auto &v : records.runs)
      if (in >> v)
        v = max(0, v);
    for (auto &v : records.cogs)
      if (in >> v)
        v = clamp(v, 0, 7);
    for (int &v : records.kits)
      if (in >> v)
        v = clamp(v, 0, 2);
    if (in >> records.shoes >> records.breed >> records.delivery >>
        records.rider) {
      records.shoes &= 31;
      records.breed = clamp(records.breed, 0, 2);
      records.rider &= 1;
      records.delivery &= 1;
    }
    music = clamp(music, 0, 10);
    sensitivity = clamp(sensitivity, 2, 20);
    deadzone = clamp(deadzone, 0, 40);
  }
}
SDL_Window *window;
SDL_Gamepad *pad;
SDL_AudioStream *stream;
Uint8 *wav;
Uint32 length;
int track = -1;
SDL_AudioStream *effect = nullptr;
Uint8 *chime = nullptr;
Uint32 bytes = 0;
void pickupSound() {
  if (effect) {
    SDL_SetAudioStreamGain(effect, .085f * volume);
    SDL_ClearAudioStream(effect);
    SDL_PutAudioStreamData(effect, chime, bytes);
  }
}
float frameMs = 16;
void sound(int i) {
  if (test)
    return;
  if (i != track) {
    SDL_DestroyAudioStream(stream);
    stream = nullptr;
    SDL_free(wav);
    wav = nullptr;
    SDL_AudioSpec spec;
    track = i;
    if (SDL_LoadWAV(("assets/" + num(i) + ".wav").c_str(), &spec, &wav,
                    &length)) {
      stream = SDL_OpenAudioDeviceStream(SDL_AUDIO_DEVICE_DEFAULT_PLAYBACK,
                                         &spec, nullptr, nullptr);
      if (stream)
        SDL_ResumeAudioStreamDevice(stream);
    }
  }
  if (stream) {
    SDL_SetAudioStreamGain(stream, volume * music * .01f *
                                       (mode == Play || mode == Pause
                                            ? records.mixLevel[slot] * .1f
                                            : 1.f) *
                                       (mode == Pause ? .45f : 1.f));
    if (SDL_GetAudioStreamQueued(stream) < 4096)
      SDL_PutAudioStreamData(stream, wav, length);
  }
}
void change(Mode m) {
  mode = m;
  timer = 0;
}
SDL_Texture *load(const char *);
#include "../games/hockey/src/app.hpp"
void start() {
  if (!test)
    fx(39);
  switch (slot) {
  case 6:
    game.emplace<Summit>();
    break;
  case 7:
    game.emplace<Yokai>();
    break;
  case 0:
    game.emplace<Arcana>();
    break;
  case 1:
    game.emplace<Station>();
    break;
  case 2:
    game.emplace<Valley>().riding = true;
    break;
  case 5:
    game.emplace<Race>();
    break;
  case 3:
    ice::app.reset();
    break;
  case 4:
    game.emplace<Depths>();
    break;
  }
  change(Card);
}
void choose(int delta) {
  if (!test && delta)
    fx(38);
  slot = (slot + delta + 8) % 8;
  target -= delta * .78539816;
}
void save() {
  if (test || savePath.empty())
    return;
  ofstream out(savePath + ".tmp");
  out << completed << " " << volume << " " << scan << " " << unlocked << " v3 "
      << music << " " << sensitivity << " " << deadzone << " " << invert << " "
      << records.vaults << " " << records.score << " " << records.metres << " "
      << records.champions << " " << records.trust << " " << records.rails;
  for (auto group : {std::span(records.times, 3), std::span(records.paint, 4),
                     std::span(records.tune, 4), std::span(records.cards, 78)})
    for (auto n : group)
      out << " " << n;
  out << " " << records.starter;
  for (int n : records.owned)
    out << " " << n;
  for (auto &row : records.lists)
    for (int n : row)
      out << " " << n;
  out << " " << records.events << " " << records.cash;
  for (int v : records.engines)
    out << " " << v;
  for (int v : records.setup)
    out << " " << v;
  for (int v : records.mixLevel)
    out << " " << v;
  for (auto v : records.runs)
    out << " " << v;
  for (auto v : records.cogs)
    out << " " << v;
  for (auto v : records.kits)
    out << " " << v;
  out << " " << records.shoes << " " << records.breed << " " << records.delivery
      << " " << records.rider;
  out.close();
  if (!out)
    return;
  std::error_code ec;
  if (filesystem::exists(savePath, ec))
    filesystem::copy_file(savePath, savePath + ".bak",
                          filesystem::copy_options::overwrite_existing, ec);
  filesystem::rename(savePath + ".tmp", savePath, ec);
  if (ec)
    SDL_Log("Profile write failed: %s", ec.message().c_str());
  else
    ofstream(basePath + ".active") << profile;
}
void markComplete(int i) {
  completed |= 1 << i;
  save();
}
struct Sample {
  Uint8 *data = nullptr;
  Uint32 size = 0;
  SDL_AudioStream *output = nullptr;
};
Sample effects[52];
void fx(int i) {
  auto &e = effects[i];
  if (!e.output)
    return;
  SDL_SetAudioStreamGain(e.output, volume * .065f);
  SDL_ClearAudioStream(e.output);
  SDL_PutAudioStreamData(e.output, e.data, e.size);
}
void motor() {
  auto &e = effects[8];
  if (!e.output)
    return;
  auto *g = get_if<Race>(&game);
  if (mode != Play || !g || g->screen != Race::Driving) {
    SDL_ClearAudioStream(e.output);
    return;
  }
  SDL_SetAudioStreamGain(e.output, volume * .038f);
  SDL_SetAudioStreamFrequencyRatio(e.output, .68f + g->cars[0].rpm / 8900.f);
  if (SDL_GetAudioStreamQueued(e.output) < 4096)
    SDL_PutAudioStreamData(e.output, e.data, e.size);
}
void tick(Input k, bool back, bool any) {
  timer += 1.f / 60;
  clockTime += 1.f / 60;
  angle += (target - angle) * .13;
  switch (mode) {
  case Boot:
    if (any || timer >= 4)
      change(Menu);
    break;
  case Menu:
    if (back)
      running = false;
    if (k.step)
      choose(k.step);
    if (k.a)
      start();
    else if (k.x || k.b)
      change(Settings);
    break;
  case Settings:
    if (k.step && k.dy)
      option = (option + k.step + 6) % 6;
    if (k.step && k.dx) {
      if (option == 0)
        volume = clamp(volume + k.step, 0, 10);
      if (option == 1)
        music = clamp(music + k.step, 0, 10);
      if (option == 2)
        sensitivity = clamp(sensitivity + k.step, 2, 20);
      if (option == 3)
        deadzone = clamp(deadzone + k.step, 0, 40);
      if (option == 4)
        invert = !invert;
      if (option == 5 && !basePath.empty()) {
        save();
        loadProfile((profile + 3 + k.step) % 3);
      }
    }
    if (k.x)
      scan = !scan;
    if (k.a)
      SDL_SetWindowFullscreen(
          window, !(SDL_GetWindowFlags(window) & SDL_WINDOW_FULLSCREEN));
    if (back || k.b) {
      save();
      change(Menu);
    }
    break;
  case Card:
    if (back)
      change(Menu);
    else if (timer >= 5) {
      if (slot == 3) {
        try {
          ice::start();
        } catch (const exception &e) {
          ice::app.reset();
          change(Menu);
          if (test)
            throw;
          SDL_ShowSimpleMessageBox(SDL_MESSAGEBOX_ERROR,
                                   "Feudal Ice asset error", e.what(), window);
          return;
        }
        if (stream)
          SDL_PauseAudioStreamDevice(stream);
      }
      change(Play);
    }
    break;
  case Pause:
    if (k.step && slot) {
      if (k.dy)
        records.mixLevel[slot] = clamp(records.mixLevel[slot] - k.step, 0, 10);
      else
        records.setup[slot] = (records.setup[slot] + k.step + 3) % 3;
      fx(38);
      save();
    }
    if (back || k.a)
      change(Play);
    else if (k.b)
      change(Menu);
    else if (k.x)
      start();
    break;
  case Play:
    if (slot == 3) {
      ice::input.poll();
      ice::app->menu();
      if (ice::app->quit) {
        ice::app.reset();
        change(Menu);
      }
      break;
    }
    if (back) {
      save();
      change(Pause);
      break;
    }
    visit(
        [&](auto &g) {
          g.elapsed += 1.f / 60;
          g.tick(k);
          if (g.result) {
            if (g.result > 0) {
              completed |= 1 << slot;
              save();
            }
            change(End);
          }
        },
        game);
    break;
  case End:
    if (back || k.b)
      change(Menu);
    else if (k.x)
      start();
    else if (k.a) {
      if (auto v = get_if<Valley>(&game); v && v->won) {
        v->result = 0;
        change(Play);
      } else
        start();
    }
    break;
  }
}
void panel(string title, string hint) {
  box(0, 122, 640, 110, ink, 237);
  box(0, 122, 640, 2, cyan);
  label(title, 320, 146, 2.4);
  label(hint, 320, 198, 1.45, gold);
}
void paint() {
  sky(ink, 0x28374e);
  if (mode == Play && slot == 3) {
    ice::app->draw();
    return;
  }
  auto &s = slots[slot];
  if (mode == Menu || mode == Boot || mode == Settings) {
    SDL_RenderTexture(r, terminal, nullptr, nullptr);
    rotor(angle, mode == Boot ? min(.84f, timer * .6f) : .84f);
    if (mode == Boot) {
      panel("PangeaSuperCorp", "INTERACTIVE   /   PRESENTS");
      return;
    }
    for (int j = 0; j < 27; j++)
      box(137, j, 366, 1, mix(ink, 0x8f96a6, exp(-.22f * j)));
    turbo("D E M O   D I S K", 320, 5, 1.8, white);
    box(152, 287, 336, 43, 0x9298a1);
    box(154, 289, 332, 39, ink);
    turbo("0" + num(slot + 1) + "   " + s.title, 320, 292, 2, cyan);
    label("A   START DEMO", 320, 313, 1.4, gold);
    box(0, 333, 640, 27, ink, 225);
    label("D-PAD  SELECT     A  START     X  OPTIONS     ESC  EXIT", 320, 339,
          1.45);
    if (mode == Settings) {
      box(120, 42, 400, 272, ink, 245);
      turbo("DISC OPTIONS", 320, 56, 2.5, cyan);
      string fields[] = {"MASTER   " + num(volume),
                         "MUSIC   " + num(music),
                         "LOOK SPEED   " + num(sensitivity * 10) + "%",
                         "STICK DEADZONE   " + num(deadzone) + "%",
                         string("INVERT Y   ") + (invert ? "YES" : "NO"),
                         "MEMORY CARD   " + num(profile + 1)};
      for (int i = 0; i < 6; i++)
        label(i == option ? "<  " + fields[i] + "  >" : fields[i], 320,
              94 + i * 26, 1.65, i == option ? gold : white);
      label("A FULLSCREEN   X SCANLINES   B BACK", 320, 267, 1.4, cyan);
    }
  } else if (mode == Card) {
    art(slot, 0, 0, 640, 360);
    controls(s);
    box(0, 348, 640 * timer / 5, 3, cyan);
  } else {
    visit([](auto &g) { g.paint(); }, game);
    if (mode == Pause) {
      box(0, 305, 640, 55, ink, 220);
      label(s.title, 320, 311, 1.5, gold);
      label(s.help, 320, 335, 1.35);
    }
    if (mode == Pause) {
      if (!slot)
        panel("PAUSED", "A RESUME    X RESTART    B MENU");
      else {
        static constexpr Color accent[] = {gold,     0xffb141, 0xffde94,
                                           gold,     0xcaf550, 0x48faff,
                                           0xff529d, 0xfd6631};
        static constexpr const char *rows[][3] = {
            {"", "", ""},
            {"FOV 90", "FOV 100", "FOV 75"},
            {"CHASE", "WIDE VIEW", "CLOSE VIEW"},
            {"", "", ""},
            {"NORMAL RUN", "AUTO RUN", "PRECISION"},
            {"AUTO", "MANUAL", "AUTO / FAR CAM"},
            {"ALL MOUNTAIN", "FREESTYLE", "SPEED BOARD"},
            {"STANDARD", "TRAINING GUARD", "TRAINING REVERSAL"}};
        Color c = accent[slot];
        box(0, 0, 640, 305, ink, 115);
        box(122, 42, 396, 242, ink, 236);
        box(122, 42, 396, 4, c);
        turbo(s.title, 320, 65, 2.6, c);
        label(string("<   ") + rows[slot][records.setup[slot]] + "   >", 320,
              111, 1.9);
        label("UP / DOWN    MUSIC", 320, 149, 1.3, c);
        for (int i = 0; i < 10; i++)
          box(213 + 22 * i, 170, 18, 7,
              i < records.mixLevel[slot] ? c : 0x393446);
        label("A RESUME     X RESTART     B MENU", 320, 203, 1.6);
        static constexpr const char *tips[] = {
            "",
            "L3 RUN   R3 CROUCH   Y LIFT   R2 THROW",
            "R1 CALL   L1 RECENTER   R2 BRAKE",
            "",
            "UP + B GRAPPLE    DOWN + X MAP",
            "R1 CAMERA   L1 REAR   R3 RESET",
            "STICK SPIN / FLIP   RELEASE BEFORE LANDING",
            "DOUBLE TAP DASH    R1 BREAK    L2 GUARD"};
        label(tips[slot], 320, 249, 1.3, c);
      }
    }
    if (mode == End)
      visit(
          [](auto &g) {
            string wins[] = {"THE KING FALLS", "SIGNAL SENT",
                             "TRAILS OPEN",    "THE GARDEN LIVES",
                             "ROOTS RELEASED", "CITY UNLOCKED",
                             "SUMMIT",         "YOKAI LORD"};
            panel(g.result > 0 ? wins[slot] : "TRY AGAIN",
                  num(g.elapsed) + " SEC    A " +
                      ((slot == 2 || slot == 5) ? "FREE ROAM" : "REPLAY") +
                      "    B MENU");
          },
          game);
  }
  if (scan)
    for (int y = 1; y < 360; y += 2)
      box(0, y, 640, 1, 0, 29);
  if (debug)
    label(string(SDL_GetRendererName(r)) + "  " +
              num(1000 / max(1.f, frameMs)) + " FPS " + num(frameMs) + " MS",
          84, 7, 1, cyan);
}
SDL_Texture *load(const char *path) {
  int w, h, n;
  auto data = stbi_load(path, &w, &h, &n, 4);
  if (!data)
    return nullptr;
  if (string(path) == "assets/treasure.png") {
    for (int i = 3; i < w * h * 4; i += 4)
      if (data[i] < 215)
        data[i] = 0;
  }
  if (string(path) == "assets/clay.png")
    for (int i = 3; i < w * h * 4; i += 4)
      data[i] = data[i] < 238 ? 0 : 255;
  if (SDL_getenv("DEMO_EXPANSION") && string(path) == "assets/clay.png")
    ofstream("clay.rgba", ios::binary).write((char *)data, w * h * 4);
  auto surface =
      SDL_CreateSurfaceFrom(w, h, SDL_PIXELFORMAT_RGBA32, data, w * 4);
  auto t = SDL_CreateTextureFromSurface(r, surface);
  SDL_DestroySurface(surface);
  stbi_image_free(data);
  if (t)
    SDL_SetTextureScaleMode(t, SDL_SCALEMODE_NEAREST);
  return t;
}
#include "play_tests.hpp"
bool smoke() {
  auto capture = [](string name) {
    if (!SDL_getenv("DEMO_CAPTURE"))
      return;
    auto p = SDL_RenderReadPixels(r, nullptr);
    SDL_SaveBMP(p, (name + ".bmp").c_str());
    SDL_DestroySurface(p);
  };
  bool video = SDL_getenv("DEMO_VIDEO");
  int frame = 0;
  if (SDL_getenv("DEMO_EXPANSION")) {
    auto snap = [&](string name) {
      paint();
      capture(name);
    };
    for (int i = 0; i <= 4; i++) {
      slot = i;
      start();
      change(Play);
      if (i == 0) {
        auto &a = get<Arcana>(game);
        snap("packs");
        for (int j = 0; j < 3; j++) {
          a.tick({.a = true, .step = 1});
          a.deal = 1;
          snap("pack" + num(j));
          for (int f = 0; f < 3; f++)
            a.tick({.a = true});
        }
        a.deal = 1;
        snap("duel");
      }
      if (i == 1) {
        auto &g = get<Station>(game);
        g.fire();
        snap("fire");
        g.p = {0, 0, -4};
        g.yaw = 3.14159;
        g.flash = 0;
        g.impact = 0;
        snap("glass");
        g.fire();
        snap("fracture");
        g.fire();
        g.flash = 0;
        for (int j = 0; j < 9; j++)
          g.tick({});
        snap("shatter");
        g.p = {0, 0, -10};
        g.flash = g.impact = 0;
        snap("lab");
        g.p = {-3, 0, -42};
        snap("security");
        g.p = {6, 0, -43};
        g.yaw = 1.5707963f;
        g.fire();
        g.flash = 0;
        g.yaw += .13f;
        snap("nearwall");
        g.p.x = -1;
        snap("farwall");
      }
      if (i == 2) {
        auto &v = get<Valley>(game);
        v.tick({.a = true});
        v.tick({.x = true});
        snap("trail");
        v.p = {-9, 0, 4};
        v.tick({.use = true});
        snap("stable");
      }
      if (i == 3) {
        change(Card);
        snap("hockey");
      }
      if (i == 4) {
        auto &d = get<Depths>(game);
        d.enter(0);
        d.x = 135;
        d.y = 232;
        d.elapsed = .55;
        snap("feet");
        d.x = 500;
        d.y = 290;
        d.bugs[13].phase = 1.55;
        snap("fish");
        d.bonus = 12;
        snap("vault");
      }
    }
    return true;
  }
  auto record = [&]() {
    paint();
    capture("frame" + num(frame++));
  };
  if (SDL_getenv("DEMO_RALLY")) {
    slot = 5;
    start();
    change(Play);
    auto &g = get<Race>(game);
    for (int j = 0; j < 240; j++) {
      Input k;
      k.a = j == 0 || j == 155 || j == 239;
      k.step = j == 80 || j == 180;
      tick(k, false, false);
      if (j % 4 == 0)
        record();
    }
    g.time = 0;
    for (int j = 0; j < 360; j++) {
      auto &c = g.cars[0];
      Point q = g.edge(c.segment + 5, -1.5f) - c.p;
      Input k;
      k.lx = clamp(Race::angle(atan2(q.x, q.z) - c.yaw) * 2.5f, -1.f, 1.f);
      k.rt = c.speed < 25;
      tick(k, false, false);
      if (j % 4 == 0)
        record();
    }
    slot = 4;
    start();
    change(Play);
    for (int j = 0; j < 60; j++) {
      tick({}, false, false);
      if (j % 4 == 0)
        record();
    }
    auto &d = get<Depths>(game);
    for (int n = 0; n < 3; n++) {
      d.enter(n);
      for (int j = 0; j < 180; j++) {
        Input k;
        k.dx = 1;
        k.a = j == 16 || j == 126;
        k.b = j == 65;
        tick(k, false, false);
        if (j % 4 == 0)
          record();
      }
    }
    return true;
  }
  if (SDL_getenv("DEMO_FEATURES")) {
    for (int i = 1; i <= 4; i++) {
      if (i == 3)
        continue;
      slot = i;
      start();
      change(Play);
      for (int j = 0; j < 240; j++) {
        Input k;
        if (i == 1) {
          auto &g = get<Station>(game);
          if (j == 55) {
            g.p = {-6, 0, 5};
            g.pitch = .01;
          }
          if (j == 170) {
            g.p = {0, 0, 18.6};
            g.yaw = 0;
            g.pitch = 0;
          }
          k.fire = j == 6;
          k.aim = j < 28;
          k.ly = j >= 55 ? -1 : 0;
          k.use = j == 170;
          k.rx = j >= 139 && j < 170 ? 1 : 0;
        }
        if (i == 2) {
          k.b = j == 1;
          k.a = j == 20 || j == 82;
          k.use = j == 36;
          k.ly = j >= 45 ? -1 : 0;
          k.rx = j > 115 ? -.47 : 0;
        }
        if (i == 4) {
          auto &g = get<Depths>(game);
          if (j == 95) {
            g.enter(1);
            g.x = 245;
            g.y = 290;
            g.vy = 0;
          }
          if (j == 180) {
            g.enter(2);
            g.x = 335;
            g.y = 290;
            g.vy = 0;
            g.hp = 1;
            g.cool = 0;
          }
          k.dx = (j > 20 && j < 95) || (j > 120 && j < 180);
          k.a = j == 32;
          k.b = j == 104;
        }
        tick(k, false, false);
        if (j % 4 == 0)
          record();
      }
    }
    return true;
  }
  mode = Menu;
  if (video)
    for (int i = 0; i < 120; i++) {
      if (i % 24 == 0)
        choose(1);
      tick({}, false, false);
      if (i % 3 == 0)
        record();
    }
  slot = 0;
  target = -1.570796;
  angle = target;
  paint();
  capture("menu");
  for (int i = 0; i < 8; i++) {
    slot = i;
    start();
    paint();
    if (i == 3) {
      capture("controls");
      timer = 5;
      tick({}, false, false);
      paint();
      capture("icehome");
      ice::app->humans = 0;
      ice::app->start();
      for (int j = 0; j < 90; j++)
        tick({}, false, false);
      paint();
      capture("match");
      if (ice::app->g.time <= 0)
        return false;
      ice::app->quit = true;
      tick({}, false, false);
      if (mode != Menu)
        return false;
      continue;
    }
    {
      for (int j = 0; j < 299; j++)
        tick({}, false, false);
      if (mode != Card)
        return false;
      for (int j = 0; j < 10; j++)
        tick({}, false, false);
      if (mode != Play)
        return false;
      for (int f = 0; f < 60; f++)
        tick({}, false, false);
      paint();
      capture(num(i));
      if (i == 5 && SDL_getenv("DEMO_CAPTURE")) {
        auto &g = get<Race>(game);
        g.screen = Race::Garage;
        paint();
        capture("garage");
        g.screen = Race::Tracks;
        paint();
        capture("tracks");
        g.start();
        g.time = 0;
        for (int f = 0; f < 150; f++)
          for (int j = 0; j < 4; j++)
            g.pilot(g.cars[j], j);
        g.camera = g.cars[0].yaw;
        paint();
        capture("road");
        g.track = 1;
        g.start();
        g.time = 0;
        auto steep = g.cars[0];
        for (int f = 0; f < 10000 && g.cars[0].progress < Race::N; f++) {
          g.pilot(g.cars[0], 1);
          if (abs(g.cars[0].pitch) > abs(steep.pitch))
            steep = g.cars[0];
        }
        if (g.cars[0].progress < Race::N)
          return false;
        g.cars[0] = steep;
        g.camera = steep.yaw + .48f;
        paint();
        capture("highline");
      }

      for (int j = 0; j < 100; j++) {
        Input motionInput;
        motionInput.a = j == 0 || (i == 0 && j == 48) || (i == 4 && j == 72);
        motionInput.dy = -1;
        motionInput.ly = -1;
        motionInput.rx = i == 1 ? -.16f : .24f;
        motionInput.fire = i == 1;
        motionInput.use = i == 3 && j == 0;
        motionInput.dx = i == 4 ? 1 : 0;
        tick(motionInput, false, false);
        if (video && j % 3 == 0)
          record();
        else if (j % 20 == 0)
          paint();
      }
      paint();
      capture("move" + num(i));
      if (SDL_getenv("DEMO_CAPTURE")) {
        if (i == 1) {
          auto &g = get<Station>(game);
          g.p = {0, 0, 22};
          g.yaw = 0;
          g.power = true;
          paint();
          capture("yard");
          g.p = {-6, 4, 14};
          g.yaw = 2.7;
          paint();
          capture("deck");
        }
        if (i == 4) {
          auto &g = get<Depths>(game);
          g.enter(1);
          g.x = 200;
          g.y = 290;
          g.attack = .16;
          g.cool = 0;
          paint();
          capture("tongue");
          g.enter(2);
          g.attack = 0;
          g.death = .45;
          paint();
          capture("death");
        }
      }
      tick({}, true, true);
      if (mode != Pause)
        return false;
      tick({.b = true}, false, true);
    }
    if (mode != Menu)
      return false;
  }
  for (int room = 0; room < 3; room++)
    for (int vault = 0; vault < 3; vault++) {
      Depths trail;
      trail.enter(room);
      trail.x = trail.entrance(vault) - 32;
      trail.tick({.action = true});
      for (int t = 0; t < 35; t++)
        trail.tick({});
      for (int frame = 0;
           frame < 30 && abs(trail.x - trail.entrance(vault)) > 12; frame++)
        trail.tick({.dx = trail.x < trail.entrance(vault) ? 1 : -1});
      trail.tick({.use = true});
      if (trail.bonus <= 0 || trail.vault != vault) {
        SDL_Log("Missing vault %d %d, at %.1f %.1f, status %.2f", room, vault,
                trail.x, trail.y, trail.smash);
        return false;
      }
    }
  Summit rail;
  rail.d = 89;
  rail.x = 3;
  rail.tick({.use = true});
  if (!rail.grind || rail.score != 5)
    return false;
  Yokai training;
  training.tick({.use = true});
  training.tick({.a = true});
  for (int j = 0; j < 180; j++)
    training.tick({});
  if (!training.practice || training.b.x != 438 || training.a.hp != 100)
    return false;
  Race custom;
  custom.screen = Race::Garage;
  custom.tick({.x = true, .use = true});
  if (!records.paint[0] || !records.tune[0])
    return false;
  records = {};
  Yokai duel;
  duel.tick({.a = true});
  duel.a.move = 1;
  duel.a.age = 5;
  duel.b.x = duel.a.x + 91;
  if (duel.touches(duel.a, duel.b))
    return false;
  duel.b.x -= 2;
  if (!duel.touches(duel.a, duel.b))
    return false;
  duel.b.guard = true;
  duel.strike(duel.a, duel.b);
  if (duel.b.hp != 100 || duel.a.active())
    return false;
  Summit ride;
  for (int i = 0; i < 70; i++)
    ride.tick({});
  if (!ride.y)
    return false;
  for (int i = 0; i < 26; i++)
    ride.tick({.lx = 1});
  for (int i = 0; i < 90; i++)
    ride.tick({});
  Summit bail;
  bail.y = .03f;
  bail.rotation = 89;
  bail.air = 10;
  bail.vy = -4;
  bail.tick({});
  if (!bail.wipe || ride.flights != 1 || ride.score < 500)
    return false;
  Arcana built;
  built.tick({.action = true});
  built.tick({.use = true, .aim = true});
  if (!built.legal())
    return false;
  built.list()[0] = 3;
  if (built.legal())
    return false;
  built.assemble();
  if (SDL_getenv("DEMO_CAPTURE")) {
    built.paint();
    capture("editor");
  }
  built.tick({.use = true});
  if (built.table != Arcana::Match || built.human.grip.size() != 4)
    return false;
  if (SDL_getenv("DEMO_CAPTURE")) {
    built.paint();
    capture("constructed");
  }
  built.human.field[0].hp = 100;
  built.tick({.use = true});
  built.tick({.use = true});
  if (built.human.field[0].charge != 1)
    return false;
  built.tick({.x = true});
  for (int i = 0; i < 76; i++)
    built.tick({});
  if (built.turn != 1)
    return false;
  Arcana chain;
  for (int i = 0; i < 3; i++) {
    chain.tick({.a = true, .step = 1});
    if (chain.offer.size() != 5)
      return false;
    for (int j = 0; j < 3; j++)
      chain.tick({.a = true});
  }
  if (chain.deck.size() != 9 || chain.hand.size() != 5)
    return false;
  chain.tick({.x = true});
  if (chain.hand.size() != 6)
    return false;
  chain.hand[0] = {3, 0, 2};
  chain.tick({.a = true});
  if (chain.cpu.life >= 54)
    return false;
  chain.hand[0] = {1, 1, 1};
  chain.tick({.a = true});
  if (chain.hero.guard <= 0)
    return false;
  Depths pickup;
  pickup.enter(0);
  pickup.x = 135;
  pickup.y = 232;
  pickup.tick({});
  pickup.tick({});
  if (pickup.shells != 1)
    return false;
  for (int i = 0; i < 3; i++) {
    pickup.enter(i);
    pickup.x = pickup.end() - 5;
    pickup.tick({});
    if (!pickup.map || unlocked != min(i + 1, 2))
      return false;
  }
  unlocked = 0;
  if (!playTests())
    return false;
  Arcana a;
  a.stage = 2;
  a.deck = {Arcana::Card{3, 0, 0}};
  a.battle();
  a.cpu.life = 1;
  a.hand[0] = {3, 0, 1};
  a.tick({.a = true});
  return raceTest() && a.result == 1;
}
int main(int argc, char **argv) {
  string direct, backend;
  for (int i = 1; i < argc; i++) {
    string arg = argv[i];
    if (arg == "--skip-intro")
      mode = Menu;
    else if (arg == "--debug")
      debug = true;
    else if (arg == "--game" && i + 1 < argc)
      direct = argv[++i];
    else if (arg == "--renderer" && i + 1 < argc)
      backend = argv[++i];
    else if (arg == "--validate-assets" || arg == "--self-test")
      test = true;
    else
      return 2;
  }
  if (test)
    SDL_SetHint(SDL_HINT_VIDEO_DRIVER, "dummy");
  if (!SDL_Init(SDL_INIT_VIDEO |
                (test ? 0 : SDL_INIT_GAMEPAD | SDL_INIT_AUDIO))) {
    cerr << SDL_GetError();
    return 1;
  }
  filesystem::current_path(SDL_GetBasePath());
  int weaponIndex = 0;
  for (auto name : {"pistol", "scatter", "rifle", "pick"})
    if (!weapons[weaponIndex++].load(
            ("assets/" + string(name) + ".glb").c_str()))
      return 6;
  if (!crew[0].load("assets/scientist.glb") ||
      !crew[1].load("assets/security.glb") ||
      !crew[2].load("assets/infected.glb"))
    return 6;
  ifstream manifest("assets/slots.txt");
  for (auto &s : slots)
    if (!getline(manifest, s.id, '|') || !getline(manifest, s.title, '|') ||
        !getline(manifest, s.help))
      return 3;
  for (int i = 0; i < 9; i++) {
    SDL_AudioSpec spec;
    Uint8 *data = nullptr;
    Uint32 count = 0;
    if (!SDL_LoadWAV(("assets/" + num(i) + ".wav").c_str(), &spec, &data,
                     &count) ||
        !count)
      return 4;
    SDL_free(data);
  }
  if (!test) {
    if (auto p = SDL_GetPrefPath("PangeaSuperCorp", "DemoDisk")) {
      basePath = string(p) + "profile";
      SDL_free(p);
      int active = 0;
      ifstream(basePath + ".active") >> active;
      loadProfile(clamp(active, 0, 2));
    }
  }
  window =
      SDL_CreateWindow("Demo Disk  /  PangeaSuperCorp", 1280, 720,
                       SDL_WINDOW_RESIZABLE | SDL_WINDOW_HIGH_PIXEL_DENSITY);
#ifdef __APPLE__
  if (backend.empty() || backend == "auto")
    backend = "metal";
#endif
  r = SDL_CreateRenderer(window, test ? "software"
                                 : backend.empty() || backend == "auto"
                                     ? nullptr
                                     : backend.c_str());
  if (!r) {
    cerr << SDL_GetError();
    return 5;
  }
  SDL_SetRenderLogicalPresentation(r, 640, 360,
                                   SDL_LOGICAL_PRESENTATION_LETTERBOX);
  SDL_SetRenderDrawBlendMode(r, SDL_BLENDMODE_BLEND);
  SDL_SetRenderVSync(r, 1);
  SDL_AudioSpec spec;
  if (!SDL_LoadWAV("assets/pickup.wav", &spec, &chime, &bytes))
    return 6;
  if (!test) {
    effect = SDL_OpenAudioDeviceStream(SDL_AUDIO_DEVICE_DEFAULT_PLAYBACK, &spec,
                                       nullptr, nullptr);
    if (effect)
      SDL_ResumeAudioStreamDevice(effect);
  }
  for (int i = 0; i < 52; i++) {
    auto &e = effects[i];
    if (!SDL_LoadWAV(("assets/fx" + num(i) + ".wav").c_str(), &spec, &e.data,
                     &e.size))
      return 6;
    if (!test) {
      e.output = SDL_OpenAudioDeviceStream(SDL_AUDIO_DEVICE_DEFAULT_PLAYBACK,
                                           &spec, nullptr, nullptr);
      if (e.output)
        SDL_ResumeAudioStreamDevice(e.output);
    }
  }
  for (int i = 0; i < 3; i++) {
    sheets[i] = load(("assets/oracle" + num(i) + ".png").c_str());
    if (!sheets[i])
      return 6;
  }
  for (int i = 0; i < 22; i++) {
    majorTextures[i] = load(("assets/major/" + num(i) + ".png").c_str());
    if (!majorTextures[i] || majorTextures[i]->w != 1024 ||
        majorTextures[i]->h != 256)
      return 6;
  }
  clay = load("assets/clay.png");
  icons = load("assets/icons.png");
  idle = load("assets/idle.png");
  if (!clay || !icons || !idle)
    return 6;
  wild = load("assets/wild.png");
  regions = load("assets/regions.png");
  if (!wild || !regions)
    return 6;
  island = load("assets/island.png");
  treasure = load("assets/treasure.png");
  techno = load("assets/techno.png");
  puffer = load("assets/puffer.png");
  if (!techno || !puffer)
    return 6;
  structures = load("assets/structures.png");
  if (!structures)
    return 6;
  beasts = load("assets/beasts.png");
  stride = load("assets/stride.png");
  if (!island || !treasure || !beasts || !stride)
    return 6;
  motion = load("assets/motion.png");
  jungle = load("assets/jungle.png");
  terminal = load("assets/terminal.png");
  tarot = load("assets/tarot.png");
  if (!world.init() || !motion || !jungle || !terminal || !tarot)
    return 6;
  shrine = load("assets/shrine.png");
  ravine = load("assets/ravine.png");
  bath = load("assets/bath.png");
  forge = load("assets/forge.png");
  altar = load("assets/altar.png");
  if (!shrine || !ravine || !bath || !forge || !altar)
    return 1;
  for (int i = 0; i < 13; i++)
    if (!(roster[i] = load(("assets/yokai/" + num(i) + ".png").c_str())))
      return 1;
  for (int i = 0; i < 2; i++)
    previews[i] = load(("assets/game" + num(i + 6) + ".png").c_str());
  if (filesystem::exists("assets/rink.png"))
    rink = load("assets/rink.png");
  atlas = load("assets/covers.png");
  sprites = load("assets/sprites.png");

  if (!atlas || !sprites)
    return 6;
  if (test) {
    bool ok = smoke();
    SDL_DestroyAudioStream(effect);
    SDL_free(chime);
    for (auto &e : effects) {
      SDL_DestroyAudioStream(e.output);
      SDL_free(e.data);
    }
    stbi_image_free(world.consoles);
    stbi_image_free(world.lab);
    stbi_image_free(world.tex);
    SDL_DestroyRenderer(r);
    SDL_DestroyWindow(window);
    SDL_Quit();
    return ok ? 0 : 7;
  }
  if (!direct.empty()) {
    while (slot < 8 && slots[slot].id != direct)
      slot++;
    if (slot == 8)
      return 2;
    target -= slot * .78539816;
    start();
  }
  Uint64 last = SDL_GetTicksNS();
  double lag = 0;
  int previous = 0;
  Input k;
  bool any = false, back = false;
  while (running) {
    SDL_Event e;
    while (SDL_PollEvent(&e)) {
      SDL_ConvertEventToRenderCoordinates(r, &e);
      if (e.type == SDL_EVENT_QUIT)
        running = false;
      if (e.type == SDL_EVENT_GAMEPAD_ADDED && !pad)
        pad = SDL_OpenGamepad(e.gdevice.which);
      if (e.type == SDL_EVENT_GAMEPAD_REMOVED && pad &&
          !SDL_GamepadConnected(pad)) {
        SDL_CloseGamepad(pad);
        pad = nullptr;
      }

      if (e.type == SDL_EVENT_KEY_DOWN && !e.key.repeat) {
        any = true;
        auto c = e.key.key;
        if (slot == 1 && mode == Play && c >= SDLK_1 && c <= SDLK_4)
          k.weaponSlot = 1 + c - SDLK_1;
        k.a |= c == SDLK_RETURN || c == SDLK_SPACE ||
               (c == SDLK_A && !(mode == Play && slot >= 1 && slot <= 6));
        k.action |= c == SDLK_Q;

        k.use |= c == SDLK_E;
        if (slot == 1 && mode == Play) {
          k.b |= c == SDLK_R;
          k.x |= c == SDLK_F;
        }
        k.b |= c == SDLK_B || c == SDLK_Z;
        k.x |= c == SDLK_X;
        back |= c == SDLK_ESCAPE;
      }
      if (e.type == SDL_EVENT_GAMEPAD_BUTTON_DOWN) {
        any = true;
        auto c = e.gbutton.button;
        if (slot == 1 && mode == Play && c >= SDL_GAMEPAD_BUTTON_DPAD_UP &&
            c <= SDL_GAMEPAD_BUTTON_DPAD_RIGHT)
          k.weaponSlot = 1 + c - SDL_GAMEPAD_BUTTON_DPAD_UP;
        k.a |= c == SDL_GAMEPAD_BUTTON_SOUTH;
        k.b |= c == SDL_GAMEPAD_BUTTON_EAST;
        k.x |= c == SDL_GAMEPAD_BUTTON_WEST;
        k.action |= c == SDL_GAMEPAD_BUTTON_RIGHT_SHOULDER;
        k.use |= c == SDL_GAMEPAD_BUTTON_NORTH;
        back |= c == SDL_GAMEPAD_BUTTON_START || c == SDL_GAMEPAD_BUTTON_BACK;
      }
      if (mode == Play && slot == 0) {
        if (auto *arc = get_if<Arcana>(&game); arc && arc->pointer(e, k))
          continue;
      }
      if (e.type == SDL_EVENT_MOUSE_BUTTON_DOWN &&
          !(mode == Play && slot == 1)) {
        any = true;
        float mx = e.button.x, my = e.button.y;
        if (e.button.button == SDL_BUTTON_LEFT && mode == Menu) {

          k.a = mx >= 152 && mx <= 488 && my >= 287 && my < 331;
          for (int i = 0; i < 8; i++)
            if (hypot(mx - bubbles[i].x, my - bubbles[i].y) < 27) {
              if (i == slot)
                k.a = true;
              else
                choose(i - slot);
              break;
            }
        } else if (e.button.button == SDL_BUTTON_RIGHT)
          k.x = true;
        else
          k.a = true;
      }
    }
    auto keys = SDL_GetKeyboardState(nullptr);
    auto held = [&](SDL_Scancode c, SDL_GamepadButton b, SDL_GamepadAxis a,
                    int sign) {
      return keys[c] || (pad && (SDL_GetGamepadButton(pad, b) ||
                                 sign * SDL_GetGamepadAxis(pad, a) > 15500));
    };
    k.dx = held(SDL_SCANCODE_RIGHT, SDL_GAMEPAD_BUTTON_DPAD_RIGHT,
                SDL_GAMEPAD_AXIS_LEFTX, 1) -
           held(SDL_SCANCODE_LEFT, SDL_GAMEPAD_BUTTON_DPAD_LEFT,
                SDL_GAMEPAD_AXIS_LEFTX, -1);
    k.dy = held(SDL_SCANCODE_DOWN, SDL_GAMEPAD_BUTTON_DPAD_DOWN,
                SDL_GAMEPAD_AXIS_LEFTY, 1) -
           held(SDL_SCANCODE_UP, SDL_GAMEPAD_BUTTON_DPAD_UP,
                SDL_GAMEPAD_AXIS_LEFTY, -1);
    if (slot == 1 && mode == Play) {
      k.dx = keys[SDL_SCANCODE_RIGHT] - keys[SDL_SCANCODE_LEFT];
      k.dy = keys[SDL_SCANCODE_DOWN] - keys[SDL_SCANCODE_UP];
    }
    auto axis = [&](SDL_GamepadAxis a) {
      float t = pad ? SDL_GetGamepadAxis(pad, a) / 32768.f : 0;
      return copysign(
          max(0.f, (abs(t) - deadzone * .01f) / (1 - deadzone * .01f)), t);
    };
    k.lx = axis(SDL_GAMEPAD_AXIS_LEFTX);
    k.ly = axis(SDL_GAMEPAD_AXIS_LEFTY);
    k.rx = axis(SDL_GAMEPAD_AXIS_RIGHTX);
    k.ry = axis(SDL_GAMEPAD_AXIS_RIGHTY);
    if (!k.lx)
      k.lx = k.dx;
    if (!k.ly)
      k.ly = k.dy;
    if (keys[SDL_SCANCODE_A] || keys[SDL_SCANCODE_D])
      k.lx = keys[SDL_SCANCODE_D] - keys[SDL_SCANCODE_A];
    if (keys[SDL_SCANCODE_W] || keys[SDL_SCANCODE_S])
      k.ly = keys[SDL_SCANCODE_S] - keys[SDL_SCANCODE_W];
    k.rx += keys[SDL_SCANCODE_L] - keys[SDL_SCANCODE_J];
    k.ry += keys[SDL_SCANCODE_K] - keys[SDL_SCANCODE_I];
    k.rx *= sensitivity * .1f;
    k.ry *= sensitivity * (invert ? -.1f : .1f);
    auto buttons = SDL_GetMouseState(nullptr, nullptr);
    k.aim = axis(SDL_GAMEPAD_AXIS_LEFT_TRIGGER) > .1f ||
            keys[SDL_SCANCODE_LSHIFT] || (buttons & SDL_BUTTON_RMASK);
    k.fire = axis(SDL_GAMEPAD_AXIS_RIGHT_TRIGGER) > .1f ||
             keys[SDL_SCANCODE_LCTRL] || (buttons & SDL_BUTTON_LMASK);
    k.rt = max(axis(SDL_GAMEPAD_AXIS_RIGHT_TRIGGER),
               keys[SDL_SCANCODE_W] ? 1.f : 0.f);
    k.lt = max(axis(SDL_GAMEPAD_AXIS_LEFT_TRIGGER),
               keys[SDL_SCANCODE_S] ? 1.f : 0.f);
    if (slot == 7 && mode == Play) {
      k.p2 = keys[SDL_SCANCODE_L] - keys[SDL_SCANCODE_J];
      k.p2jump = keys[SDL_SCANCODE_I];
      k.p2guard = keys[SDL_SCANCODE_K];
      k.p2attack = keys[SDL_SCANCODE_U]   ? 1
                   : keys[SDL_SCANCODE_O] ? 2
                   : keys[SDL_SCANCODE_P] ? 3
                                          : 0;
    }
    k.sprint =
        keys[SDL_SCANCODE_LALT] ||
        (pad && SDL_GetGamepadButton(pad, SDL_GAMEPAD_BUTTON_LEFT_STICK));
    k.duck = keys[SDL_SCANCODE_C] ||
             (pad && SDL_GetGamepadButton(pad, SDL_GAMEPAD_BUTTON_RIGHT_STICK));
    k.grip =
        keys[SDL_SCANCODE_G] ||
        (pad && SDL_GetGamepadButton(pad, SDL_GAMEPAD_BUTTON_LEFT_SHOULDER));
    k.jumpHeld = keys[SDL_SCANCODE_SPACE] || keys[SDL_SCANCODE_RETURN] ||
                 (slot == 0 && keys[SDL_SCANCODE_A]) ||
                 (pad && SDL_GetGamepadButton(pad, SDL_GAMEPAD_BUTTON_SOUTH));
    if (slot == 6 && mode == Play)
      k.use = keys[SDL_SCANCODE_E] ||
              (pad && SDL_GetGamepadButton(pad, SDL_GAMEPAD_BUTTON_NORTH));
    k.squareHeld = keys[SDL_SCANCODE_X] ||
                   (pad && SDL_GetGamepadButton(pad, SDL_GAMEPAD_BUTTON_WEST));
    k.hand = ((slot == 5 || slot == 6) ? keys[SDL_SCANCODE_B]
                                       : keys[SDL_SCANCODE_SPACE]) ||
             (pad && SDL_GetGamepadButton(pad, SDL_GAMEPAD_BUTTON_EAST));
    int direction = k.dx ? k.dx : k.dy;
    if (direction != previous && direction)
      k.step = direction;
    previous = direction;
    auto now = SDL_GetTicksNS();
    frameMs = .95f * frameMs + .05f * (now - last) * 1e-6;
    lag += min(.1, (now - last) * 1e-9);
    last = now;
    while (lag >= 1. / 60) {
      tick(k, back, any);
      lag -= 1. / 60;
      k.weaponSlot = 0;
      k.a = k.b = k.x = k.action = false;
      if (slot != 6 || mode != Play)
        k.use = false;
      k.step = 0;
      any = back = false;
    }
    motor();
    if (!(slot == 3 && mode == Play))
      sound(mode == Menu || mode == Settings || mode == Boot ? 6
            : slot >= 6                                      ? slot + 1
                                                             : slot);
    color(0);
    SDL_RenderClear(r);
    paint();
    SDL_RenderPresent(r);
    SDL_Delay(1);
  }

  ice::app.reset();
  save();
  SDL_DestroyAudioStream(stream);
  SDL_free(wav);
  SDL_CloseGamepad(pad);
  SDL_DestroyAudioStream(effect);
  SDL_free(chime);
  for (auto &e : effects) {
    SDL_DestroyAudioStream(e.output);
    SDL_free(e.data);
  }
  stbi_image_free(world.consoles);
  stbi_image_free(world.lab);
  stbi_image_free(world.tex);
  SDL_DestroyRenderer(r);
  SDL_DestroyWindow(window);
  SDL_Quit();
  return 0;
}
