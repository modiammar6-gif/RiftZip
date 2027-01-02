#pragma once
#include "render.h"
int colors[] = {0xff394f, 0x3ecafc, 0x96ed43, 0xffac20, 0xa37aff, 0x2ce2b3, 0xff76ba};
string names[] = {"PIP", "BREEZE", "KIWI", "HONEY", "IRIS", "REEF", "ROSIE"};
float ease(float x) {
  x = clamp(x, 0.f, 1.f);
  return x * x * (3 - 2 * x);
}
void zipper(M base, int who, float time, float bite = 0, int detail = 36) {
  int color = colors[who];
  float open = ease((bite - .14f) / .32f) * (1 - ease((bite - .67f) / .23f));
  float pull = ease(bite / .28f) * (1 - ease((bite - .85f) / .15f));
  M head = base * T(Y * (.025f * sinf(time * 3 + who))) * R(.04f * sinf(time * 2 + who), Z);
  M top;
  if (open > .001f) {
    ball(head * T(-Z * .37f), {.88f, .76f, .58f}, 0x360e24, 24);
    ball(head * T(V(0, -.37, .19)), {.63f, .19f, .6f}, 0xf23768, 24, .9f);
  }
  for (int s : {-1, 1}) {
    M jaw = head * T(-Z * .43f) * R(-open * s * .52f, X) * T(Z * .43f);
    if (s == 1)
      top = jaw;
    ball(jaw, V(1), color, detail, .36f, s < 0 ? -pi / 2 : .095f, s < 0 ? -.095f : pi / 2);
    ball(jaw * T(Y * (s * .057f)), {1, .075f, 1}, 0x162035, detail, .2f);
    if (open > .005f)
      ball(jaw, {.895f, .073f, .895f}, 0x811331, 24);
    for (int j = 0; j < 48; j++) {
      float a = tau * (j + (s == 1 ? .5f : 0)) / 48;
      M edge = jaw * R(a);
      box(edge * T({0, s * (.025f + open * .027f), 1.006f}), {.072f, .096f, .056f}, 0xe7eeff, 0, 1);
      box(edge * T({0, .165f * s, .986f}), {.076f, .018f, .012f}, 0xffdaba, .12f);
      if (open > .02f && j % 2 == 0 && cosf(a) > -.25f) {
        float len = (j % 4 ? .18f : .265f) * open;
        M fang = edge * T({0, -s * .035f, .824f});
        for (int k = 0; k < 8; k++) {
          auto q = [&](int h, float t) {
            float b = h * tau / 8;
            V n(cosf(b), -.36f * s, sinf(b));
            return Vertex{
                V(fang * glm::vec4(.103f * (1 - t) * cosf(b), -s * len * t, .103f * (1 - t) * sinf(b), 1)),
                glm::mat3(fang) * n,
                rgb(0xfff6d8),
                {.25f, .6f}};
          };
          out->tri(q(k, 0), q(k + 1, 0), q(k, 1));
        }
      }
    }
  }
  // Silhouettes remain identifiable across the room.
  M crown = top * T(Y * .96f);
  if (who == 2 || who == 5) {
    box(crown * T(Y * .115f), {.06, .31, .06}, 0x31734c);
    for (float s : {-1.f, 1.f})
      ball(crown * T({s * .2f, .25f, 0}) * R(-s * .94f, Z), {.115, .29, .07}, s > 0 ? 0xb7fb46 : 0x32b969,
           16);
  }
  if (who == 1 || who == 4) {
    for (float s : {-1.f, 1.f}) {
      M aerial = crown * T({s * .32f, 0, 0}) * R(-s * .45f, Z);
      box(aerial * T(Y * .11f), {.038, .36, .038}, ink);
      ball(aerial * T(Y * .32f), V(.106f), who == 1 ? gold : mint, 14, .8f);
    }
  }
  if (who == 3 || who == 6) {
    for (int i = 0; i < 5; i++)
      ball(crown * R(tau * i / 5, Z) * T(Y * .158f + Z * .16f), {.117, .199, .092}, white, 12);
    ball(crown * T(Z * .25f), V(.131f), gold, 14);
  }
  float blink = 1 - .93f * ease((sinf(time * 1.7f + who) - .98f) * 50);
  for (float s : {-1.f, 1.f}) {
    M eye = top * R(s * .36f) * R(-.435f, X) * T(Z * .987f) * R(.26f * open * s, Z);
    ball(eye, {.135f, .218f * blink, .069f}, 0x101327, 20, .96f);
    if (blink > .5f)
      ball(eye * T({-.034f, .07f, .065f}), V(.036f), white, 10, 1, -pi / 2, pi / 2, 1);
    M cheek = top * R(s * .645f) * R(-.29f, X) * T(Z * .998f);
    ball(cheek, {.112f, .046f, .015f}, 0xff8383, 12);
    M boot = base * T({s * .45f, -.89f, .13f + s * .055f * sinf(time * 6)});
    ball(boot, {.29f, .184f, .39f}, 0x18223d, 16);
    ball(boot * T({0, .015f, .052f}), {.275f, .171f, .37f}, color, 16);
    M ear = top * R(s * 1.45f) * R(-.48f, X) * T(Z * .96f);
    ball(ear, {.172f, .22f, .13f}, 0x22304a, 16);
    ball(ear * T(Z * .075f), {.135f, .164f, .088f}, gold, 16, .8f);
  }
  M slider = head * R(.12f + pull * 2.35f) * T(Z * 1.05f);
  box(slider, {.24f, .2f, .115f}, gold, 0, 1);
  M tab = slider * T(Z * .094f) * R(.15f + .26f * sinf(time * 4), Z) * R(-.25f, X);
  for (float s : {-1.f, 1.f})
    box(tab * T({s * .085f, -.18f, 0}), {.054f, .34f, .06f}, gold, 0, 1);
  box(tab * T(-Y * .34f), {.217f, .083f, .06f}, gold, 0, 1);
}
void floorShadow(V p, float size) {
  for (int i = 0; i < 3; i++)
    ball(T(p + Y * (.013f + i * .006f)), {size * (1 - .18f * i), .004f, size * (.77f - .13f * i)},
         i == 0   ? 0x344962
         : i == 1 ? 0x243450
                  : 0x18243c,
         20, 0, -pi / 2, pi / 2, .84f);
}
void showroom(float t, float bite) {
  for (int i = 0; i < 3; i++) {
    V p = i == 0 ? V(1.35, 1.56, 0) : i == 1 ? V(3.43, 1.03, -1.7) : V(-.12, 1, -1.7);
    float r = i == 0 ? 1.32f : .89f;
    floorShadow({p.x, 0, p.z}, r);
    zipper(T(p) *
               R((i == 0   ? -.32f
                  : i == 1 ? -.7f
                           : .34f) +
                 .14f * sinf(t)) *
               glm::scale(M(1), V(r)),
           i, t, i == 0 ? bite : 0);
  }
}
void studio() {
  box(T({0, -.25, 0}), {28, .5, 20}, 0x405878);
  for (int j = -7; j <= 7; j++) {
    box(T({j * 1.8, .002, 0}), {.023, .004, 20}, 0x223350);
    box(T({0, .002, j * 1.8}), {28, .004, .023}, 0x223350);
  }
  for (int i = 0; i < 64; i++) {
    M a = T({1.3, 1.8, -5}) * R(i * tau / 64, Z);
    box(a * T(Y * 3.9f), {.41, .63, .45}, 0x234567);
    box(a * T(Y * 3.6f + Z * .26f), {.343, .09, .08}, mint, 1);
    box(a * T(Y * 4.52f), {.37, .12, .12}, 0x50c4ff, 1);
  }
  for (int i = -8; i < 9; i++) {
    box(T({float(i) * 1.5, 1.6, -8}), {1.49, 14, 1}, 0x192f52);
    box(T({float(i) * 1.5, 1.6, -7.42}), {.045, 14, .1}, 0x409ccd, .7f);
  }
}
