#pragma once
#include "profile.hpp"
#include "world.hpp"
void pickupSound();
struct Input {
  int dx = 0, dy = 0, weaponSlot = 0;
  bool a = false, b = false, x = false;
  int step = 0;
  float lx = 0, ly = 0, rx = 0, ry = 0;
  float lt = 0, rt = 0;
  bool squareHeld = false;
  bool hand = false, sprint = false, duck = false, grip = false;
  bool action = false;
  int p2 = 0, p2attack = 0;
  bool p2guard = false, p2jump = false;
  bool use = false, aim = false, fire = false, jumpHeld = false;
};
Point travel(Input k, float yaw) {
  float x = k.lx, z = -k.ly;
  float m = max(1.f, hypot(x, z));
  return {(x * cos(yaw) + z * sin(yaw)) / m, 0,
          (z * cos(yaw) - x * sin(yaw)) / m};
}
struct Run {
  int result = 0;
  float elapsed = 0;
};
void fx(int);
SDL_Texture *clay, *icons, *idle;
void icon(int i, float x, float y, float size) {
  float w = icons->w * .25f, h = icons->h * .25f;
  SDL_FRect src{i % 4 * w + 3, i / 4 * h + 3, w - 6, h - 6},
      dst{x - size / 2, y - size / 2, size, size};
  SDL_RenderTexture(r, icons, &src, &dst);
}
#include "../games/arcana/arcana.hpp"
#include "../games/station/station.hpp"
SDL_Texture *sprites;
void sprite(int i, float x, float y, float w, float h) {
  SDL_FRect src{float(314 * (i % 4) + 7), float(313 * (i / 4) + 8), 299, 295},
      dst{x - w / 2, y - h, w, h};
  SDL_RenderTexture(r, sprites, &src, &dst);
}
void fx(int);
void markComplete(int);
int unlocked = 0;
void save();
#include "../games/racing/racing.hpp"
struct Mount {
  bool mounted = false;
  int model = 0, level = 0;
  float dist = 0, speed = 0, energy = 100;
  void horse(Point p) {
    auto &w = world;
    Color coats[] = {0xb46232, 0xf0dabb, 0x4a3032};
    Color c = coats[model % 3];
    w.orb(p + Point{0, 1.17, 0}, .46, .51, 1, c);
    w.orb(p + Point{0, 1.63, .75}, .29, .64, .35, c);
    w.orb(p + Point{0, 2, 1.04}, .25, .31, .44, c);
    w.orb(p + Point{0, 1.47, 0}, .49, .17, .57, 0x692e19);
    w.orb(p + Point{0, 1.6, .11}, .4, .11, .43, 0x271e22);
    w.orb(p + Point{0, 1.93, 1.38}, .19, .19, .25, 0x57342b);
    for (int i = 0; i < 9; i++)
      w.orb(
          p + Point{.035f * sin(i + dist), 1.52f + i * .085f, .41f + i * .048f},
          .12, .14, .15, 0x2b191b);
    for (float s : {-1.f, 1.f}) {
      w.orb(p + Point{s * .213f, 2.08, 1.16}, .053, .05, .046, ink);
      w.orb(p + Point{s * .43f, 1.19, .06}, .04, .39, .065, 0x704722);
      w.orb(p + Point{s * .46f, .9, .08}, .04, .08, .11, 0xeab15a);
      w.block(p + Point{s * .15f, 2.19, .92}, .07, .23, .08, -1, c, .2);
      for (float z : {-.61f, .61f}) {
        float t = sin(dist * 1.5f + s * 1.6f + z * 2) * min(1.f, speed * .18f);
        w.orb(p + Point{s * .27f, .78f, z + t * .08f}, .14, .47, .18, c);
        w.orb(p + Point{s * .27f, max(.06f, .23f * t + .06f), z + t * .19f},
              .115, .1, .15, 0x201d20);
        w.block(p + Point{s * .27f, max(0.f, .23f * t), z + t * .19f}, .094, .6,
                .1, -1, 0x402831);
      }
    }
    w.orb(p + Point{.09f * sin(dist), .92, -.96}, .14, .54, .13, 0x3c2420);
    if (mounted)
      w.person(p + Point{0, .93, 0}, 0x365782, 0, -1);
  }
};
#include "../games/depths/depths.hpp"
#include "../games/valley/valley.hpp"
