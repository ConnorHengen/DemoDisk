#pragma once
#include "../third_party/json.hpp"
#include <array>
#include <cstdarg>
#include <deque>
#define STB_TRUETYPE_IMPLEMENTATION
#include "../third_party/stb_truetype.h"
extern "C" int stb_vorbis_decode_filename(const char *, int *, int *, short **);
namespace ice {
#include "cup.hpp"
#include "game.hpp"
using Json = nlohmann::json;
using Color = SDL_Color;
using Vector3 = Point;
using Vector2 = SDL_FPoint;
constexpr Color gold{255, 201, 103, 255}, navy{10, 18, 36, 255},
    wine{153, 30, 52, 255}, snow{216, 243, 255, 255}, WHITE{255, 255, 255, 255},
    BLANK{}, BLACK{0, 0, 0, 255}, BLUE{35, 100, 255, 255},
    RED{242, 33, 44, 255}, GRAY{155, 155, 155, 255};
constexpr float PI = 3.141593f;
string asset(string file) { return "assets/hockey/" + file; }
string TextFormat(const char *fmt, ...) {
  char s[128];
  va_list a;
  va_start(a, fmt);
  vsnprintf(s, sizeof s, fmt, a);
  va_end(a);
  return s;
}
Color Fade(Color c, float a) {
  c.a = 255 * a;
  return c;
}
Color ColorBrightness(Color c, float f) {
  for (auto v : {&c.r, &c.g, &c.b})
    *v = clamp(*v * (1 + f), 0.f, 255.f);
  return c;
}
unsigned rgb(Color c) { return c.r * 65536 + c.g * 256 + c.b; }
void DrawRectangle(float x, float y, float w, float h, Color c) {
  ::box(x / 2, y / 2, w / 2, h / 2, rgb(c), c.a);
}
void ClearBackground(Color c) { DrawRectangle(0, 0, 1280, 720, c); }
void DrawRectangleGradientV(int x, int y, int w, int h, Color a, Color b) {
  for (int j = 0; j < h; j += 2)
    ::box(x * .5f, (y + j) * .5f, w * .5f, 1, mix(rgb(a), rgb(b), float(j) / h),
          a.a + (b.a - a.a) * j / h);
}
void DrawRectangleLines(float x, float y, float w, float h, Color c) {
  for (float i : {0.f, 1.f}) {
    DrawRectangle(x, y + i * h, w, 2, c);
    DrawRectangle(x + i * w, y, 2, h, c);
  }
}
void DrawCircle(float x, float y, float s, Color c) {
  for (int i = -s; i <= s; i += 2) {
    float d = sqrt(s * s - i * i);
    DrawRectangle(x - d, y + i, 2 * d, 2, c);
  }
}
void DrawTriangle(Vector2 a, Vector2 b, Vector2 c, Color col) {
  SDL_FColor t{col.r / 255.f, col.g / 255.f, col.b / 255.f, 1};
  SDL_Vertex vs[] = {{{a.x / 2, a.y / 2}, t, {}},
                     {{b.x / 2, b.y / 2}, t, {}},
                     {{c.x / 2, c.y / 2}, t, {}}};
  SDL_RenderGeometry(r, nullptr, vs, 3, nullptr, 0);
}
void DrawPoly(Vector2 v, int, float s, int, Color c) {
  DrawTriangle({v.x - s, v.y - s}, {v.x + s, v.y}, {v.x - s, v.y + s}, c);
}
float GetTime() { return clockTime; }
float GetFrameTime() { return 1.f / 60; }
int GetRandomValue(int, int n) { return random_device{}() % n + 1; }
bool IsWindowFullscreen() {
  return SDL_GetWindowFlags(window) & SDL_WINDOW_FULLSCREEN;
}
void ToggleFullscreen() {
  SDL_SetWindowFullscreen(window, !IsWindowFullscreen());
}
void SetWindowSize(int w, int h) { SDL_SetWindowSize(window, w, h); }
struct Controls {
  bool keys[SDL_SCANCODE_COUNT]{}, pressed[SDL_SCANCODE_COUNT]{},
      buttons[2][18]{}, down[2][18]{};
  SDL_Gamepad *pads[2]{};
  int key = 0, button = 0;
  void poll() {
    key = button = 0;
    auto state = SDL_GetKeyboardState(nullptr);
    for (int i = 1; i < SDL_SCANCODE_COUNT; i++) {
      pressed[i] = state[i] && !keys[i];
      keys[i] = state[i];
      if (pressed[i])
        key = i;
    }
    int n = 0;
    auto ids = SDL_GetGamepads(&n);
    static constexpr int map[] = {-1, 11, 14, 12, 13, 3, 1, 0, 2,
                                  9,  -1, 10, -1, 4,  5, 6, 7, 8};
    for (int j = 0; j < 2; j++) {
      auto &p = pads[j];
      if (p && !SDL_GamepadConnected(p)) {
        SDL_CloseGamepad(p);
        p = nullptr;
      }
      if (!p && j < n)
        p = SDL_OpenGamepad(ids[j]);
      for (int b = 1; b <= 17; b++) {
        bool active =
            p && (map[b] < 0
                      ? SDL_GetGamepadAxis(
                            p, b == 10 ? SDL_GAMEPAD_AXIS_LEFT_TRIGGER
                                       : SDL_GAMEPAD_AXIS_RIGHT_TRIGGER) > 12000
                      : SDL_GetGamepadButton(p, SDL_GamepadButton(map[b])));
        pressedPad(j, b, active);
      }
    }
    SDL_free(ids);
  }
  void pressedPad(int j, int b, bool active) {
    buttons[j][b] = active && !down[j][b];
    down[j][b] = active;
    if (buttons[j][b])
      button = b;
  }
  void close() {
    for (auto p : pads)
      if (p)
        SDL_CloseGamepad(p);
    *this = {};
  }
} input;
bool IsKeyPressed(int k) { return input.pressed[k]; }
bool IsKeyDown(int k) { return input.keys[k]; }
bool IsGamepadAvailable(int j) { return input.pads[j]; }
bool IsGamepadButtonDown(int j, int k) { return input.down[j][k]; }
bool IsGamepadButtonPressed(int j, int k) { return input.buttons[j][k]; }
float GetGamepadAxisMovement(int j, int k) {
  return SDL_GetGamepadAxis(input.pads[j], SDL_GamepadAxis(k)) / 32768.f;
}
int GetKeyPressed() {
  int k = input.key;
  input.key = 0;
  return k;
}
int GetGamepadButtonPressed() { return input.button; }
struct Clip {
  SDL_AudioStream *stream = nullptr;
  short *pcm = nullptr;
  int bytes = 0;
  float gain = 1;
};
bool IsSoundValid(Clip &s) { return s.stream; }
bool IsSoundPlaying(Clip &s) {
  return s.stream && SDL_GetAudioStreamQueued(s.stream) > 0;
}
void StopSound(Clip &s) {
  if (s.stream)
    SDL_ClearAudioStream(s.stream);
}
void SetSoundVolume(Clip &s, float gain) {
  s.gain = gain;
  if (s.stream)
    SDL_SetAudioStreamGain(s.stream, gain * ::volume / 5);
}
struct Font {
  SDL_Texture *sheet = nullptr;
  stbtt_bakedchar glyph[96]{};
  void load(string file) {
    ifstream f(asset(file), ios::binary);
    vector<unsigned char> bytes((istreambuf_iterator<char>(f)), {}),
        mask(1024 * 512);
    if (bytes.empty() || stbtt_BakeFontBitmap(bytes.data(), 0, 64, mask.data(),
                                              1024, 512, 32, 96, glyph) <= 0)
      throw runtime_error(file);
    vector<unsigned> pixels;
    for (unsigned v : mask)
      pixels.push_back((v << 24) | 0xffffff);
    sheet = SDL_CreateTexture(r, SDL_PIXELFORMAT_ARGB8888,
                              SDL_TEXTUREACCESS_STATIC, 1024, 512);
    SDL_SetTextureBlendMode(sheet, SDL_BLENDMODE_BLEND);
    SDL_UpdateTexture(sheet, nullptr, pixels.data(), 4096);
  }
  void draw(string str, float x, float y, float h, Color col) {
    float w = 0;
    for (unsigned char c : str)
      if (c >= 32 && c < 128)
        w += glyph[c - 32].xadvance;
    float size = min(h / 128, 610.f / max(1.f, w));
    x = x / 2 - w * size / 2;
    y = y / 2 + size * 48;
    SDL_SetTextureColorMod(sheet, col.r, col.g, col.b);
    for (unsigned char c : str)
      if (c >= 32 && c < 128) {
        auto g = glyph[c - 32];
        SDL_FRect src{float(g.x0), float(g.y0), float(g.x1 - g.x0),
                      float(g.y1 - g.y0)},
            dst{x + g.xoff * size, y + g.yoff * size, src.w * size,
                src.h * size};
        if (src.w)
          SDL_RenderTexture(r, sheet, &src, &dst);
        x += g.xadvance * size;
      }
  }
};
Vector3 xyz(V v, float y = 0) { return {v.x, y, v.z}; }
struct Camera3D {
  Point position, target, up;
  float angle;
  int mode;
};
constexpr int CAMERA_PERSPECTIVE = 0;
void BeginMode3D(Camera3D c) {
  auto d = c.target - c.position;
  world.begin(c.position, atan2(d.x, d.z), atan2(-d.y, hypot(d.x, d.z)),
              0x2a3345, 0x64748b, 155);
  world.focal = 135 / tan(c.angle * PI / 360);
}
void EndMode3D() {
  SDL_UpdateTexture(world.screen, nullptr, world.pixels, world.w * 4);
  SDL_RenderTextureRotated(r, world.screen, nullptr, nullptr, 0, nullptr,
                           SDL_FLIP_HORIZONTAL);
}
Vector2 GetWorldToScreenEx(Point p, Camera3D, int, int) {
  auto a = world.view(p, 0, 0).p;
  if (a.z <= .1f)
    return {-100, -100};
  return {640 - world.focal * a.x / a.z * 8 / 3,
          360 - world.focal * a.y / a.z * 8 / 3};
}
void DrawCylinder(Point p, float s, float, float h, int, Color c) {
  world.orb(p, s, h / 2, s, rgb(c));
}
void DrawSphereEx(Point p, float s, int, int, Color c) {
  world.orb(p, s, s, s, rgb(c));
}
void DrawLine3D(Point p, Point q, Color c) {
  Point d{.014, 0, .02};
  world.quad(p, q, q + d, p + d, -1, rgb(c));
}
struct Model {
  struct Vertex {
    Point p;
    int bone;
    unsigned color;
  };
  vector<Vertex> verts;
  void load(string file) {
    cgltf_options opt{};
    cgltf_data *data = nullptr;
    if (cgltf_parse_file(&opt, asset(file).c_str(), &data) !=
        cgltf_result_success)
      throw runtime_error(file);
    unique_ptr<cgltf_data, decltype(&cgltf_free)> guard(data, cgltf_free);
    if (cgltf_load_buffers(&opt, data, nullptr) || !data->meshes_count)
      throw runtime_error(file);
    auto &prim = data->meshes[0].primitives[0];
    auto attr = [&](cgltf_attribute_type t) {
      return cgltf_find_accessor(&prim, t, 0);
    };
    auto pos = attr(cgltf_attribute_type_position),
         color = attr(cgltf_attribute_type_color),
         joint = attr(cgltf_attribute_type_joints);
    for (size_t i = 0; i < pos->count; i++) {
      float p[3], c[4] = {1, 1, 1, 1};
      cgltf_uint b[4] = {};
      cgltf_accessor_read_float(pos, i, p, 3);
      if (color)
        cgltf_accessor_read_float(color, i, c, 4);
      if (joint)
        cgltf_accessor_read_uint(joint, i, b, 4);
      unsigned tint = 0;
      for (int k = 0; k < 3; k++)
        tint = tint * 256 + int(255 * sqrt(clamp(c[k], 0.f, 1.f)));
      verts.push_back({{p[0], p[1], p[2]}, int(b[0]), tint});
    }
  }
  void draw(float size = 1, float stride = 0, float swing = 0,
            bool cheer = false) {
    for (size_t i = 0; i + 2 < verts.size(); i += 3) {
      Point p[3];
      for (int j = 0; j < 3; j++) {
        auto v = verts[i + j];
        auto q = v.p;
        int b = v.bone;
        if (b >= 7 && b <= 10 || b >= 15 && b <= 18) {
          float s = q.x < 0 ? -1 : 1, d = max(0.f, abs(q.x) - .29f);
          q.x = s * (.29f + q.z);
          q.y += d * (cheer ? .84f : -.64f);
          q.z = d * (.68f + swing * .3f);
        } else if (b >= 11 && b <= 14 || b >= 19)
          q.z += stride * (1 - q.y) * (b >= 19 ? 1 : -1);
        p[j] = q * size;
      }
      Point a = p[1] - p[0], b = p[2] - p[0];
      float nx = a.y * b.z - a.z * b.y, ny = a.z * b.x - a.x * b.z,
            nz = a.x * b.y - a.y * b.x;
      float light = .72f + (.23f * ny + .13f * nx + .1f * nz) /
                               max(.00001f, sqrt(nx * nx + ny * ny + nz * nz));
      world.quad(p[0], p[1], p[2], p[2], -1, verts[i].color, light);
    }
  }
};
struct Art {
  Font font, caps;
  Json teams;
  SDL_Texture *splash = nullptr, *crest[10]{};
  Model body[10][2], hall[10], ref;
  Clip sounds[21]{};
  bool audio = false;
  void init() {
    ifstream(asset("teams.json")) >> teams;
    font.load("title.ttf");
    caps.load("Cinzel.ttf");
    splash = ::load(asset("crown.png").c_str());
    for (int i = 0; i < 10; i++) {
      crest[i] = ::load(asset(num(i) + ".png").c_str());
      hall[i].load("hall" + num(i) + ".glb");
      for (int j = 0; j < 2; j++)
        body[i][j].load(num(i) + (j ? "b.glb" : "a.glb"));
    }
    ref.load("10a.glb");
    audio = !test;
  }
  void play(int j) {
    if (!audio || j < 0 || j >= 21)
      return;
    auto &s = sounds[j];
    if (!s.pcm) {
      int channels = 0, rate = 0;
      int n = stb_vorbis_decode_filename(asset(num(j) + ".ogg").c_str(),
                                         &channels, &rate, &s.pcm);
      if (n <= 0)
        return;
      SDL_AudioSpec spec{SDL_AUDIO_S16, channels, rate};
      s.stream = SDL_OpenAudioDeviceStream(SDL_AUDIO_DEVICE_DEFAULT_PLAYBACK,
                                           &spec, nullptr, nullptr);
      s.bytes = n * channels * 2;
    }
    if (s.stream) {
      StopSound(s);
      SetSoundVolume(s, s.gain);
      SDL_PutAudioStreamData(s.stream, s.pcm, s.bytes);
      SDL_ResumeAudioStreamDevice(s.stream);
    }
  }
  ~Art() {
    for (auto &s : sounds) {
      SDL_DestroyAudioStream(s.stream);
      free(s.pcm);
    }
    for (auto t : crest)
      SDL_DestroyTexture(t);
    for (auto t : {splash, font.sheet, caps.sheet})
      SDL_DestroyTexture(t);
    input.close();
  }
  string team(int i) { return teams[i]["name"]; }
  Color color(int i, int b = 0) {
    auto n = stoul(teams[i][b ? "away" : "home"].get<string>(), nullptr, 16);
    return {(Uint8)(n >> 16), (Uint8)(n >> 8), (Uint8)n, 255};
  }
  void shield(int id, float x, float y, float h) {
    SDL_FRect dest{x / 2 - h * .2225f, y / 2 - h * .25f, h * .445f, h * .5f};
    SDL_RenderTexture(r, crest[id], nullptr, &dest);
  }
  void text(string str, float x, float y, float h, Color c = WHITE) {
    font.draw(str, x + 2, y + 3, h, BLACK);
    font.draw(str, x, y, h, c);
  }
  void heading(string str, float x, float y, float h, Color c = gold) {
    caps.draw(str, x + 2, y + 2, h, BLACK);
    caps.draw(str, x, y, h, c);
  }
  void skater(Model &m, Player u, float phase, bool goalie, bool cheer,
              bool left, float size, bool official = false, int number = 0) {
    float swing = sin(clamp(u.swing / .32f, 0.f, 1.f) * PI);
    world.pose(xyz(u.p), atan2(u.face.x, u.face.z), u.down > 0 ? 1.5f : 0.f);
    m.draw(size, sin(phase) * min(1.f, u.v.len() / 7) * .46f, swing, cheer);
    if (!official && !u.down) {
      float side = left ? -1 : 1;
      Point a{.16f * side, 1.4f, .39f},
          b{side * (.47f - swing), .055f, 1.15f + swing * .29f}, w{.045, 0, 0};
      world.quad(a - w, a + w, b + w, b - w, -1, 0x462e1a);
      world.block(b, .225, .095, .052, -1, 0x291e1b);
    }
    world.pose({}, 0);
  }
  void arena(int id) {
    hall[id].draw();
    unsigned red = 0xb73545, blue = 0x446fa8, teamColor = rgb(color(id));
    world.quad({-30, 0, -14}, {30, 0, -14}, {30, 0, 14}, {-30, 0, 14}, -1,
               0xd6edf6);
    for (float x : {-10.f, 0.f, 10.f})
      world.block({x, .01, 0}, .09, .01, 14, -1, x ? blue : red);
    auto ring = [&](float x, float z, float radius, unsigned c) {
      for (int i = 0; i < 48; i++) {
        auto p = [&](int j, float d) {
          return Point{x + d * cos(j * PI / 24), .03f,
                       z + d * sin(j * PI / 24)};
        };
        world.quad(p(i, radius), p(i + 1, radius), p(i + 1, radius + .11f),
                   p(i, radius + .11f), -1, c);
      }
    };
    ring(0, 0, 4, blue);
    ring(0, 0, 1.25, teamColor);
    for (float s : {-1.f, 1.f}) {
      world.block({0, 0, s * 14}, 25, 1, .14, -1, snow.r * 0x010101);
      world.block({0, 1, s * 14}, 25, .16, .17, -1, teamColor);
      world.block({s * 30, 0, 0}, .14, 1, 9, -1, 0xe1e7ea);
      for (float t : {-1.f, 1.f}) {
        ring(18 * s, t * 7, 3.7, red);
        world.block({18 * s, .02f, t * 7}, .23, .03, .23, -1, red);
        world.block({26 * s, 0, t * 2}, .09, 1.55, .09, -1, red);
        for (int i = 0; i < 9; i++) {
          auto q = [&](int j, float h) {
            return Point{s * (25 + 5 * cos(j * PI / 18)), h,
                         t * (9 + 5 * sin(j * PI / 18))};
          };
          world.quad(q(i, 0), q(i + 1, 0), q(i + 1, 1), q(i, 1), -1, 0xecf3f8);
        }
      }
      world.block({26 * s, 1.5, 0}, .09, .12, 2, -1, red);
      for (int j = -8; j <= 8; j++)
        world.block({s * 27.5f, 0, j * .25f}, .035, 1.48, .03, -1, 0x8ba4b4);
    }
  }
};
