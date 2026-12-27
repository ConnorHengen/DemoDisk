#pragma once
#include "stb_easy_font.h"
#include <SDL3/SDL.h>
#include <algorithm>
#include <cmath>
#include <fstream>
#include <random>
#include <string>
#include <string_view>
#include <vector>
using namespace std;
using Color = unsigned;
constexpr Color white = 0xf1f6ff, cyan = 0x62efff, gold = 0xffce79,
                ink = 0x080b16;
SDL_Renderer *r;
SDL_Texture *atlas, *previews[2], *shrine, *ravine,*bath,*forge,*altar, *roster[13];
struct Slot {
  string id, title, help;
} slots[8];
float clockTime;
string num(int x) { return to_string(x); }
Color mix(Color a, Color b, float f) {
  f = clamp(f, 0.f, 1.f);
  Color c = 0;
  for (int s : {0, 8, 16})
    c |= int(((a >> s) & 255) * (1 - f) + ((b >> s) & 255) * f) << s;
  return c;
}
void color(Color c, int alpha = 255) {
  SDL_SetRenderDrawColor(r, c >> 16, c >> 8, c, alpha);
}
void box(float x, float y, float w, float h, Color c, int alpha = 255) {
  color(c, alpha);
  SDL_FRect d{x, y, w, h};
  SDL_RenderFillRect(r, &d);
}
void line(float x, float y, float u, float v, Color c) {
  color(c);
  SDL_RenderLine(r, x, y, u, v);
}
void sky(Color a, Color b, int h = 360, int y = 0) {
  for (int j = 0; j < h; j++)
    box(0, y + j, 640, 1, mix(a, b, float(j) / h));
}
void oval(float x, float y, int w, int h, Color c) {
  for (int j = -h; j <= h; j++) {
    float dx = w * sqrt(max(0.f, 1.f - float(j * j) / (h * h + 0.01f)));
    box(x - dx, y + j, 2 * dx + 1, 1, c);
  }
}
SDL_Texture *rink = nullptr;
SDL_FPoint bubbles[8];
void symbol(char key, float x, float y, float h) {
  Color c = key == 'A'   ? 0x87baff
            : key == 'B' ? 0xff7876
            : key == 'Y' ? 0x53efb5
                         : 0xff99cd;
  oval(x, y, h + 2, h + 2, ink);
  if (key == 'B') {
    oval(x, y, h, h, c);
    oval(x, y, h - 1, h - 1, ink);
  }
  if (key == 'A') {
    line(x - h, y - h, x + h, y + h, c);
    line(x + h, y - h, x - h, y + h, c);
  }
  if (key == 'X') {
    box(x - h, y - h, 2 * h, 2 * h, c);
    box(x - h + 1, y - h + 1, 2 * h - 2, 2 * h - 2, ink);
  }
  if (key == 'Y') {
    line(x, y - h, x - h, y + h, c);
    line(x, y - h, x + h, y + h, c);
    line(x - h, y + h, x + h, y + h, c);
  }
}
void turbo(string s, float x, float y, float size, Color c = white) {
  struct V {
    float x, y, z;
    unsigned char rgba[4];
  };
  static V b[8192];
  int n = stb_easy_font_print(0, 0, s.data(), nullptr, b, sizeof b);
  x -= stb_easy_font_width(s.data()) * .68f * size;
  for (int j = 0; j < n * 4; j += 4)
    for (int k = 0; k < ceil((b[j + 2].y - b[j].y) * size); k++) {
      float h = b[j].y * size + k;
      box(x + b[j].x * size * 1.36f - h * .27f, y + h,
          (b[j + 1].x - b[j].x) * size * 1.36f + 1.2, 1,
          mix(white, c, h / (size * 7)));
    }
}
void label(string s, float x, float y, float size = 1.5, Color c = white) {
  // Reserve the full width of each controller symbol before centering.
  auto button = [&](size_t i) {
    return (!i || s[i - 1] == ' ') && i + 1 < s.size() && s[i + 1] == ' ' &&
           string_view("ABXY").find(s[i]) != string_view::npos;
  };
  float width = stb_easy_font_width(s.data());
  for (size_t i = 0; i < s.size(); i++)
    if (button(i))
      width += 10 - (stb_easy_font_charinfo[s[i] - 32].advance & 15);
  size = min(size, 620.f / max(1.f, width));
  float start = x - width * size / 2;
  size_t begin = 0;
  for (size_t i = 0; i < s.size(); i++)
    if (button(i)) {
      string part = s.substr(begin, i - begin);
      float w = stb_easy_font_width(part.data()) * size;
      if (w)
        label(part, start + w / 2, y, size, c);
      start += w;
      symbol(s[i], start + 5 * size, y + 4 * size, max(3.f, 3 * size));
      start += 10 * size;
      begin = i + 1;
    }
  if (begin)
    s.erase(0, begin);
  struct V {
    float x, y, z;
    unsigned char rgba[4];
  };
  static V b[16384];
  int n = stb_easy_font_print(0, 0, s.data(), nullptr, b, sizeof b);
  x = start;
  for (int i = 0; i < n * 4; i += 4)
    box(round(x + b[i].x * size), round(y + b[i].y * size),
        max(1.f, round(x + b[i + 1].x * size) - round(x + b[i].x * size)),
        max(1.f, round(y + b[i + 2].y * size) - round(y + b[i].y * size)), c);
}
void controls(Slot s) {
  box(0, 0, 640, 360, ink, 192);
  turbo(s.title, 320, 33, 3, cyan);
  box(0, 75, 640, 1, cyan);
  for (int side : {-1, 1}) {
    int x = 320 + side * 76;
    box(x - 22, 110, 44, 25, 0x455068);
    label(side < 0 ? "L2" : "R2", x, 112, 1.1);
    for (int i = 0; i < 65; i++)
      oval(x + side * i * .38f, 162 + i, 41 - i * .23, 32, 0xbcc6de);
    oval(x, 162, 39, 39, 0x555e78);
    label(side < 0 ? "L1" : "R1", x, 128, 1);
  }
  box(279, 126, 82, 75, 0xbcc6de);
  box(283, 132, 74, 38, 0x30394c);
  box(283, 168, 74, 2, cyan);
  box(221, 155, 46, 14, ink);
  box(237, 139, 14, 46, ink);
  for (int x : {282, 358}) {
    oval(x, 201, 23, 23, 0x565e72);
    oval(x, 201, 18, 18, ink);
    oval(x, 201, 13, 13, 0x343845);
  }
  symbol('A', 396, 183, 6);
  symbol('Y', 396, 141, 6);
  symbol('X', 375, 162, 6);
  symbol('B', 417, 162, 6);
  label(s.id == "white_signal" || s.id == "willow_reins"
            ? "LEFT STICK   MOVE     RIGHT STICK   CAMERA"
        : s.id == "y2k_rcr"    ? "LEFT STICK   STEER"
        : s.id == "feudal_ice" ? "LEFT STICK   SKATE     RIGHT STICK   SHOT"
                               : "D-PAD   /   LEFT STICK",
        320, 264, 1.3, cyan);
  label(s.help, 320, 290, 1.52, white);
  label("OPTIONS   /   PAUSE", 320, 320, 1.2, gold);
}
void art(int i, float x, float y, float w, float h) {
  if (i >= 6) {
    SDL_FRect dst{x, y, w, h};
    SDL_RenderTexture(r, previews[i - 6], nullptr, &dst);
    return;
  }
  if (i == 3) {
    SDL_FRect dst{x, y, w, h};
    if (rink)
      SDL_RenderTexture(r, rink, nullptr, &dst);
    else {
      box(x, y, w, h, 0x142648);
      turbo("FEUDAL ICE", x + w / 2, y + h * .32, w / 130, cyan);
    }
    return;
  }
  float sw = min(636.f, 356 * w / h), sh = min(356.f, 636 * h / w);
  SDL_FRect src{640 * (i % 3) + 320 - sw / 2, 360 * (i / 3) + 180 - sh / 2, sw,
                sh},
      dst{x, y, w, h};
  SDL_RenderTexture(r, atlas, &src, &dst);
}
// Perspective projection of a tilted, turned metal profile.
void rotor(float angle, float scale) {
  vector<SDL_Vertex> mesh;
  auto vertex = [&](float radius, float a, float z) {
    float x = radius * cos(a), y = radius * sin(a),
          p = scale * 530 / (530 - z + y * .28f);
    float light = .46 + .25 * cos(a * 2) + .22 * sin(a * 5 + z * .16) +
                  .11 * cos(a * 11 + clockTime);
    return SDL_Vertex{{320 + x * p, 176 + (y * .96f + z * .28f) * p},
                      {light * .91f, light, min(1.f, light * 1.19f), 1},
                      {}};
  };
  float profile[][2] = {{146, 0},  {144, 7},  {139, 9}, {137, 2}, {127, 4},
                        {122, 11}, {115, 12}, {112, 6}, {63, 7},  {56, 25},
                        {50, 26},  {46, 16},  {39, 28}, {34, 31}, {29, 20},
                        {19, 35},  {0, 35}};
  for (int j = 1; j < 17; j++)
    for (int k = 0; k < 128; k++) {
      float a = angle + k * .049087385, b = a + .0489;
      auto u = profile[j - 1], v = profile[j];
      auto A = vertex(u[0], a, u[1]), B = vertex(u[0], b, u[1]),
           C = vertex(v[0], a, v[1]), D = vertex(v[0], b, v[1]);
      mesh.insert(mesh.end(), {A, B, C, B, C, D});
    }
  SDL_RenderGeometry(r, nullptr, mesh.data(), mesh.size(), nullptr, 0);
  for (int i = 0; i < 8; i++) {
    float a = angle + i * .78539816, p = scale * 530 / (516 + 24 * sin(a)),
          x = 320 + 86 * cos(a) * p, y = 176 + (82 * sin(a) + 4) * p;
    bool active = sin(a) < -.98;
    oval(x, y, 32 * p, 31 * p, ink);
    oval(x, y, 30 * p, 29 * p, active ? cyan : 0x9396ad);
    bubbles[i] = {x, y};
    auto texture = i >= 6 ? previews[i - 6] : i == 3 ? rink : atlas;
    int id = i % 6;
    if (texture) {
      SDL_Vertex fan[3 * 48];
      auto node = [&](float dx, float dy) {
        return SDL_Vertex{{x + dx * 28 * p, y + dy * 27 * p},
                          {1, 1, 1, 1},
                          (i >= 6 || i == 3)
                              ? SDL_FPoint{.5f + .29f * dx, .5f + .49f * dy}
                              : SDL_FPoint{(id % 3 + .5f + .28f * dx) / 3,
                                           (id / 3 + .5f + .49f * dy) / 2}};
      };
      for (int k = 0; k < 48; k++) {
        float t = k * .1308997f;
        fan[3 * k] = node(0, 0);
        fan[3 * k + 1] = node(cos(t), sin(t));
        fan[3 * k + 2] = node(cos(t + .1309f), sin(t + .1309f));
      }
      SDL_RenderGeometry(r, texture, fan, 144, nullptr, 0);
    } else {
      oval(x, y, 24, 23, 0x184871);
      turbo("ICE", x, y - 5, 1.2, white);
    }
    for (int j = -18; j < 0; j++) {
      float dx = sqrt(324.f - j * j);
      box(x - dx, y + j - 2, 2 * dx, 1, white, 25 - j * 4);
    }
    oval(x - 7, y - 15, 6, 2, white);
  }
  for (int j = int(51 * scale); j > 0; j--) {
    float f = j / scale;
    float l = .33f + .23f * cos(f * .46f) + .13f * sin(f * 1.53f);
    if (j % 10 == 0)
      l = .9;
    oval(320, 178, j, j, mix(ink, white, l));
  }
  oval(320, 178, 11 * scale, 11 * scale, ink);
  oval(320, 178, 6 * scale, 6 * scale, cyan);
}
