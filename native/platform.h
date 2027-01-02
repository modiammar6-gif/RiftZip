#pragma once
#ifdef __ANDROID__
#include <jni.h>
#endif
#ifdef _WIN32
#define NOMINMAX
#include <winsock2.h>
#include <ws2tcpip.h>
#include <windows.h>
#include <winhttp.h>
#else
#include <netdb.h>
#include <arpa/inet.h>
#include <unistd.h>
#include <fcntl.h>
using SOCKET = int;
#define INVALID_SOCKET (-1)
#define closesocket close
#endif
#include "game.h"
#include <atomic>
#include <thread>
#include <array>
#include <cstdint>
#include <cstdio>
const char *releaseURL = "https://github.com/modiammar6-gif/RiftZip/releases/latest";
const char *version = "v0.2.0";
atomic<bool> updateRequired(false);
array<int, 3> parseVersion(string s) {
  array<int, 3> nums{};
  size_t pos = s.size() && s[0] == 'v' ? 1 : 0;
  for (int k = 0; k < 3; k++) {
    size_t start = pos;
    while (pos < s.size() && s[pos] >= '0' && s[pos] <= '9') {
      if (pos - start >= 7)
        return {};
      nums[k] = nums[k] * 10 + s[pos++] - '0';
    }
    if (pos == start || (k != 2 && (pos >= s.size() || s[pos++] != '.')))
      return {};
  }
  return pos == s.size() ? nums : array<int, 3>{};
}
string fetchTag() {
#ifdef _WIN32
  HINTERNET session = WinHttpOpen(L"RiftZip/0.2", WINHTTP_ACCESS_TYPE_DEFAULT_PROXY, nullptr, nullptr, 0);
  if (!session)
    return "";
  WinHttpSetTimeouts(session, 3500, 3500, 3500, 3500);
  HINTERNET conn = WinHttpConnect(session, L"api.github.com", 443, 0);
  HINTERNET req = conn ? WinHttpOpenRequest(conn, L"GET", L"/repos/modiammar6-gif/RiftZip/releases/latest",
                                            nullptr, nullptr, nullptr, WINHTTP_FLAG_SECURE)
                       : nullptr;
  string body;
  if (req && WinHttpSendRequest(req, nullptr, 0, nullptr, 0, 0, 0) && WinHttpReceiveResponse(req, nullptr)) {
    char b[4096];
    DWORD used;
    while (body.size() < 65536 && WinHttpReadData(req, b, sizeof(b), &used) && used)
      body.append(b, used);
  }
  if (req)
    WinHttpCloseHandle(req);
  if (conn)
    WinHttpCloseHandle(conn);
  WinHttpCloseHandle(session);
  auto idx = body.find("\"tag_name\"");
  if (idx != string::npos) {
    auto a = body.find('"', idx + 10);
    if (a != string::npos)
      return body.substr(a + 1, body.find('"', a + 1) - a - 1);
  }
#elif defined(__ANDROID__)
  JNIEnv *env = (JNIEnv *)SDL_AndroidGetJNIEnv();
  jobject obj = (jobject)SDL_AndroidGetActivity();
  if (env && obj) {
    jclass cls = env->GetObjectClass(obj);
    jmethodID method = env->GetStaticMethodID(cls, "latestRift", "()Ljava/lang/String;");
    if (method) {
      jstring tag = (jstring)env->CallStaticObjectMethod(cls, method);
      if (tag) {
        const char *s = env->GetStringUTFChars(tag, nullptr);
        string result = s;
        env->ReleaseStringUTFChars(tag, s);
        return result;
      }
    }
    if (env->ExceptionCheck())
      env->ExceptionClear();
  }
#endif
  return "";
}
int checkUpdate(void *) {
  if (parseVersion(fetchTag()) > parseVersion(version))
    updateRequired = true;
  return 0;
}
enum Mode { Solo, Host, Guest };
Mode mode = Solo;
SOCKET sock = INVALID_SOCKET;
sockaddr_in addr[7]{};
float lastHeard[7]{}, netTime = 0, nextSend = 0;
string connection;
const int magic = 0x5a495032;
struct Packet {
  int key, id, frame;
  Cmd input;
  Game game;
};
static_assert(sizeof(Packet) < 1200);
int frameNum = 0;
void netClose() {
  if (sock != INVALID_SOCKET)
    closesocket(sock);
  sock = INVALID_SOCKET;
  mode = Solo;
  me = 0;
  connection.clear();
  frameNum = 0;
  nextSend = 0;
}
bool connectLAN(bool host, string ip) {
  netClose();
  sock = socket(AF_INET, SOCK_DGRAM, IPPROTO_UDP);
  if (sock == INVALID_SOCKET)
    return false;
#ifdef _WIN32
  u_long flag = 1;
  ioctlsocket(sock, FIONBIO, &flag);
#else
  fcntl(sock, F_SETFL, O_NONBLOCK);
#endif
  addr[0] = {};
  addr[0].sin_family = AF_INET;
  addr[0].sin_port = htons(34210);
  if (host) {
    if (::bind(sock, (sockaddr *)&addr[0], sizeof(sockaddr_in)) != 0) {
      netClose();
      return false;
    }
    mode = Host;
    g = Game{};
    g.players = 1;
    connection = "HOST   /   UDP 34210";
    char name[256] = {};
    if (!gethostname(name, sizeof(name))) {
      addrinfo *res = nullptr;
      if (!getaddrinfo(name, nullptr, nullptr, &res)) {
        for (auto *it = res; it; it = it->ai_next)
          if (it->ai_family == AF_INET) {
            string s = inet_ntoa(((sockaddr_in *)it->ai_addr)->sin_addr);
            if (s.rfind("127.", 0) != 0)
              connection = "HOST   /   " + s;
          }
        freeaddrinfo(res);
      }
    }
  } else {
    if (inet_pton(AF_INET, ip.c_str(), &addr[0].sin_addr) != 1) {
      netClose();
      return false;
    }
    mode = Guest;
    g = Game{};
    lastHeard[0] = netTime;
    connection = "CONNECTING";
  }
  return true;
}
bool same(sockaddr_in a, sockaddr_in b) {
  return a.sin_addr.s_addr == b.sin_addr.s_addr && a.sin_port == b.sin_port;
}
bool acceptable(Game &s) {
  if (s.zone < 0 || s.zone > 1 || s.phase < 0 || s.phase > End || s.players < 1 || s.players > 7 ||
      s.bad < 0 || s.bad >= 7)
    return false;
  if (s.phase == Bite && (s.food < 0 || s.food >= 7))
    return false;
  if (s.phase == Vote && (s.caller < 0 || s.caller >= 7 || s.reported < 0 || s.reported >= 7))
    return false;
  for (auto a : s.a)
    if (!isfinite(a.p.x) || !isfinite(a.p.y) || !isfinite(a.yaw) || a.vote > 6 || a.vote < -2)
      return false;
  return true;
}
bool network(float dt) {
  if (mode == Solo)
    return true;
  netTime += dt;
  for (int count = 0; count < 64; count++) {
    sockaddr_in src{};
#ifdef _WIN32
    int len = sizeof(src);
#else
    socklen_t len = sizeof(src);
#endif
    Packet msg{};
    int n = recvfrom(sock, (char *)&msg, sizeof(msg), 0, (sockaddr *)&src, &len);
    if (n < 0)
      break;
    if (n != sizeof(msg) || msg.key != magic)
      continue;
    if (mode == Guest) {
      if (!same(src, addr[0]) || !acceptable(msg.game) || msg.frame <= frameNum || msg.id <= 0 ||
          msg.id >= msg.game.players)
        continue;
      frameNum = msg.frame;
      g = msg.game;
      me = msg.id;
      lastHeard[0] = netTime;
      connection = "CONNECTED   /   WAITING FOR HOST";
    } else {
      int i = 1;
      while (i < g.players && !same(src, addr[i]))
        i++;
      if (i == g.players) {
        if (i >= 7 || g.phase != Lobby)
          continue;
        addr[i] = src;
        g.players++;
      }
      auto &c = msg.input;
      if (fabs(c.x) <= 1.01f && fabs(c.z) <= 1.01f && fabs(c.yaw) < 100000 && c.action >= 0 &&
          c.action <= 26) {
        cmd[i] = c;
        lastHeard[i] = netTime;
      }
    }
  }
  if (mode == Guest && netTime - lastHeard[0] > 8)
    return false;
  if (mode == Host && g.phase == Lobby)
    for (int i = g.players - 1; i >= 1; i--)
      if (netTime - lastHeard[i] > 5) {
        --g.players;
        addr[i] = addr[g.players];
        lastHeard[i] = lastHeard[g.players];
      }
  if (netTime >= nextSend) {
    nextSend = netTime + .033f;
    if (mode == Host)
      frameNum++;
    for (int i = mode == Host ? 1 : 0; i < (mode == Host ? g.players : 1); i++) {
      if (mode == Host && netTime - lastHeard[i] > 3)
        cmd[i].x = cmd[i].z = 0;
      Packet p{magic, i, frameNum, cmd[me], g};
      sendto(sock, (char *)&p, sizeof(p), 0, (sockaddr *)&addr[i], sizeof(addr[i]));
    }
  }
  return true;
}
