#pragma once
#include "render.hpp"
SDL_Texture *terminal, *motion, *jungle, *tarot;
struct Point {
  float x, y, z;
  Point operator+(Point b) const { return {x + b.x, y + b.y, z + b.z}; }
  Point operator-(Point b) const { return {x - b.x, y - b.y, z - b.z}; }
  Point operator*(float s) const { return {x * s, y * s, z * s}; }
};
struct World {
  // Preserve the 480-wide camera units used by the scene modules.
  static constexpr int w = 640, h = 360;
  static constexpr float scale = w / 480.f;
  SDL_Texture *screen = nullptr;
  unsigned char *tex = nullptr, *lab = nullptr;
  unsigned char *consoles = nullptr;
  int cw, ch;
  int labW, labH;
  int width, height;
  unsigned pixels[w * h];
  float depths[w * h];
  Point eye, pivot{};
  float rotation = 0, focal = 240;
  float cr = 1, sr = 0, ct = 1, st = 0;
  void pose(Point anchor, float yaw, float roll = 0, float pitch = 0) {
    cr = cos(roll);
    sr = sin(roll);
    ct = cos(pitch);
    st = sin(pitch);
    pivot = anchor;
    rotation = yaw;
  }
  Point transform(Point p) const {
    if (sr || st) {
      p = {p.x * cr - p.y * sr, p.x * sr + p.y * cr, p.z};
      p = {p.x, p.y * ct + p.z * st, p.z * ct - p.y * st};
    }
    if (rotation == 0)
      return p + pivot;
    return pivot + Point{p.x * cos(rotation) + p.z * sin(rotation), p.y,
                         p.z * cos(rotation) - p.x * sin(rotation)};
  }
  float cs, sn, cp, sp, farZ;
  Color fog;
  bool torch = false;
  // UV materials shared by the garage and all cars on the circuit.
  enum Material {
    Enamel = 20,
    Glass,
    Tread,
    Lens,
    Mesh,
    Livery,
    Impact,
    Blood,
    Pane,
    Snow
  };
  Color materials[6][128][128];
  void makeMaterials() {
    for (int y = 0; y < 128; y++)
      for (int x = 0; x < 128; x++) {
        unsigned hash = (x + y * 128u) * 2654435761u;
        float grain = ((hash ^ (hash >> 13)) % 23) / 255.f;
        float u = x / 128.f, v = y / 128.f;
        float glint = exp(-abs(v - .23f + .08f * u) * 24);
        materials[0][y][x] =
            mix(0x272933, white, .52f + .26f * (1 - v) + grain + .28f * glint);
        materials[1][y][x] =
            mix(0x101827, 0xa6dfff,
                .14f + .56f * (1 - v) + ((x + y / 2) % 62 < 9 ? .23f : 0));
        materials[2][y][x] = ((x + abs(y - 64) / 2) % 26 < 6 || y % 32 < 4)
                                 ? 0x363639
                                 : 0xcccccc;
        materials[3][y][x] =
            mix(0x777777, white,
                .24f + .49f * (1 - v) + .2f * cos(x * .55f) + grain);
        materials[4][y][x] = (x % 14 < 3 || y % 12 < 3) ? 0xffffff : 0x292929;
        float slash = u + .32f * v;
        materials[5][y][x] =
            (slash > .6f && slash < .73f) || (slash > .76f && slash < .8f)
                ? 0x292c37
            : (slash > .83f && slash < 1.18f && ((x / 12 + y / 32) % 2))
                ? 0x646776
                : materials[0][y][x];
      }
  }
  bool init() {
    makeMaterials();
    int n;
    tex = stbi_load("assets/tiles.png", &width, &height, &n, 4);
    consoles = stbi_load("assets/consoles.png", &cw, &ch, &n, 4);
    if (!consoles)
      return false;
    lab = stbi_load("assets/lab.png", &labW, &labH, &n, 4);
    if (!lab)
      return false;
    screen = SDL_CreateTexture(r, SDL_PIXELFORMAT_XRGB8888,
                               SDL_TEXTUREACCESS_STREAMING, w, h);
    if (screen)
      SDL_SetTextureScaleMode(screen, SDL_SCALEMODE_NEAREST);
    return tex && screen;
  }
  void begin(Point p, float yaw, float pitch, Color top, Color horizon,
             float range, bool light = false) {
    eye = p;
    focal = 240;
    pose({}, 0);
    cs = cos(yaw);
    sn = sin(yaw);
    cp = cos(pitch);
    sp = sin(pitch);
    farZ = range;
    fog = horizon;
    torch = light;
    fill_n(depths, w * h, 0.f);
    for (int j = 0; j < h; j++)
      fill_n(pixels + j * w, w, mix(top, horizon, j / (130.f * scale)));
  }
  void present() {
    SDL_UpdateTexture(screen, nullptr, pixels, w * 4);
    SDL_RenderTexture(r, screen, nullptr, nullptr);
  }
  struct Vertex {
    Point p;
    float u, v;
  };
  Vertex view(Point p, float u, float v) {
    p = transform(p) - eye;
    float z = p.z * cs + p.x * sn;
    return {{p.x * cs - p.z * sn, p.y * cp + z * sp, z * cp - p.y * sp}, u, v};
  }
  float opacity = 1;
  void triangle(Vertex a, Vertex b, Vertex c, int tile, Color tint,
                float shade) {
    auto project = [this](Vertex q) {
      float d = 1 / q.p.z;
      return Point{w * .5f + scale * focal * q.p.x * d,
                   h * .5f - scale * focal * q.p.y * d, d};
    };
    auto A = project(a), B = project(b), C = project(c);
    int l = max(0, int(min({A.x, B.x, C.x}))),
        t = max(0, int(min({A.y, B.y, C.y}))),
        right = min(w - 1, int(max({A.x, B.x, C.x}))),
        bottom = min(h - 1, int(max({A.y, B.y, C.y})));
    if (l > right || t > bottom)
      return;
    Point e = B - A, f = C - A;
    float det = e.x * f.y - e.y * f.x;
    if (abs(det) < .001)
      return;
    for (int j = t; j <= bottom; j++)
      for (int i = l; i <= right; i++) {
        float dx = i + .5f - A.x, dy = j + .5f - A.y,
              m = (dx * f.y - dy * f.x) / det, n = (dy * e.x - dx * e.y) / det,
              k = 1 - m - n;
        if (min({m, n, k}) < -.00001)
          continue;
        int ix = j * w + i;
        float da = k * A.z, db = m * B.z, dc = n * C.z, d = da + db + dc;
        if (d <= depths[ix])
          continue;

        float z = 1 / d;
        Color col = tint;
        if (tile >= 0) {
          float u = (a.u * da + b.u * db + c.u * dc) * z,
                v = (a.v * da + b.v * db + c.v * dc) * z;
          if (tile >= 30 && tile <= 33) {
            int x = int(((tile - 30) % 2 + .01f + .98f * u) * cw / 2),
                y = int(((tile - 30) / 2 + .01f + .98f * v) * ch / 2);
            auto rgb = consoles + 4 * (y * cw + x);
            col = (rgb[0] << 16) | (rgb[1] << 8) | rgb[2];
          } else if (tile >= Enamel) {
            int tx = clamp(int(u * 128), 0, 127),
                ty = clamp(int(v * 128), 0, 127);
            if (tile == Snow) {
              unsigned seed = (tx * 12347u + ty * 911u) * 2654435761u;
              float grain = ((seed >> 24) & 255) * .00031f;
              float ridge = (tx + ty / 20) % 12 < 2 ? .055f : 0;
              col = mix(tint, 0x526db0, grain + ridge);
            } else if (tile == Pane) {
              col = 0xa0ebff;
            } else if (tile == Impact || tile == Blood) {
              float radius = hypot(u - .5f, v - .5f);
              float edge = .38f + .06f * sin(11 * atan2(v - .5f, u - .5f));
              if (tile == Blood)
                edge += .08f * sin(17 * atan2(u - .5f, v - .5f));
              if (radius > edge)
                continue;
              col = tile == Blood   ? 0x8f0e16
                    : radius < .22f ? 0x080607
                    : radius < .31f ? 0x312721
                                    : 0xa39784;
            } else {
              auto value = materials[tile - Enamel][ty][tx];
              col = 0;
              for (int shift : {0, 8, 16})
                col |=
                    (((value >> shift) & 255) * ((tint >> shift) & 255) / 255)
                    << shift;
            }
          } else {
            int x = int((tile % 4 + .02 + .96 * u) * width / 4),
                y = int((tile / 4 + .02 + .96 * v) * height / 4);
            auto q =
                tile < 16
                    ? tex + 4 * (x + y * width)
                    : lab + 4 * (int((tile % 2 + .02 + .96 * u) * labW / 2) +
                                 labW * int(((tile - 16) / 2 + .02 + .96 * v) *
                                            labH / 2));
            col = q[0] * 65536 + q[1] * 256 + q[2];
          }
        }
        depths[ix] = d;
        float power = shade;
        if (torch)
          power *= .38f + 1.25f * max(0.f, 1 - ((i - w / 2) * (i - w / 2) +
                                                (j - h / 2) * (j - h / 2)) /
                                                   (25000.f * scale * scale));
        Color lit = mix(mix(0, col, power), fog, z / farZ);
        pixels[ix] = opacity < 1 ? mix(pixels[ix], lit, opacity) : lit;
      }
  }
  void quad(Point a, Point b, Point c, Point d, int tile, Color tint = white,
            float shade = 1) {
    Vertex in[] = {view(a, 0, 0), view(b, 1, 0), view(c, 1, 1), view(d, 0, 1)},
           out[8];
    int count = 0;
    for (int i = 0; i < 4; i++) {
      auto p = in[i], q = in[(i + 1) % 4];
      bool front = p.p.z >= .08;
      if (front)
        out[count++] = p;
      if (front != (q.p.z >= .08)) {
        float s = (.08f - p.p.z) / (q.p.z - p.p.z);
        out[count++] = {p.p + (q.p - p.p) * s, p.u + s * (q.u - p.u),
                        p.v + s * (q.v - p.v)};
      }
    }
    for (int i = 2; i < count; i++)
      triangle(out[0], out[i - 1], out[i], tile, tint, shade);
  }
  void block(Point p, float x, float y, float z, int tile, Color col = white,
             float taper = 1) {
    Point v[8];
    for (int i = 0; i < 8; i++) {
      float s = i >= 4 ? taper : 1;
      v[i] = p + Point{(i == 1 || i == 2 || i == 5 || i == 6 ? x : -x) * s,
                       i >= 4 ? y : 0, (i % 4 >= 2 ? z : -z) * s};
    }
    for (int i = 0; i < 4; i++) {
      int j = (i + 1) % 4;
      quad(v[4 + i], v[4 + j], v[j], v[i], tile, col, i % 2 ? .65 : .88);
    }
    quad(v[4], v[5], v[6], v[7], tile, col);
  }
  void orb(Point p, float x, float y, float z, Color col, int tile = -1) {
    auto node = [&](int i, int j) {
      float a = i * .785398f, b = (j - 2) * .785398f;
      return p + Point{x * cos(a) * cos(b), y * sin(b), z * sin(a) * cos(b)};
    };
    for (int i = 0; i < 8; i++)
      for (int j = 0; j < 4; j++)
        quad(node(i, j + 1), node(i + 1, j + 1), node(i + 1, j), node(i, j),
             tile, col, .32f + j * .19f + .1f * cos(float(i)));
  }
  void person(Point p, Color coat, float stride, float swing = 0) {
    Color trim = 0xe5b463, leather = 0x532f26, steel = 0xaac1cf;
    for (float s : {-1.f, 1.f}) {
      orb(p + Point{s * .145f, .55f, stride * s * .5f}, .14, .32, .15,
          0x353344);
      orb(p + Point{s * .15f, .24f, stride * s}, .115, .26, .12, leather);
      orb(p + Point{s * .15f, .09f, stride * s + .055f}, .13, .09, .19,
          leather);
      orb(p + Point{s * .34f, 1.16f, -stride * s}, .136, .23, .135, coat);
      orb(p + Point{s * .37f, .98f, .05f - stride * s}, .105, .19, .12,
          leather);
      orb(p + Point{s * .31f, 1.32f, 0}, .185, .145, .19, steel);
      orb(p + Point{s * .31f, 1.26f, 0}, .19, .043, .19, trim);
    }
    orb(p + Point{0, 1.1, 0}, .33, .41, .235, coat);
    block(p + Point{0, .63, 0}, .315, .32, .21, -1, coat, .71);
    block(p + Point{0, .64, 0}, .32, .045, .215, -1, trim);
    orb(p + Point{0, .935, 0}, .32, .083, .23, leather);
    orb(p + Point{0, 1.58, 0}, .195, .235, .205, 0xbb7c59);
    orb(p + Point{0, 1.67, -.04}, .227, .21, .224, coat);
    orb(p + Point{0, 1.63, -.04}, .233, .037, .23, trim);
    quad(p + Point{-.22, 1.4, -.21}, p + Point{.22, 1.4, -.21},
         p + Point{.41, .49, -.32f - stride},
         p + Point{-.41, .49, -.32f - stride}, -1, coat);
    if (swing >= 0) {
      orb(p + Point{-.28, 1.13, -.32}, .33, .4, .087, trim);
      orb(p + Point{-.28, 1.13, -.35}, .29, .36, .09, 0x323955);
      orb(p + Point{-.28, 1.13, -.41}, .12, .12, .07, trim);
      block(p + Point{.43f, .92f, .09f}, .16, .055, .055, -1, trim);
      Point grip = p + Point{.43f, .96f, .09f};
      Point tip =
          grip + Point{-.64f * swing, .99f - 1.27f * swing, 1.35f * swing};
      Point width{.05, 0, 0};
      quad(grip - width, grip + width, tip + width, tip - width, -1, white);
      orb(grip + Point{0, .05f * swing, .16f * swing}, .11, .11, .13, leather);
    }
  }
  void tree(Point p) {
    block(p, .28, 3, .28, 6, white, .5);
    orb(p + Point{0, 3.8, 0}, 2, 2, 2, 0x589932, 7);
  }
} world;
