#include "platform.h"
#include <cassert>
#include <fstream>
enum Screen { Home, Guide, Join, Room, Match };
Screen screen = Home;
int zone = 0, role = 0, built = -2, puzzle = -1, step = 0, sequence[6], previous = -1;
float yaw = pi, pitch = 0, t = 0, clickX, clickY, mouseX, mouseY, toastUntil = 0;
bool tap = false, running = true, paused = false, touch = false, locked = false;
string ip = "", notice = "";
SDL_FingerID leftID = -1, rightID = -1;
P stick(0), origin(0);
SDL_AudioDeviceID sound;
void beep(float hz = 710, float duration = .09f, float drop = .5f) {
  if (!sound)
    return;
  vector<short> wave(int(44100 * duration));
  for (size_t i = 0; i < wave.size(); i++) {
    float u = float(i) / wave.size();
    wave[i] = short((sinf(tau * hz * duration * u * (1 - drop * u * .5f)) + .2f * sinf(i * .27f)) * 6000 *
                    (1 - u) * min(1.f, u * 45));
  }
  SDL_QueueAudio(sound, wave.data(), wave.size() * 2);
}
void notify(string s) {
  notice = s;
  toastUntil = t + 2.6f;
}
void home() {
  netClose();
  screen = Home;
  paused = false;
  puzzle = -1;
  stick = P(0);
  SDL_StopTextInput();
}
void action(int code) {
  cmd[me].action = code;
  cmd[me].seq++;
}
void use() {
  if (g.phase != Play || g.a[me].alive != 1 || paused || puzzle >= 0)
    return;
  if (nearest(me, 0, 3.2f) >= 0 || g.bad == me) {
    action(1);
    return;
  }
  int n = relay(me, 2.7f);
  if (n < 0) {
    notify("MOVE CLOSER TO A GOLD CORE");
    return;
  }
  puzzle = n;
  step = 0;
  stick = P(0);
  for (int j = 0; j < 6; j++)
    sequence[j] = j;
  shuffle(sequence, sequence + 6, rng);
  beep();
}
void enter() {
  screen = Match;
  paused = false;
  previous = -1;
  pitch = 0;
  puzzle = -1;
  yaw = g.a[me].yaw;
  stick = P(0);
  built = -2;
  notify(me == g.bad ? "YOU ARE THE RIPPER" : "YOU ARE A MENDER");
}
void start() {
  reset(zone, role, mode == Host ? g.players : 1);
  enter();
}
bool button(string text, float x, float y, float w, float h, int bg = 0x253858, int fg = white,
            float size = 21) {
  bool hover = !locked && mouseX > x && mouseX < x + w && mouseY > y && mouseY < y + h;
  panel(x, y + 4, w, h, 0x071325, .7f);
  panel(x, y, w, h, bg);
  if (hover)
    panel(x, y, w, h, white, .13f);
  txt(text, x + w / 2, y + (h - size) / 2 - 1, min(size, (w - 20) * size / max(1.f, width(text, size))), fg,
      true);
  if (tap && clickX > x && clickX < x + w && clickY > y && clickY < y + h) {
    tap = false;
    beep();
    return true;
  }
  return false;
}
void shade() { rect(0, 0, W, H, 0x040d22, .69f); }
void menu() {
  float x = W * .052f;
  if (screen == Home) {
    panel(x - 24, 48, 492, 617, 0x081329, .91f, 28);
    txt("O R B I T A L    /    0 7", x + 5, 82, 20, mint);
    txt("RIFT", x, 114, 96);
    txt("ZIP", x + width("RIFT", 96) - 3, 114, 96, gold);
    txt("Seven friends. One hungry secret.", x + 5, 221, 22, 0xc0d5ed);
    if (button(string("MAP    /    ") + zones[zone] + "     >", x, 288, 442, 61))
      zone = 1 - zone;
    if (button(string("ROLE    /    ") +
                   (role == 0   ? "SURPRISE ME"
                    : role == 1 ? "MENDER"
                                : "RIPPER") +
                   "     >",
               x, 362, 442, 61))
      role = (role + 1) % 3;
    if (button("PLAY SOLO", x, 442, 442, 76, mint, ink, 28))
      start();
    if (button("HOST LAN", x, 536, 214, 58)) {
      if (connectLAN(true, ""))
        screen = Room;
      else
        notify("PORT 34210 UNAVAILABLE");
    }
    if (button("JOIN LAN", x + 228, 536, 214, 58)) {
      screen = Join;
      SDL_StartTextInput();
    }
    if (button("HOW TO PLAY", x, 612, 270, 40, ink, white, 16))
      screen = Guide;
    if (button("QUIT", x + 285, 612, 157, 40, ink, white, 16))
      running = false;
    panel(W - 189, 32, 151, 40, ink, .88f);
    txt("BUILD  0.2.0", W - 114, 43, 17, white, true);
    return;
  }
  shade();
  float c = W / 2;
  if (screen == Guide) {
    panel(c - 475, 60, 950, 600, ink);
    txt("FIELD GUIDE", c, 92, 44, mint, true);
    string lines[] = {"MENDERS   /   Find gold cores and repair all six.",
                      "RIPPER   /   Eat isolated players. Jam a restored core with Q.",
                      "Report the lost zipper left behind and vote the Ripper out.",
                      "One surviving Mender means the Ripper wins.",
                      "WASD moves. Mouse looks. E interacts. Esc opens the menu.",
                      "Touch controls: drag left to move, right to turn. Tap to act.",
                      "LAN uses your local Wi-Fi. Talk in person or on a voice call."};
    for (int i = 0; i < 7; i++)
      txt(lines[i], c, 177 + i * 49, 22, white, true);
    if (button("BACK", c - 170, 563, 340, 62, mint, ink))
      home();
  }
  if (screen == Join) {
    panel(c - 390, 80, 780, 280, ink);
    txt("ENTER HOST IP ADDRESS", c, 104, 27, mint, true);
    txt(ip + "_", c, 164, 43, white, true);
    if (button("BACK", c - 300, 249, 270, 65))
      home();
    if (button("CONNECT", c + 30, 249, 270, 65, mint, ink)) {
      if (connectLAN(false, ip)) {
        screen = Room;
        SDL_StopTextInput();
      } else
        notify("INVALID ADDRESS");
    }
  }
  if (screen == Room) {
    panel(c - 420, 132, 840, 460, ink);
    txt("LOCAL CREW", c, 172, 46, mint, true);
    txt(connection, c, 259, 25, white, true);
    txt(to_string(g.players) + " / 7 CONNECTED    +    BOTS FILL EMPTY SEATS", c, 324, 20, white, true);
    if (mode == Host && button("START MATCH", c - 195, 405, 390, 64, mint, ink)) {
      role = 0;
      start();
    }
    if (button("LEAVE", c - 195, 489, 390, 58))
      home();
  }
}
void puzzleUI() {
  shade();
  float c = W / 2;
  panel(c - 395, 86, 790, 546, ink);
  int kind = puzzle % 3;
  txt(kind == 0 ? "PULSE ORDER" : kind == 1 ? "REVERSE FLOW" : "COLOR MATCH", c, 123, 36, mint, true);
  txt(kind == 0   ? "TAP FROM 1 TO 6"
      : kind == 1 ? "TAP FROM 6 TO 1"
                  : "MATCH THE LIGHT ABOVE",
      c, 184, 20, white, true);
  if (kind == 2)
    panel(c - 48, 225, 96, 26, colors[step]);
  for (int i = 0; i < 6; i++) {
    int value = sequence[i];
    if (value < 0)
      continue;
    if (button(kind == 2 ? names[value] : to_string(value + 1), c - 330 + i % 3 * 224, 268 + i / 3 * 119, 210,
               101, kind == 2 ? colors[value] : 0x334c71, kind == 2 ? ink : white, 30)) {
      if (value == (kind == 1 ? 5 - step : step)) {
        sequence[i] = -1;
        beep(540 + step * 110);
        if (++step == 6) {
          action(10 + puzzle);
          puzzle = -1;
          return;
        }
      } else {
        beep(115);
        puzzle = -1;
        notify("SIGNAL LOST   /   TRY AGAIN");
        return;
      }
    }
  }
  if (button("CANCEL", c - 148, 539, 296, 54))
    puzzle = -1;
}
void hud() {
  float c = W * .5f;
  bool live = g.a[me].alive == 1, bad = me == g.bad;
  if (g.phase == End) {
    shade();
    panel(c - 445, 130, 890, 461, ink);
    txt(g.win == 1 ? "MENDERS WIN" : "RIPPER WINS", c, 180, 62, g.win == 1 ? mint : coral, true);
    txt(names[g.bad] + " WAS THE RIPPER", c, 282, 27, white, true);
    if (mode != Guest && button("PLAY AGAIN", c - 197, 380, 394, 66, mint, ink))
      start();
    if (button("MAIN MENU", c - 197, 472, 394, 61))
      home();
    return;
  }
  if (g.phase == Vote) {
    shade();
    panel(c - 465, 50, 930, 620, ink);
    txt("CREW VOTE     /     " + to_string(int(ceil(g.timer))) + "s", c, 79, 35, gold, true);
    txt(names[g.caller] + " REPORTED " + names[g.reported], c, 139, 23, white, true);
    string clue = "DISCUSS BEFORE VOTING";
    for (int i = g.players; i < 7; i++)
      if (g.a[i].alive == 1 && g.a[i].witness)
        clue = names[i] + " SAW " + names[g.bad] + " ATTACK";
    txt(clue, c, 181, 20, mint, true);
    int k = 0;
    for (int i = 0; i <= 7; i++) {
      int j = i == 7 ? -1 : i;
      if (i < 7 && g.a[i].alive != 1)
        continue;
      if (button((g.a[me].vote == j ? "[X]  " : "") + (i == 7 ? string("SKIP") : names[i]),
                 c - 395 + k % 2 * 405, 238 + k / 2 * 88, 385, 70, 0x243650, i == 7 ? white : colors[i]) &&
          live)
        action(j + 20);
      k++;
    }
    txt(live ? "TAP TO VOTE OR CHANGE YOUR CHOICE" : "SPECTATING", c, 607, 19, white, true);
    return;
  }
  if (g.phase == Bite) {
    rect(0, 0, W, 52, ink);
    rect(0, H - 52, W, 52, ink);
    if (me == g.food || me == g.bad)
      txt(me == g.food ? "CAUGHT!" : "CHOMP!", c, 654, 38, gold, true);
    return;
  }
  if (paused) {
    shade();
    if (button("RESUME", c - 190, 260, 380, 77, mint, ink))
      paused = false;
    if (button("LEAVE MATCH", c - 190, 367, 380, 70))
      home();
    return;
  }
  if (puzzle >= 0) {
    puzzleUI();
    return;
  }
  panel(27, 25, 377, 88, ink, .92f);
  txt(names[me] + "   /   " +
          (!live ? "SPECTATING"
           : bad ? "RIPPER"
                 : "MENDER"),
      49, 38, 23, live && bad ? coral : mint);
  for (int j = 0; j < 6; j++)
    panel(49 + j * 54, 82, 46, 9, g.done[j] ? mint : 0x526581);
  if (button("II", W - 90, 26, 63, 56))
    paused = true;
  if (!live)
    return;
  panel(c - 4, 356, 8, 8, white);
  int n = relay(me);
  if (n >= 0 && !bad) {
    P v = nodes[n] - g.a[me].p;
    float diff = atan2f(v.x, v.y) - yaw;
    string direction = cosf(diff) > .91 ? "AHEAD" : sinf(diff) < 0 ? "RIGHT" : "LEFT";
    panel(c - 142, 28, 284, 50, ink, .9f);
    txt(direction + "   /   " + to_string(int(glm::length(v))) + " M", c, 40, 23, gold, true);
  }
  panel(28, 130, 166, 142, ink, .8f);
  for (int z = 0; z < 11; z++)
    for (int x = 0; x < 13; x++)
      if (!wall(x, z))
        rect(40 + x * 11, 141 + 11 * z, 11, 11, 0x647f9a);
  for (int j = 0; j < 6; j++)
    rect(41 + nodes[j].x * 2.75, 142 + nodes[j].y * 2.75, 9, 9, g.done[j] ? mint : gold);
  P pos = P(45, 146) + g.a[me].p * 2.75f;
  panel(pos.x - 5, pos.y - 5, 10, 10, white);
  P dir = pos + P(sinf(yaw), cosf(yaw)) * 9.f;
  rect(dir.x - 2, dir.y - 2, 4, 4, white);
  int body = nearest(me, 0, 3.2f);
  string verb = body >= 0              ? "REPORT"
                : bad                  ? (g.kill > 0                  ? "BITE  " + to_string(int(ceil(g.kill))) + "s"
                                          : nearest(me, 1, 3.4f) >= 0 ? "EAT"
                                                                      : "GET CLOSER")
                : relay(me, 2.7f) >= 0 ? "REPAIR"
                                       : "FIND CORE";
  if (button((touch ? "" : "[E]  ") + verb, W - 269, 593, 236, 87, bad ? coral : mint, ink, 23))
    use();
  if (bad && button(string(touch ? "" : "[Q]  ") + "JAM" +
                        (g.jam > 0 ? "  " + to_string(int(ceil(g.jam))) + "s" : ""),
                    W - 269, 508, 236, 68))
    action(2);
  if (touch) {
    P p = leftID == -1 ? P(147, 558) : origin;
    panel(p.x - 81, p.y - 81, 162, 162, ink, .46f, 81);
    p += stick * 52.f;
    panel(p.x - 30, p.y - 30, 60, 60, white, .68f, 30);
  } else
    txt("WASD    /    MOVE       ESC    /    PAUSE", 38, 659, 16, white);
}

V forward(float a) { return {sinf(a), 0, cosf(a)}; }
void scene() {
  bool play = screen == Match;
  int id = play ? g.zone : -1;
  if (id != built) {
    built = id;
    buildLevel(id);
  }
  glEnable(GL_DEPTH_TEST);
  glDisable(GL_BLEND);
  glClearColor(.09, .17, .27, 1);
  glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
  V eye(0, 2.1, 6.6), aim(0, 1.52, 0), up = Y;
  if (play) {
    int focus = me;
    if (g.a[focus].alive != 1)
      for (int i = 0; i < 7; i++)
        if (g.a[i].alive == 1) {
          focus = i;
          break;
        }
    eye = at(g.a[focus].p, 1.46f);
    aim = eye + forward(yaw) * cosf(pitch) + Y * sinf(pitch);
    relayModels(t);
    float u = g.phase == Bite ? g.timer / 1.55f : 0;
    bool cinema = g.phase == Bite && (me == g.bad || me == g.food);
    V b = at(g.a[g.bad].p, 1.09f), f = forward(g.a[g.bad].yaw);
    V side = glm::cross(f, Y);
    if (cinema) {
      aim = b + f * .62f;
      eye = aim + side * 3.55f + f * 2.35f + Y * .77f;
      for (float s : {1.f, -1.f}) {
        V test = aim + side * 3.55f * s + f * 2.35f + Y * .77f;
        if (line(P(aim.x, aim.z), P(test.x, test.z))) {
          eye = test;
          break;
        }
      }
      if (!line(P(aim.x, aim.z), P(eye.x, eye.z)))
        eye = aim + Y * 4.25f + f * .98f;
    }
    for (int i = 0; i < 7; i++) {
      auto a = g.a[i];
      if ((cinema && i != g.food && i != g.bad) || a.alive < 0 || (!cinema && i == focus))
        continue;
      V p = at(a.p, 1.09f);
      float scale = 1, open = 0;
      if (a.alive == 0) {
        M m = T(at(a.p, .2f)) * R(t) * R(.32f, X);
        for (int j = 0; j < 20; j++)
          box(m * R(tau * j / 20) * T(Z * .61f), {.15, .16, .21}, colors[i]);
        box(m * T(Z * .7f), {.28, .21, .23}, gold);
        continue;
      }
      if (g.phase == Bite) {
        if (i == g.bad) {
          p += f * (.36f * sinf(pi * u));
          open = u;
        }
        if (i == g.food) {
          float eaten = ease((u - .38f) / .34f);
          p = glm::mix(p, b + f * .67f, eaten) + Y * (.3f * sinf(pi * eaten));
          scale = 1 - eaten;
          if (scale < .02f)
            continue;
        }
      }
      if (glm::distance(p, eye) > 34)
        continue;
      floorShadow({p.x, 0, p.z}, scale);
      zipper(T(p) * R(a.yaw) * glm::scale(M(1), V(scale)), i, t, open, glm::distance(p, eye) < 6 ? 32 : 16);
    }
  } else {
    float cycle = fmodf(t + 1, 8.f);
    showroom(t, cycle < 2 ? cycle * .5f : 0);
  }
  auto vp =
      glm::perspective(glm::radians(play ? 71.f : 44.f), W / H, .045f, 70.f) * glm::lookAt(eye, aim, up);
  view(vp, eye);
  level.draw();
  dyn.upload();
  dyn.draw();
  if (play && g.phase == Play && !paused && puzzle < 0 && !updateRequired) {
    for (int i = 0; i < 7; i++)
      if (i != me && g.a[i].alive == 1 && dist(me, i) < 11 && line(g.a[me].p, g.a[i].p)) {
        auto h = vp * glm::vec4(at(g.a[i].p, 2.48f), 1);
        if (h.w > .6f) {
          float x = (1 + h.x / h.w) * W * .5f, y = (1 - h.y / h.w) * H * .5f;
          panel(x - 57, y - 17, 114, 34, ink, .88f);
          txt(names[i], x, y - 11, 20, colors[i], true);
        }
      }
  }
  if (updateRequired) {
    shade();
    panel(W / 2 - 514, 215, 1028, 292, ink);
    txt("UPDATE TO LATEST VERSION TO CONTINUE", W / 2, 272, 36, white, true);
    if (button("GET UPDATE", W / 2 - 320, 385, 306, 70, mint, ink))
      SDL_OpenURL(releaseURL);
    if (button("QUIT", W / 2 + 14, 385, 306, 70))
      running = false;
  } else {
    if (play)
      hud();
    else
      menu();
    if (t < toastUntil && (!play || g.phase == Play) && puzzle < 0) {
      float w = width(notice, 20) + 58;
      panel((W - w) / 2, 550, w, 51, ink, .95f);
      txt(notice, W / 2, 565, 20, gold, true);
    }
  }
  glDisable(GL_DEPTH_TEST);
  glEnable(GL_BLEND);
  glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
  view(glm::ortho(0.f, W, H, 0.f, -1.f, 1.f), eye, true);
  ui.upload();
  ui.draw();
}
bool playing() { return !updateRequired && screen == Match && g.phase == Play && !paused && puzzle < 0; }
void look(float dx, float dy) {
  yaw = remainderf(yaw - dx, tau);
  pitch = clamp(pitch - dy, -1.15f, 1.15f);
}
void events(int w, int h) {
  tap = false;
  SDL_Event e;
  while (SDL_PollEvent(&e)) {
    if (e.type == SDL_QUIT)
      running = false;
    if (e.type == SDL_MOUSEMOTION && e.motion.which != SDL_TOUCH_MOUSEID) {
      mouseX = e.motion.x * W / w;
      mouseY = e.motion.y * H / h;
      if (locked && playing())
        look(e.motion.xrel * .003f, e.motion.yrel * .003f);
    }
    if (e.type == SDL_MOUSEBUTTONDOWN && e.button.which != SDL_TOUCH_MOUSEID) {
      if (locked && playing())
        use();
      else {
        tap = true;
        clickX = e.button.x * W / w;
        clickY = e.button.y * H / h;
      }
    }
    if (e.type == SDL_FINGERDOWN) {
      touch = true;
      auto &f = e.tfinger;
      P pos(f.x * W, f.y * H);
      if (playing() && pos.x < W * .47f) {
        leftID = f.fingerId;
        origin = pos;
      } else if (playing() && (pos.x < W - 275 || (pos.y > 110 && pos.y < 490))) {
        rightID = f.fingerId;
      } else {
        tap = true;
        clickX = pos.x;
        clickY = pos.y;
      }
    }
    if (e.type == SDL_FINGERMOTION) {
      auto &f = e.tfinger;
      if (f.fingerId == leftID) {
        stick = (P(f.x * W, f.y * H) - origin) / 72.f;
        stick /= max(1.f, glm::length(stick));
      }
      if (f.fingerId == rightID && playing())
        look(f.dx * 4.8f, f.dy * 3.f);
    }
    if (e.type == SDL_FINGERUP) {
      if (e.tfinger.fingerId == leftID) {
        leftID = -1;
        stick = P(0);
      }
      if (e.tfinger.fingerId == rightID)
        rightID = -1;
    }
    if (e.type == SDL_TEXTINPUT && screen == Join) {
      for (char ch : string(e.text.text))
        if (ip.size() < 15 && (ch == '.' || (ch >= '0' && ch <= '9')))
          ip += ch;
    }
    if (e.type == SDL_KEYDOWN && !e.key.repeat) {
      auto k = e.key.keysym.sym;
      if (k == SDLK_ESCAPE || k == SDLK_AC_BACK) {
        if (updateRequired || screen == Home)
          running = false;
        else if (screen != Match)
          home();
        else if (puzzle >= 0)
          puzzle = -1;
        else if (g.phase == Play)
          paused = !paused;
        else if (g.phase == End)
          home();
      }
      if (updateRequired)
        continue;
      if (k == SDLK_BACKSPACE && screen == Join && !ip.empty())
        ip.pop_back();
      if (playing() && k == SDLK_e)
        use();
      if (playing() && k == SDLK_q)
        action(2);
      if (k == SDLK_F11) {
        auto window = SDL_GetKeyboardFocus();
        if (window)
          SDL_SetWindowFullscreen(window, SDL_GetWindowFlags(window) & SDL_WINDOW_FULLSCREEN_DESKTOP
                                              ? 0
                                              : SDL_WINDOW_FULLSCREEN_DESKTOP);
      }
    }
  }
}
void run(float dt) {
  if (updateRequired)
    return;
  if (!network(dt)) {
    home();
    notify("HOST UNREACHABLE");
    return;
  }
  if (mode == Guest && g.phase == Play && (screen == Room || previous == End)) {
    enter();
    cmd[me].action = 0;
    cmd[me].seq = 0;
  }
  if (screen != Match)
    return;
  auto keys = SDL_GetKeyboardState(nullptr);
  P v(0);
  if (playing()) {
    P input =
        stick + P(keys[SDL_SCANCODE_D] - keys[SDL_SCANCODE_A], keys[SDL_SCANCODE_S] - keys[SDL_SCANCODE_W]);
    input /= max(1.f, glm::length(input));
    V a = forward(yaw);
    V velocity = glm::cross(a, Y) * input.x - a * input.y;
    v = P(velocity.x, velocity.z);
  }
  Cmd &c = cmd[me];
  c.x = v.x;
  c.z = v.y;
  c.yaw = yaw;
  if (mode != Guest && (!paused || mode == Host))
    tick(dt);
  if (g.phase != previous) {
    if (g.phase == Bite) {
      if (me == g.food || me == g.bad || dist(me, g.bad) < 8)
        beep(345, .42f, 1);
      paused = false;
    }
    if (previous == Bite && dist(me, g.bad) < 8)
      beep(105, .33f, .92f);
    if (previous == Vote && g.phase == Play)
      notify(g.expelled < 0 ? "NO ONE EXPELLED" : names[g.expelled] + " WAS EXPELLED");
    if (g.phase == Vote || g.phase == End)
      beep(480, .35f);
    previous = g.phase;
  }
  if (g.phase != Play || (puzzle >= 0 && g.done[puzzle])) {
    puzzle = -1;
    paused = false;
  }
}
#ifdef TESTING
void tests() {
  assert(parseVersion("v0.10.0") > parseVersion(version));
  assert(parseVersion("v0.2.0") == parseVersion(version));
  assert(parseVersion("v0.1.0") < parseVersion(version));
  assert(parseVersion("") < parseVersion(version));
  assert(parseVersion("v0.3.0-beta") < parseVersion(version));
  for (int z = 0; z < 2; z++) {
    reset(z, 2, 7);
    g.kill = 0;
    cmd[0].seq = 1;
    cmd[0].action = 1;
    tick(.01f);
    assert(g.phase == Bite);
    int j = g.food;
    for (int i = 0; i < 100; i++)
      tick(.016f);
    assert(g.a[j].alive == 0);
    report(1, j);
    for (int i = 0; i < 7; i++) {
      cmd[i].seq = 2;
      cmd[i].action = 20;
    }
    for (int i = 0; i < 600; i++)
      tick(.016f);
    assert(g.win == 1);
    reset(z, 1, 7);
    for (int i = 0; i < 6; i++) {
      g.a[0].p = nodes[i];
      cmd[0].seq++;
      cmd[0].action = 10 + i;
      tick(.01f);
    }
    assert(g.win == 1);
    for (int n = 0; n < 12; n++) {
      reset(z, n % 2 + 1, 1);
      for (int i = 0; i < 18000 && !g.win; i++)
        tick(.025f);
      if (!g.win) {
        fprintf(stderr, "stall zone %d phase %d fixed %d ripper %d\n", z, g.phase,
                int(count(g.done, g.done + 6, 1)), g.bad);
        for (auto a : g.a)
          fprintf(stderr, "%f %f %d\n", a.p.x, a.p.y, a.alive);
      }
      assert(g.win);
    }
  }
  puts("Checks passed");
}
#endif
int main(int argc, char **argv) {
#ifdef TESTING
  if (argc > 1 && string(argv[1]) == "test") {
    tests();
    return 0;
  }
  if (argc > 1 && (string(argv[1]) == "host" || string(argv[1]) == "guest")) {
    bool host = string(argv[1]) == "host";
    assert(connectLAN(host, "127.0.0.1"));
    for (int k = 0; k < 220; k++) {
      assert(network(.01f));
      if (host && g.players == 2 && g.phase == Lobby)
        reset(0, 2, 2);
      if (host)
        tick(.01f);
      else if (g.phase == Play)
        cmd[me].x = .6f;
      SDL_Delay(10);
    }
    assert(g.phase == Play && g.players == 2 && g.a[1].p.x > 22);
    puts("LAN OK");
    return 0;
  }
#endif
#ifdef _WIN32
  WSADATA ws;
  WSAStartup(MAKEWORD(2, 2), &ws);
#endif
  SDL_SetHint(SDL_HINT_ORIENTATIONS, "LandscapeLeft LandscapeRight");
  SDL_Init(SDL_INIT_VIDEO | SDL_INIT_AUDIO | SDL_INIT_EVENTS);
  SDL_AudioSpec desc{};
  desc.freq = 44100;
  desc.format = AUDIO_S16SYS;
  desc.channels = 1;
  desc.samples = 1024;
  sound = SDL_OpenAudioDevice(nullptr, 0, &desc, nullptr, 0);
  if (sound)
    SDL_PauseAudioDevice(sound, 0);
#ifdef __ANDROID__
  touch = true;
  SDL_GL_SetAttribute(SDL_GL_CONTEXT_PROFILE_MASK, SDL_GL_CONTEXT_PROFILE_ES);
#endif
  SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION, 2);
  SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION, 0);
  SDL_GL_SetAttribute(SDL_GL_DEPTH_SIZE, 24);
  SDL_Window *window = SDL_CreateWindow("RiftZip", SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED, 1280, 720,
                                        SDL_WINDOW_OPENGL | SDL_WINDOW_RESIZABLE);
  if (!window || !SDL_GL_CreateContext(window)) {
    SDL_Log("%s", SDL_GetError());
    return 1;
  }
  SDL_GL_SetSwapInterval(1);
  shaderInit();
  SDL_Thread *updater = SDL_CreateThread(checkUpdate, "release-check", nullptr);
  Uint64 last = SDL_GetPerformanceCounter();
  while (running) {
    int w, h, dw, dh;
    SDL_GetWindowSize(window, &w, &h);
    SDL_GL_GetDrawableSize(window, &dw, &dh);
    if (h <= 0 || dh <= 0 || w <= 0 || dw <= 0) {
      SDL_Delay(30);
      SDL_PumpEvents();
      continue;
    }
    W = max(1080.f, H * dw / dh);
    glViewport(0, 0, dw, dh);
    Uint64 now = SDL_GetPerformanceCounter();
    float dt = min(.065f, float(now - last) / SDL_GetPerformanceFrequency());
    last = now;
    t += dt;
    bool lock = playing() && !touch;
    if (lock != locked) {
      SDL_SetRelativeMouseMode(lock ? SDL_TRUE : SDL_FALSE);
      locked = lock;
    }
    events(w, h);
    run(dt);
#ifdef TESTING
    if (argc > 1) {
      string shot = argv[1];
      t = 6;
      if (shot == "bite")
        t = .06f;
      if (shot == "update")
        updateRequired = true;
      if (shot == "match" || shot == "eat" || shot == "garden") {
        role = 2;
        zone = shot == "garden";
        start();
        if (shot == "eat") {
          attack(1);
          g.timer = .82f;
        }
      }
    }
#endif
    scene();
#ifdef TESTING
    if (argc > 1) {
      vector<unsigned char> data(dw * dh * 4);
      glReadPixels(0, 0, dw, dh, GL_RGBA, GL_UNSIGNED_BYTE, data.data());
      ofstream file(string("/tmp/") + argv[1] + ".rgba", ios::binary);
      file.write((char *)data.data(), data.size());
      break;
    }
#endif
    SDL_GL_SwapWindow(window);
  }
  if (updater)
    SDL_WaitThread(updater, nullptr);
  SDL_Quit();
  return 0;
}
