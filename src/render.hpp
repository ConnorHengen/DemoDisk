#pragma once
#include "stb_easy_font.h"
#include <SDL3/SDL.h>
#include <algorithm>
#include <cmath>
#include <fstream>
#include <random>
#include <string>
#include <vector>
using namespace std;
using Color = unsigned;
constexpr Color white = 0xf1f6ff, cyan = 0x62efff, gold = 0xffce79,
                ink = 0x080b16;
SDL_Renderer *r;
SDL_Texture *atlas;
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
void label(string s, float x, float y, float size = 1.5, Color c = white) {
  struct V {
    float x, y, z;
    unsigned char rgba[4];
  };
  static V b[16384];
  int n = stb_easy_font_print(0, 0, s.data(), nullptr, b, sizeof b);
  x -= stb_easy_font_width(s.data()) * size / 2;
  for (int i = 0; i < n * 4; i += 4)
    box(round(x + b[i].x * size), round(y + b[i].y * size),
        max(1.f, round(x + b[i + 1].x * size) - round(x + b[i].x * size)),
        max(1.f, round(y + b[i + 2].y * size) - round(y + b[i].y * size)), c);
}
void art(int i, float x, float y, float w, float h) {
  i %= 6;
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
    for (int j = int(27 * p); j > 0; j--) {
      float f = j / (27 * p);
      oval(x, y - 7 * p * (1 - f), j, j,
           mix(0x222130, active ? 0x99ebff : 0xfbf4ec, 1 - f * f));
    }
    oval(x, y - 10 * p, 13 * p, 4 * p, white);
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
