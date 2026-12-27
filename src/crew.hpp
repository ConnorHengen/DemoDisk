#pragma once
#define CGLTF_IMPLEMENTATION
#include "cgltf.h"
// Static GLB node transforms are baked once. Pose the rigid limbs at runtime.
struct Actor {
  struct Face {
    Point p[3];
    Color color;
    int limb;
  };
  vector<Face> mesh;
  bool load(const char *path) {
    cgltf_options opt{};
    cgltf_data *data = nullptr;
    if (cgltf_parse_file(&opt, path, &data) != cgltf_result_success)
      return false;
    if (cgltf_load_buffers(&opt, data, path) != cgltf_result_success ||
        cgltf_validate(data) != cgltf_result_success) {
      cgltf_free(data);
      return false;
    }
    for (size_t i = 0; i < data->nodes_count; i++) {
      auto &node = data->nodes[i];
      if (!node.mesh)
        continue;
      float m[16];
      cgltf_node_transform_world(&node, m);
      string name = node.name ? node.name : "";
      for (size_t j = 0; j < node.mesh->primitives_count; j++) {
        auto &prim = node.mesh->primitives[j];
        cgltf_accessor *pos = nullptr;
        for (size_t n = 0; n < prim.attributes_count; n++)
          if (prim.attributes[n].type == cgltf_attribute_type_position)
            pos = prim.attributes[n].data;
        if (!pos || prim.type != cgltf_primitive_type_triangles)
          continue;
        Face face{};
        face.limb = name.starts_with("Arm") || name.starts_with("Hand")   ? 1
                    : name.starts_with("Leg") || name.starts_with("Boot") ? 2
                                                                          : 0;
        face.color = white;
        if (prim.material) {
          face.color = 0;
          for (int k = 0; k < 3; k++)
            face.color =
                face.color * 256 +
                int(255 * sqrt(clamp(prim.material->pbr_metallic_roughness
                                         .base_color_factor[k],
                                     0.f, 1.f)));
        }
        size_t count = prim.indices ? prim.indices->count : pos->count;
        for (size_t t = 0; t + 2 < count; t += 3) {
          for (int k = 0; k < 3; k++) {
            float a[3] = {};
            cgltf_accessor_read_float(
                pos,
                prim.indices ? cgltf_accessor_read_index(prim.indices, t + k)
                             : t + k,
                a, 3);
            auto axis = [&](int l) {
              return m[l] * a[0] + m[4 + l] * a[1] + m[8 + l] * a[2] +
                     m[12 + l];
            };
            face.p[k] = {axis(0), axis(1), axis(2)};
          }
          mesh.push_back(face);
        }
      }
    }
    cgltf_free(data);
    return !mesh.empty();
  }
  void paint(float phase, bool armed) {
    for (auto f : mesh) {
      for (auto &q : f.p) {
        float side = q.x < 0 ? -1 : 1;
        if (f.limb == 1) {
          float d = abs(q.x) - .25f;
          q.x = side * (.25f + q.z);
          if (armed) {
            q.z = d;
            q.y -= .12f * d;
          } else {
            q.z = q.y - 1.34f;
            q.y = 1.34f - d;
          }
        }
        if (f.limb == 2)
          q.z += side * (.86f - q.y) * sin(phase) * .26f;
      }
      auto [a, b, c] = f.p;
      Point u = b - a, v = c - a;
      float x = u.y * v.z - u.z * v.y, y = u.z * v.x - u.x * v.z,
            z = u.x * v.y - u.y * v.x;
      float light = .72f + (.18f * x + .24f * y + .14f * z) /
                               max(.0001f, sqrt(x * x + y * y + z * z));
      world.quad(a, b, c, c, -1, f.color, light);
    }
  }
} crew[3], weapons[4];
