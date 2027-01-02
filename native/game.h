#pragma once
#include "models.h"
#include <ctime>
#include <queue>
#include <random>
mt19937 rng{unsigned(time(nullptr))};
int pick(int n) { return int(rng() % n); }
const char *maps[2][11] = {
    {"#############", "#...#...#...#", "#...........#", "#..##...##..#", "#..#.....#..#", "#.....#.....#",
     "#..#.....#..#", "#..##...##..#", "#...........#", "#...#...#...#", "#############"},
    {"#############", "#.....#.....#", "#..#.....#..#", "#..#..#..#..#", "#....###....#", "###.......###",
     "#....###....#", "#..#..#..#..#", "#..#.....#..#", "#.....#.....#", "#############"}};
const char *zones[] = {"PELAGIC LAB", "SUNBLOOM"};
P nodes[] = {{4, 4}, {44, 4}, {4, 36}, {44, 36}, {24, 8}, {24, 32}};
enum Phase { Lobby, Play, Bite, Vote, End };
struct Actor {
  P p;
  float yaw;
  int alive, vote, witness;
};
struct Game {
  int zone, bad, phase, players, food, reported, caller, expelled, win, done[6];
  float kill, jam, timer, clock;
  Actor a[7];
} g;
int me = 0;
struct Cmd {
  float x, z, yaw;
  int action, seq;
};
Cmd cmd[7]{};
int seen[7]{}, goal[7]{};
float repairDelay = 0;
V at(P p, float y = 0) { return {p.x, y, p.y}; }
bool wall(int x, int y) { return x < 0 || y < 0 || x >= 13 || y >= 11 || maps[g.zone][y][x] == '#'; }
bool blocked(P p) { return wall(int(floorf(p.x / 4 + .5f)), int(floorf(p.y / 4 + .5f))); }
bool line(P a, P b) {
  int n = 1 + int(glm::length(a - b) * 2);
  for (int j = 1; j < n; j++)
    if (blocked(glm::mix(a, b, float(j) / n)))
      return false;
  return true;
}
float dist(int i, int j) { return glm::distance(g.a[i].p, g.a[j].p); }
int nearest(int i, int life = 1, float range = 100) {
  int id = -1;
  for (int j = 0; j < 7; j++)
    if (i != j && g.a[j].alive == life && dist(i, j) < range && line(g.a[i].p, g.a[j].p)) {
      id = j;
      range = dist(i, j);
    }
  return id;
}
int relay(int i, float limit = 100) {
  int best = -1;
  for (int j = 0; j < 6; j++)
    if (!g.done[j]) {
      float d = glm::distance(nodes[j], g.a[i].p);
      if (d < limit) {
        best = j;
        limit = d;
      }
    }
  return best;
}
void reset(int zone, int role, int players) {
  g = Game{};
  g.phase = Play;
  g.zone = zone;
  g.players = players;
  g.bad = role == 2 ? 0 : role == 1 ? 1 + pick(6) : pick(7);
  g.food = g.expelled = -1;
  g.kill = 9;
  g.jam = 16;
  repairDelay = 14;
  for (int i = 0; i < 7; i++) {
    P starts[] = {{24, 12}, {21, 12}, {27, 12}, {21, 8}, {27, 8}, {24, 5}, {24, 15}};
    P hall[] = {{24, 20}, {21, 20}, {27, 20}, {16, 20}, {32, 20}, {12, 20}, {36, 20}};
    float a = zone ? (i % 2 ? pi / 2 : -pi / 2) : i == 0 ? pi : (i == 6 ? pi : 0.f);
    g.a[i] = {zone ? hall[i] : starts[i], a, 1, -2, 0};
    goal[i] = pick(6);
    cmd[i] = {0, 0, a + pi, 0, 0};
    seen[i] = 0;
  }
}
void moveActor(int i, P v, float dt) {
  Actor &a = g.a[i];
  float l = glm::length(v);
  if (l > 1)
    v /= l;
  for (P axis : {P(1, 0), P(0, 1)}) {
    P p = a.p + v * axis * dt * (i < g.players ? 5.8f : 3.75f);
    bool ok = true;
    for (float x : {-.7f, .7f})
      for (float y : {-.7f, .7f})
        if (blocked(p + P(x, y)))
          ok = false;
    if (ok)
      a.p = p;
  }
}
// Breadth-first search through walkable modules. Route through cell centres at turns.
P route(P p, P dest) {
  auto id = [](P q) { return int(q.y / 4 + .5f) * 13 + int(q.x / 4 + .5f); };
  auto pt = [](int n) { return P(n % 13 * 4, n / 13 * 4); };
  int s = id(p), d = id(dest), prev[143]{};
  if (s == d)
    return dest;
  queue<int> q;
  q.push(d);
  prev[d] = d;
  while (!q.empty() && !prev[s]) {
    int n = q.front();
    q.pop();
    for (int k : {n - 1, n + 1, n - 13, n + 13})
      if (!wall(k % 13, k / 13) && !prev[k]) {
        prev[k] = n;
        q.push(k);
      }
  }
  P c = pt(s), next = pt(prev[s]);
  if ((next.x == c.x && abs(p.x - c.x) > .27f) || (next.y == c.y && abs(p.y - c.y) > .27f))
    return c;
  return next;
}
void report(int i, int j) {
  g.phase = Vote;
  g.timer = 20;
  g.caller = i;
  g.reported = j;
  for (auto &a : g.a) {
    if (!a.alive)
      a.alive = -1;
    a.vote = -2;
  }
}
void attack(int j) {
  int b = g.bad;
  g.food = j;
  g.phase = Bite;
  g.timer = 0;
  P d = g.a[j].p - g.a[b].p;
  g.a[b].yaw = atan2f(d.x, d.y);
  for (int k = 0; k < 7; k++)
    if (k != b && k != j && g.a[k].alive == 1 && dist(b, k) < 7 && line(g.a[b].p, g.a[k].p))
      g.a[k].witness = 1;
}
void finish() {
  int live = 0;
  for (auto a : g.a)
    live += a.alive == 1;
  if (g.a[g.bad].alive != 1 || count(g.done, g.done + 6, 1) == 6)
    g.win = 1;
  else if (live <= 2)
    g.win = 2;
  if (g.win)
    g.phase = End;
}
void tick(float dt) {
  if (g.phase == End || g.phase == Lobby)
    return;
  g.clock += dt;
  if (g.phase == Bite) {
    g.timer += dt;
    if (g.timer >= 1.55f) {
      g.a[g.food].alive = 0;
      g.kill = 14;
      g.phase = Play;
      finish();
    }
    return;
  }
  if (g.phase == Vote) {
    g.timer -= dt;
    bool ready = true;
    int votes[8]{};
    for (int i = 0; i < 7; i++) {
      Actor &a = g.a[i];
      if (a.alive != 1)
        continue;
      if (i >= g.players && a.vote == -2 && g.timer < 16 - i) {
        a.vote = -1;
        if (a.witness)
          a.vote = g.bad;
        else if (pick(3)) {
          int j = pick(7);
          if (j != i && g.a[j].alive == 1)
            a.vote = j;
        }
      }
      if (cmd[i].seq != seen[i]) {
        seen[i] = cmd[i].seq;
        int j = cmd[i].action - 20;
        if (j >= -1 && j < 7 && (j == -1 || g.a[j].alive == 1))
          a.vote = j;
      }
      if (a.vote == -2)
        ready = false;
      else
        votes[a.vote + 1]++;
    }
    if (g.timer <= 0 || (ready && g.timer < 12)) {
      int maxVotes = *max_element(votes, votes + 8);
      int v = int(max_element(votes, votes + 8) - votes) - 1;
      g.expelled = count(votes, votes + 8, maxVotes) == 1 ? v : -1;
      if (g.expelled >= 0)
        g.a[g.expelled].alive = -1;
      for (auto &a : g.a)
        a.witness = 0;
      g.phase = Play;
      g.kill = 9;
      finish();
    }
    return;
  }
  repairDelay -= dt;
  g.kill = max(0.f, g.kill - dt);
  g.jam = max(0.f, g.jam - dt);
  for (int i = 0; i < 7 && g.phase == Play; i++) {
    Actor &a = g.a[i];
    if (a.alive != 1)
      continue;
    bool bot = i >= g.players, bad = i == g.bad;
    int action = 0;
    if (bot) {
      int target = nearest(i);
      if (glm::distance(nodes[goal[i]], a.p) < .45f)
        goal[i] = pick(6);
      if (!bad && repairDelay < 3 && relay(i) >= 0)
        goal[i] = relay(i);
      P dest = bad && g.kill <= 2 && target >= 0 ? g.a[target].p : nodes[goal[i]];
      P v = route(a.p, dest) - a.p;
      if (glm::length(v) > .04f) {
        a.yaw = atan2f(v.x, v.y);
        moveActor(i, glm::normalize(v), dt);
      }
      action = bad && g.jam <= 0 && count(g.done, g.done + 6, 1) > 0 ? 2 : 1;
    } else {
      auto &c = cmd[i];
      a.yaw = c.yaw;
      moveActor(i, P(c.x, c.z), dt);
      if (c.seq != seen[i]) {
        seen[i] = c.seq;
        action = c.action;
      }
    }
    int dead = nearest(i, 0, 3.2f), victim = nearest(i, 1, 3.4f), n = relay(i, 2.7f);
    if (action == 1 && dead >= 0 && (!bad || !bot))
      report(i, dead);
    else if (bad && action == 1 && g.kill <= 0 && victim >= 0)
      attack(victim);
    else if (bad && action == 2 && g.jam <= 0) {
      for (int &on : g.done)
        if (on) {
          on = 0;
          g.jam = 32;
          break;
        }
    } else if (!bad && n >= 0 && ((bot && repairDelay <= 0) || (!bot && action == 10 + n))) {
      g.done[n] = 1;
      if (bot)
        repairDelay = 16;
      finish();
    }
  }
}
void buildLevel(int zone) {
  out = &level;
  level.verts.clear();
  if (zone < 0)
    studio();
  else {
    int accent = zone ? 0xffb653 : 0x42ebff;
    for (int z = 0; z < 11; z++)
      for (int x = 0; x < 13; x++) {
        V p(x * 4, 0, z * 4);
        if (!wall(x, z)) {
          box(T(p - Y * .12f), {3.986, .24, 3.986}, zone ? 0x987864 : 0x496884);
          for (float s : {-1.f, 1.f}) {
            box(T(p + V(1.7f * s, .004f, 0)), {.046, .008, 3.96}, 0x9facb3);
            for (int j = 0; j < 3; j++)
              box(T(p + V(1.47f * s, .008f, 1.22f + j * .14f)), {.24, .01, .054}, accent, .65f);
          }
          box(T(p + Y * 5.34f), {3.98, .2, 3.98}, zone ? 0xc1dcdb : 0x173052, .22f);
          if ((z == 2 || z == 8) && x > 1 && x < 11) {
            for (float side : {-1.f, 1.f}) {
              M beam = T(p + V(0, 4.76f, side * 1.82f));
              box(beam, {4, .37, .22}, ink);
              box(beam * T(-Y * .19f), {3.85, .034, .07}, accent, 1);
            }
            for (float r : {-.9f, .9f})
              box(T(p + V(r, 5.13, 0)), {.09, .12, 4}, 0x8db7cf);
          } else if ((x + z) % 2 == 0) {
            box(T(p + Y * 5.08f), {2.8, .22, .59}, ink);
            box(T(p + Y * 4.95f), {2.52, .055, .35}, 0xfff4da, 1);
          }
          continue;
        }
        for (int face = 0; face < 4; face++) {
          int dx[] = {0, 1, 0, -1}, dz[] = {1, 0, -1, 0};
          if (wall(x + dx[face], z + dz[face]))
            continue;
          M m = T(p) * R(face * pi / 2) * T(Z * 2.f);
          bool window = (x + z) % 3 == 1;
          box(m * T({0, 2.6, -.18}), {4, 5.4, .34},
              window ? (zone ? 0x71adc6 : 0x146aa3) : (zone ? 0x965139 : 0x314b68), window ? .7f : 0.f);
          for (float s : {-1.f, 1.f}) {
            box(m * T({s * 1.88, 2.5, .1}), {.23, 5.1, .38}, ink);
            box(m * T({s * 1.88, 2.55, .305}), {.048, 2.2, .018}, accent, 1);
            box(m * T({0, 2.5 + 2.2 * s, .16}), {3.72, .59, .46}, 0x20324a);
            box(m * T({0, 2.5 + 1.97 * s, .41}), {3.42, .066, .05}, accent, 1);
          }
          if (window) {
            for (int j = 0; j < 6; j++) {
              M a = m * T({-1.42 + j * .53, .64, .14});
              if (zone) {
                for (float k : {-.5f, .5f})
                  ball(a * R(k, Z) * T(Y * .63f), {.17, .82, .09}, j % 2 ? 0x60b950 : 0x1d8a69, 10);
                ball(a * T(Y * (1.15f + .4f * sinf(j))), V(.18f), gold);
              } else {
                M fish = a * T(Y * (1.65f + .88f * sinf(j * 4.f)));
                ball(fish, {.27, .13, .09}, j % 2 ? gold : coral, 10);
                ball(fish * T({-.26, 0, 0}), {.08, .16, .04}, 0xff9a34, 8);
                ball(fish * T({.15, .04, .075}), V(.03f), ink, 8);
              }
            }
          } else {
            box(m * T({0, 2.49, .025}), {3.36, 3.48, .13}, zone ? 0xd38646 : 0x567591);
            for (int k = 0; k < 5; k++)
              box(m * T({-.96, 1.2 + k * .18, .12}), {.9, .09, .07}, ink);
            for (float s : {-.45f, 0.f, .45f})
              box(m * T({s, 3.04, .12}) * R(-.53, Z), {.225, .82, .085}, accent, .6f);
            box(m * T({1.2, 1.72, .18}), {.48, .8, .21}, ink);
            box(m * T({1.2, 1.84, .298}), {.34, .3, .04}, mint, 1);
          }
        }
      }
  }
  level.upload(true);
  out = &dyn;
}
void relayModels(float t) {
  for (int j = 0; j < 6; j++) {
    M canopy = T(at(nodes[j], 4.22f));
    for (int k = 0; k < 16; k++) {
      M ring = canopy * R(k * pi / 8);
      box(ring * T(Z * 1.61f), {.64, .27, .25}, ink);
      box(ring * T(Z * 1.61f - Y * .15f), {.54, .06, .21}, g.done[j] ? mint : gold, 1);
      if (k % 4 == 0)
        box(ring * T(Z * 1.6f + Y * .56f), {.12, 1.1, .12}, 0x8190a3);
    }
    if (g.zone) {
      for (int k = 0; k < 8; k++) {
        M vine = canopy * R(k * pi / 4) * T(Z * 1.8f);
        for (int i = 0; i < 4; i++)
          ball(vine * T(-Y * (.15f * i)) * R(.62f * sinf(i * 2.f + k + t * .45f), Z), {.125, .23, .09},
               i % 2 ? 0x259967 : 0x87ce53, 8);
      }
    } else {
      ball(canopy * T(-Y * .5f), {.62, .37, .62}, 0x5bc5ff, 16, .8f, 0, pi / 2);
      for (int i = 0; i < 9; i++) {
        M tentacle = canopy * R(tau * i / 9) * T(Z * .37f - Y * .5f);
        for (int h = 0; h < 4; h++) {
          tentacle = tentacle * R(.25f * sinf(t * 2 + i + h), X) * T(-Y * .16f);
          box(tentacle, {.045, .21, .045}, mint, .9f);
        }
      }
    }
    M m = T(at(nodes[j]));
    int color = g.done[j] ? 0x49ff83 : gold;
    floorShadow(at(nodes[j]), 1.25);
    for (int k = 0; k < 12; k++) {
      M a = m * R(k * pi / 6);
      box(a * T({0, .17, .93}), {.48, .28, .13}, ink);
      box(a * T({0, .32, .93}), {.41, .03, .11}, color, 1);
    }
    M core = m * T({0, 1.2 + .15 * sin(t * 2 + j), 0}) * R(t) * R(.785f, X) * R(.785f, Z);
    box(core, V(.74), color, .64f);
    for (int k = 0; k < 3; k++) {
      box(core * T(Y * .38f), {.53, .03, .53}, white, 1);
      core = core * R(pi / 2, Z);
    }
  }
}
