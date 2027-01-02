#pragma once
#include <SDL.h>
#ifdef __ANDROID__
#include <GLES2/gl2.h>
#else
#define GL_GLEXT_PROTOTYPES
#include <SDL_opengl.h>
#endif
#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/type_ptr.hpp>
#include <vector>
#include <algorithm>
#include <string>
#include <cmath>
#include <cstdio>
#include "font.inc"
using namespace std;
using V = glm::vec3;
using P = glm::vec2;
using M = glm::mat4;
const float pi = 3.14159265f, tau = 2 * pi;
const V X(1, 0, 0), Y(0, 1, 0), Z(0, 0, 1);
V rgb(int c) { return V(c >> 16, c >> 8 & 255, c & 255) / 255.f; }
M T(V p) { return glm::translate(M(1), p); }
M R(float angle, V axis = Y) { return glm::rotate(M(1), angle, axis); }
#ifdef _WIN32
// Load modern entry points from the active desktop context.
#define GLFUNCS(F)                                                                                           \
  F(CreateShader)                                                                                            \
  F(ShaderSource) F(CompileShader) F(GetShaderiv) F(GetShaderInfoLog) F(CreateProgram) F(AttachShader)       \
      F(BindAttribLocation) F(LinkProgram) F(UseProgram) F(GetUniformLocation) F(UniformMatrix4fv)           \
          F(Uniform3fv) F(Uniform1i) F(EnableVertexAttribArray) F(VertexAttribPointer) F(GenBuffers)         \
              F(BindBuffer) F(BufferData)
#define DECLARE(n) static decltype(&gl##n) n;
namespace ext {
GLFUNCS(DECLARE)
}
#define glCreateShader ext::CreateShader
#define glShaderSource ext::ShaderSource
#define glCompileShader ext::CompileShader
#define glGetShaderiv ext::GetShaderiv
#define glGetShaderInfoLog ext::GetShaderInfoLog
#define glCreateProgram ext::CreateProgram
#define glAttachShader ext::AttachShader
#define glBindAttribLocation ext::BindAttribLocation
#define glLinkProgram ext::LinkProgram
#define glUseProgram ext::UseProgram
#define glGetUniformLocation ext::GetUniformLocation
#define glUniformMatrix4fv ext::UniformMatrix4fv
#define glUniform3fv ext::Uniform3fv
#define glUniform1i ext::Uniform1i
#define glEnableVertexAttribArray ext::EnableVertexAttribArray
#define glVertexAttribPointer ext::VertexAttribPointer
#define glGenBuffers ext::GenBuffers
#define glBindBuffer ext::BindBuffer
#define glBufferData ext::BufferData
#else
#define GLFUNCS(F)
#endif
struct Vertex {
  V pos, normal, color;
  P uv;
};
struct Mesh {
  vector<Vertex> verts;
  GLuint id = 0;
  int count = 0;
  void tri(Vertex a, Vertex b, Vertex c) {
    verts.push_back(a);
    verts.push_back(b);
    verts.push_back(c);
  }
  void quad(Vertex a, Vertex b, Vertex c, Vertex d) {
    tri(a, b, c);
    tri(a, c, d);
  }
  void upload(bool fixed = false) {
    if (!id)
      glGenBuffers(1, &id);
    glBindBuffer(GL_ARRAY_BUFFER, id);
    count = int(verts.size());
    glBufferData(GL_ARRAY_BUFFER, count * sizeof(Vertex), verts.data(),
                 fixed ? GL_STATIC_DRAW : GL_STREAM_DRAW);
    verts.clear();
  }
  void draw() {
    glBindBuffer(GL_ARRAY_BUFFER, id);
    int offset = 0;
    for (int i = 0; i < 4; i++) {
      glEnableVertexAttribArray(i);
      glVertexAttribPointer(i, i == 3 ? 2 : 3, GL_FLOAT, GL_FALSE, sizeof(Vertex), (void *)(uintptr_t)offset);
      offset += 12;
    }
    glDrawArrays(GL_TRIANGLES, 0, count);
  }
};
Mesh level, dyn, ui;
Mesh *out = &dyn;
GLuint prog;
void shaderInit() {
#ifdef _WIN32
#define LOAD(n) ext::n = (decltype(ext::n))SDL_GL_GetProcAddress("gl" #n);
  GLFUNCS(LOAD)
#endif
  prog = glCreateProgram();
  auto compile = [](GLenum type, const char *src) {
    GLuint s = glCreateShader(type);
    glShaderSource(s, 1, &src, nullptr);
    glCompileShader(s);
    GLint success;
    glGetShaderiv(s, GL_COMPILE_STATUS, &success);
    if (!success) {
      char err[2048];
      glGetShaderInfoLog(s, 2048, nullptr, err);
      SDL_Log("%s", err);
      exit(1);
    }
    glAttachShader(prog, s);
  };
  compile(GL_VERTEX_SHADER, R"(
attribute vec3 p,n,c;
attribute vec2 uv;
uniform mat4 vp;
varying vec3 w,N,C;
varying vec2 U;
void main(){w=p;N=n;C=c;U=uv;gl_Position=vp*vec4(p,1.);}
)");
  compile(GL_FRAGMENT_SHADER, R"(
#ifdef GL_ES
precision highp float;
#endif
varying vec3 w,N,C;
varying vec2 U;
uniform vec3 eye;
uniform bool hud;
uniform sampler2D letters;
void main(){
 if(hud){gl_FragColor=vec4(C,texture2D(letters,U).a*N.x);return;}
 vec3 n=normalize(N),v=normalize(eye-w);
 vec3 l=normalize(vec3(-.6,.88,.52));
 float lam=max(0.,dot(n,l));
 float fres=pow(1.-clamp(dot(n,v),0.,1.),3.);
 float shiny=pow(max(0.,dot(normalize(v+l),n)),mix(22.,110.,U.y));
 vec3 base=C*(vec3(.46,.52,.65)+vec3(.63,.59,.52)*lam+.12*n.y);
 base+=vec3(.98,.95,.89)*shiny*(.16+.63*U.y);
 base+=vec3(.19,.62,.86)*fres*(.22+.58*max(0.,n.y+.4));
 base+=vec3(.27,.12,.08)*max(0.,-n.y);
 // Overhead pools of light, reflected strips and contact darkening on floor tiles.
 if(w.y<.012 && n.y>.94){
  vec2 tile=mod(w.xz+2.,4.)-2.;
  float halo=exp(-dot(tile,tile)*.71);
  vec2 reflected=w.xz+(-v.xz)*5./max(.15,v.y);
  vec2 band=abs(mod(reflected+2.,4.)-2.);
  float strip=(1.-smoothstep(.07,.53,band.y))*(1.-smoothstep(.8,1.66,band.x));
  base*=.84+.23*halo;
  base+=vec3(.54,.84,1.)*strip*(.08+.17*fres);
 }
 base*=.74+.26*smoothstep(0.,.9,w.y);
 base=mix(base,C,clamp(U.x,0.,1.));
 gl_FragColor=vec4(mix(base,vec3(.18,.32,.46),smoothstep(8.,36.,length(eye-w))*.82),1.);
})");
  int i = 0;
  for (auto a : {"p", "n", "c", "uv"})
    glBindAttribLocation(prog, i++, a);
  glLinkProgram(prog);
  glUseProgram(prog);
  GLuint tex;
  glGenTextures(1, &tex);
  glBindTexture(GL_TEXTURE_2D, tex);
  glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
  glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
  glTexImage2D(GL_TEXTURE_2D, 0, GL_ALPHA, 768, 288, 0, GL_ALPHA, GL_UNSIGNED_BYTE, atlas);
}
void view(M vp, V eye, bool hud = false) {
  glUniformMatrix4fv(glGetUniformLocation(prog, "vp"), 1, GL_FALSE, glm::value_ptr(vp));
  glUniform3fv(glGetUniformLocation(prog, "eye"), 1, glm::value_ptr(eye));
  glUniform1i(glGetUniformLocation(prog, "hud"), hud);
}
void box(M m, V d, int color, float glow = 0, float polish = 0) {
  V c = rgb(color);
  for (int j = 0; j < 3; j++)
    for (float s : {-1.f, 1.f}) {
      V n = glm::mat3(1)[j], u = glm::mat3(1)[(j + 1) % 3], v = glm::mat3(1)[(j + 2) % 3];
      auto point = [&](float a, float b) {
        return Vertex{
            V(m * glm::vec4(d * (s * n + a * u + b * v) * .5f, 1)), glm::mat3(m) * n * s, c, {glow, polish}};
      };
      out->quad(point(-1, -1), point(1, -1), point(1, 1), point(-1, 1));
    }
}
void ball(M m, V r, int color, int steps = 12, float polish = .35f, float lo = -1.570796f,
          float hi = 1.570796f, float glow = 0) {
  V c = rgb(color);
  int rows = steps / 2;
  vector<Vertex> ring(steps + 1);
  for (int j = 0; j <= rows; j++) {
    float b = lo + (hi - lo) * j / rows;
    Vertex prev{}, old{};
    for (int i = 0; i <= steps; i++) {
      float a = tau * i / steps;
      V n(sinf(a) * cosf(b), sinf(b), cosf(a) * cosf(b));
      Vertex cur{V(m * glm::vec4(n * r, 1)), glm::mat3(m) * glm::normalize(n / r), c, {glow, polish}};
      if (i && j)
        out->quad(old, ring[i], cur, prev);
      old = ring[i];
      ring[i] = cur;
      prev = cur;
    }
  }
}
float W = 1280, H = 720;
const int ink = 0x101b31, mint = 0x5fffd1, white = 0xf5faff, coral = 0xff5366, gold = 0xffbd41;
P solid(767.5f / 768, 287.5f / 288);
void rect(float x, float y, float w, float h, int c, float opacity = 1, P a = solid, P b = solid) {
  auto q = [&](float u, float v) {
    return Vertex{{x + u * w, y + v * h, 0}, {opacity, 0, 0}, rgb(c), a + P(u, v) * (b - a)};
  };
  ui.quad(q(0, 0), q(1, 0), q(1, 1), q(0, 1));
}
void panel(float x, float y, float w, float h, int c, float alpha = 1, float radius = 14) {
  float r = min(radius, h / 2);
  rect(x + r, y, w - 2 * r, h, c, alpha);
  for (float side : {0.f, 1.f}) {
    float cx = x + r + (w - 2 * r) * side;
    rect(cx - r * (1 - side), y + r, r, h - 2 * r, c, alpha);
    for (float d : {0.f, 1.f}) {
      float cy = y + r + (h - 2 * r) * d;
      auto pt = [&](float a, float k) {
        return Vertex{{cx + k * cosf(a) * (2 * side - 1), cy + k * sinf(a) * (2 * d - 1), 0},
                      {alpha, 0, 0},
                      rgb(c),
                      solid};
      };
      for (int i = 0; i < 8; i++)
        ui.tri(pt(0, 0), pt(pi * i / 16, r), pt(pi * (i + 1) / 16, r));
    }
  }
}
float width(string s, float size) {
  float w = 0;
  for (unsigned char a : s)
    if (a >= 32 && a < 128)
      w += ::advance[a - 32] * size / 48;
  return w;
}
void txt(string s, float x, float y, float size, int c = white, bool center = false) {
  if (center)
    x -= width(s, size) / 2;
  for (unsigned char a : s)
    if (a >= 32 && a < 128) {
      int i = a - 32;
      P uv(i % 16 / 16.f, i / 16 / 6.f);
      rect(x, y, size, size, c, 1, uv + P(.5f / 768, .5f / 288), uv + P(47.5f / 768, 47.5f / 288));
      x += ::advance[i] * size / 48;
    }
}
