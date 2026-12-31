// Motor de imagem do Fio em C++: desenha cada quadro pixel a pixel (formas com borda suave, sombra, luz,
// textura, grão) e grava em PPM. O FFmpeg põe os textos (drawtext) e gera o JPEG ou o vídeo.
#pragma once
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <fstream>
#include <functional>
#include <string>
#include <vector>

namespace fio {

constexpr int W = 1080, H = 1920;

inline float clamp01(float v) { return v < 0 ? 0 : (v > 1 ? 1 : v); }
inline float clampf(float v, float a, float b) { return v < a ? a : (v > b ? b : v); }
inline int clampi(int v, int a, int b) { return v < a ? a : (v > b ? b : v); }
inline float mixf(float a, float b, float t) { return a + (b - a) * t; }
inline float suave(float e0, float e1, float x) { float t = clamp01((x - e0) / (e1 - e0)); return t * t * (3 - 2 * t); }

// ---------- vetores e cores ----------
struct V2 { float x = 0, y = 0; V2() = default; V2(float a, float b) : x(a), y(b) {} };
inline V2 operator+(V2 a, V2 b) { return {a.x + b.x, a.y + b.y}; }
inline V2 operator-(V2 a, V2 b) { return {a.x - b.x, a.y - b.y}; }
inline V2 operator*(V2 a, float s) { return {a.x * s, a.y * s}; }
inline V2 operator/(V2 a, float s) { return {a.x / s, a.y / s}; }
inline float dot(V2 a, V2 b) { return a.x * b.x + a.y * b.y; }
inline float len(V2 a) { return std::sqrt(dot(a, a)); }
inline V2 girar(V2 p, float a) { float c = std::cos(a), s = std::sin(a); return {c * p.x - s * p.y, s * p.x + c * p.y}; }

struct C3 { float r = 0, g = 0, b = 0; C3() = default; C3(float a, float b_, float c) : r(a), g(b_), b(c) {} explicit C3(float v) : r(v), g(v), b(v) {} };
inline C3 operator+(C3 a, C3 b) { return {a.r + b.r, a.g + b.g, a.b + b.b}; }
inline C3 operator-(C3 a, C3 b) { return {a.r - b.r, a.g - b.g, a.b - b.b}; }
inline C3 operator*(C3 a, C3 b) { return {a.r * b.r, a.g * b.g, a.b * b.b}; }
inline C3 operator*(C3 a, float s) { return {a.r * s, a.g * s, a.b * s}; }
inline C3 operator/(C3 a, float s) { return {a.r / s, a.g / s, a.b / s}; }
inline C3 mix(C3 a, C3 b, float t) { return a + (b - a) * t; }
inline float lum(C3 c) { return 0.2126f * c.r + 0.7152f * c.g + 0.0722f * c.b; }

inline float s2l(float c) { return c <= 0.04045f ? c / 12.92f : std::pow((c + 0.055f) / 1.055f, 2.4f); }
inline float l2s(float c) { c = clamp01(c); return c <= 0.0031308f ? c * 12.92f : 1.055f * std::pow(c, 1 / 2.4f) - 0.055f; }
// Cor em hexadecimal (sRGB) para luz linear: o motor calcula tudo em luz linear e só volta para sRGB ao gravar.
inline C3 hex(uint32_t h) { return {s2l(((h >> 16) & 255) / 255.f), s2l(((h >> 8) & 255) / 255.f), s2l((h & 255) / 255.f)}; }

// Paleta do Fio
namespace cor {
const uint32_t TINTA = 0x1a1511, PRETO = 0x2a211b, CREME = 0xf3ece4, FUNDO = 0xefe3d4, OURO = 0xe8b04a,
               OURO_CLARO = 0xf6d78e, COURO = 0x8e2f25, COURO_CLARO = 0xb04a3c, TERRACOTA = 0xc4553c, MADEIRA = 0x5a3024,
               MARROM = 0x4a3426, VERDE = 0x3d7a4c, ACO = 0xd9dde0;
}

// ---------- ruído ----------
inline uint32_t embaralha(uint32_t h) { h ^= h >> 16; h *= 0x7feb352dU; h ^= h >> 15; h *= 0x846ca68bU; h ^= h >> 16; return h; }
inline float hash(int x, int y, int s = 0) {
  return (embaralha((uint32_t)x * 0x9E3779B1u ^ embaralha((uint32_t)y + 0x632BE5ABu * (uint32_t)(s + 1))) & 0xffffff) / 16777216.f;
}
inline float ruido(float x, float y, int s = 0) {
  int xi = (int)std::floor(x), yi = (int)std::floor(y);
  float fx = x - xi, fy = y - yi, u = fx * fx * (3 - 2 * fx), v = fy * fy * (3 - 2 * fy);
  float a = hash(xi, yi, s), b = hash(xi + 1, yi, s), c = hash(xi, yi + 1, s), d = hash(xi + 1, yi + 1, s);
  return mixf(mixf(a, b, u), mixf(c, d, u), v);
}
inline float fbm(float x, float y, int oit = 4, int s = 0) {
  float v = 0, a = 0.5f, f = 1, soma = 0;
  for (int i = 0; i < oit; i++) { v += a * ruido(x * f, y * f, s + i * 17); soma += a; a *= 0.5f; f *= 2.03f; }
  return v / soma;
}

// ---------- formas (distância com sinal, em pixels) ----------
struct Forma { std::function<float(V2)> d; float x0, y0, x1, y1; };

inline Forma circulo(V2 c, float r) { return {[=](V2 p) { return len(p - c) - r; }, c.x - r, c.y - r, c.x + r, c.y + r}; }
inline Forma anel(V2 c, float r, float esp) { return {[=](V2 p) { return std::fabs(len(p - c) - r) - esp / 2; }, c.x - r - esp, c.y - r - esp, c.x + r + esp, c.y + r + esp}; }
inline Forma caixa(V2 c, V2 m, float raio = 0, float ang = 0) {
  float ex = m.x, ey = m.y;
  if (ang != 0) ex = ey = len(m);
  return {[=](V2 p) {
            V2 q = girar(p - c, -ang);
            q = {std::fabs(q.x) - m.x + raio, std::fabs(q.y) - m.y + raio};
            V2 qq{std::max(q.x, 0.f), std::max(q.y, 0.f)};
            return len(qq) + std::min(std::max(q.x, q.y), 0.f) - raio;
          },
          c.x - ex, c.y - ey, c.x + ex, c.y + ey};
}
// Caixa por cantos (x0,y0)-(x1,y1)
inline Forma ret(float x0, float y0, float x1, float y1, float raio = 0) { return caixa({(x0 + x1) / 2, (y0 + y1) / 2}, {(x1 - x0) / 2, (y1 - y0) / 2}, raio); }
inline Forma traco(V2 a, V2 b, float r) {
  return {[=](V2 p) {
            V2 pa = p - a, ba = b - a;
            float h = clamp01(dot(pa, ba) / dot(ba, ba));
            return len(pa - ba * h) - r;
          },
          std::min(a.x, b.x) - r, std::min(a.y, b.y) - r, std::max(a.x, b.x) + r, std::max(a.y, b.y) + r};
}
inline Forma elipse(V2 c, float a, float b, float ang = 0) {
  float e = std::max(a, b);
  return {[=](V2 p) {
            V2 q = girar(p - c, -ang);
            float k0 = len(V2(q.x / a, q.y / b)), k1 = len(V2(q.x / (a * a), q.y / (b * b)));
            if (k1 < 1e-6f) return -std::min(a, b);
            return k0 * (k0 - 1) / k1;
          },
          c.x - e, c.y - e, c.x + e, c.y + e};
}
inline Forma poligono(std::vector<V2> v) {
  float x0 = 1e9, y0 = 1e9, x1 = -1e9, y1 = -1e9;
  for (auto& q : v) { x0 = std::min(x0, q.x); y0 = std::min(y0, q.y); x1 = std::max(x1, q.x); y1 = std::max(y1, q.y); }
  return {[v](V2 p) {
            size_t n = v.size();
            float d = dot(p - v[0], p - v[0]), s = 1;
            for (size_t i = 0, j = n - 1; i < n; j = i, i++) {
              V2 e = v[j] - v[i], w = p - v[i];
              V2 b = w - e * clamp01(dot(w, e) / dot(e, e));
              d = std::min(d, dot(b, b));
              bool c1 = p.y >= v[i].y, c2 = p.y < v[j].y, c3 = e.x * w.y > e.y * w.x;
              if ((c1 && c2 && c3) || (!c1 && !c2 && !c3)) s = -s;
            }
            return s * std::sqrt(d);
          },
          x0, y0, x1, y1};
}
inline Forma uniao(Forma a, Forma b) {
  return {[=](V2 p) { return std::min(a.d(p), b.d(p)); }, std::min(a.x0, b.x0), std::min(a.y0, b.y0), std::max(a.x1, b.x1), std::max(a.y1, b.y1)};
}
inline Forma menos(Forma a, Forma b) { return {[=](V2 p) { return std::max(a.d(p), -b.d(p)); }, a.x0, a.y0, a.x1, a.y1}; }
inline Forma corteDe(Forma a, Forma b) { return {[=](V2 p) { return std::max(a.d(p), b.d(p)); }, a.x0, a.y0, a.x1, a.y1}; }
// Borda irregular, como papel cortado à mão
inline Forma rugoso(Forma f, float amp, float escala, int s) {
  return {[=](V2 p) { return f.d(p) + (fbm(p.x * escala, p.y * escala, 3, s) - 0.5f) * 2 * amp; }, f.x0 - amp, f.y0 - amp, f.x1 + amp, f.y1 + amp};
}

// ---------- desfoque (3 passadas de caixa ~ gaussiano) ----------
inline void passaH(const float* s, float* d, int w, int h, int r) {
  float inv = 1.f / (2 * r + 1);
#pragma omp parallel for schedule(static)
  for (int y = 0; y < h; y++) {
    const float* l = s + (size_t)y * w; float* o = d + (size_t)y * w;
    float acc = 0;
    for (int k = -r; k <= r; k++) acc += l[clampi(k, 0, w - 1)];
    for (int x = 0; x < w; x++) { o[x] = acc * inv; acc += l[clampi(x + r + 1, 0, w - 1)] - l[clampi(x - r, 0, w - 1)]; }
  }
}
inline void passaV(const float* s, float* d, int w, int h, int r) {
  float inv = 1.f / (2 * r + 1);
#pragma omp parallel for schedule(static)
  for (int x = 0; x < w; x++) {
    float acc = 0;
    for (int k = -r; k <= r; k++) acc += s[(size_t)clampi(k, 0, h - 1) * w + x];
    for (int y = 0; y < h; y++) {
      d[(size_t)y * w + x] = acc * inv;
      acc += s[(size_t)clampi(y + r + 1, 0, h - 1) * w + x] - s[(size_t)clampi(y - r, 0, h - 1) * w + x];
    }
  }
}
inline void borrar(std::vector<float>& v, int w, int h, float sigma) {
  if (sigma < 0.5f) return;
  const int n = 3;
  float wi = std::sqrt(12 * sigma * sigma / n + 1);
  int wl = (int)std::floor(wi); if (wl % 2 == 0) wl--; int wu = wl + 2;
  int m = (int)std::round((12 * sigma * sigma - n * wl * wl - 4 * n * wl - 3 * n) / (-4.f * wl - 4));
  std::vector<float> t(v.size());
  for (int i = 0; i < n; i++) { int r = ((i < m ? wl : wu) - 1) / 2; passaH(v.data(), t.data(), w, h, r); passaV(t.data(), v.data(), w, h, r); }
}

// ---------- máscara (quanto de cada pixel uma forma cobre, 0..1) ----------
struct Mascara {
  int w, h; std::vector<float> a;
  explicit Mascara(int w_ = W, int h_ = H) : w(w_), h(h_), a((size_t)w_ * h_, 0.f) {}
  template <class F> void varre(const Forma& f, F op) {
    int x0 = clampi((int)std::floor(f.x0 - 2), 0, w), x1 = clampi((int)std::ceil(f.x1 + 2), 0, w);
    int y0 = clampi((int)std::floor(f.y0 - 2), 0, h), y1 = clampi((int)std::ceil(f.y1 + 2), 0, h);
#pragma omp parallel for schedule(dynamic, 16)
    for (int y = y0; y < y1; y++)
      for (int x = x0; x < x1; x++) op(a[(size_t)y * w + x], clamp01(0.5f - f.d({x + 0.5f, y + 0.5f})));
  }
  Mascara& soma(const Forma& f, float op = 1) { varre(f, [op](float& v, float c) { v = std::max(v, c * op); }); return *this; }
  Mascara& corta(const Forma& f) { varre(f, [](float& v, float c) { v = std::min(v, 1 - c); }); return *this; }
  Mascara& vezes(const Mascara& o) { for (size_t i = 0; i < a.size(); i++) a[i] *= o.a[i]; return *this; }
  template <class F> Mascara& campo(F f) {  // multiplica por f(x,y)
#pragma omp parallel for schedule(static)
    for (int y = 0; y < h; y++)
      for (int x = 0; x < w; x++) a[(size_t)y * w + x] *= f(x + 0.5f, y + 0.5f);
    return *this;
  }
  Mascara borrada(float sigma) const { Mascara m = *this; borrar(m.a, w, h, sigma); return m; }
  Mascara deslocada(int dx, int dy) const {
    Mascara m(w, h);
    for (int y = 0; y < h; y++)
      for (int x = 0; x < w; x++) {
        int sx = x - dx, sy = y - dy;
        if (sx >= 0 && sy >= 0 && sx < w && sy < h) m.a[(size_t)y * w + x] = a[(size_t)sy * w + sx];
      }
    return m;
  }
};

// ---------- imagem (luz linear) ----------
struct Imagem {
  int w, h; std::vector<C3> p;
  explicit Imagem(int w_ = W, int h_ = H, C3 c = C3()) : w(w_), h(h_), p((size_t)w_ * h_, c) {}
  C3& at(int x, int y) { return p[(size_t)y * w + x]; }
  C3 amostra(float u, float v) const {  // bilinear, u,v em 0..1
    float x = u * w - 0.5f, y = v * h - 0.5f;
    int xi = (int)std::floor(x), yi = (int)std::floor(y); float fx = x - xi, fy = y - yi;
    auto g = [&](int a, int b) { return p[(size_t)clampi(b, 0, h - 1) * w + clampi(a, 0, w - 1)]; };
    return mix(mix(g(xi, yi), g(xi + 1, yi), fx), mix(g(xi, yi + 1), g(xi + 1, yi + 1), fx), fy);
  }
  template <class F> void pinta(F f) {
#pragma omp parallel for schedule(static)
    for (int y = 0; y < h; y++)
      for (int x = 0; x < w; x++) p[(size_t)y * w + x] = f(x + 0.5f, y + 0.5f, p[(size_t)y * w + x]);
  }
  template <class F> void preenche(const Mascara& m, F cor, float op = 1) {
#pragma omp parallel for schedule(static)
    for (int y = 0; y < h; y++)
      for (int x = 0; x < w; x++) {
        size_t i = (size_t)y * w + x; float k = m.a[i] * op;
        if (k > 0) p[i] = mix(p[i], cor(x + 0.5f, y + 0.5f), k);
      }
  }
  void preenche(const Mascara& m, C3 c, float op = 1) { preenche(m, [c](float, float) { return c; }, op); }
  // Sombra projetada: escurece (multiplica por 'tom') onde a máscara deslocada e borrada cai
  void sombra(const Mascara& m, V2 desl, float sigma, float forca, C3 tom = C3(0)) {
    Mascara s = m.deslocada((int)desl.x, (int)desl.y).borrada(sigma);
    for (size_t i = 0; i < p.size(); i++) p[i] = mix(p[i], p[i] * tom, clamp01(s.a[i] * forca));
  }
  // Luz somada (aditiva), com cor que pode variar por pixel
  template <class F> void somaLuz(const Mascara& m, F cor) {
#pragma omp parallel for schedule(static)
    for (int y = 0; y < h; y++)
      for (int x = 0; x < w; x++) { size_t i = (size_t)y * w + x; if (m.a[i] > 0) p[i] = p[i] + cor(x + 0.5f, y + 0.5f) * m.a[i]; }
  }
  void somaLuz(const Mascara& m, C3 c) { somaLuz(m, [c](float, float) { return c; }); }
  Imagem borrada(float sigma) const {
    Imagem o = *this; std::vector<float> c(p.size());
    for (int k = 0; k < 3; k++) {
      for (size_t i = 0; i < p.size(); i++) c[i] = k == 0 ? p[i].r : (k == 1 ? p[i].g : p[i].b);
      borrar(c, w, h, sigma);
      for (size_t i = 0; i < p.size(); i++) (k == 0 ? o.p[i].r : (k == 1 ? o.p[i].g : o.p[i].b)) = c[i];
    }
    return o;
  }
};

// ---------- pós-processo ----------
// Brilho (bloom): o que passa do limiar vaza em volta, como numa lente de verdade
inline void brilho(Imagem& im, float limiar, float sigma, float forca) {
  Imagem b(im.w, im.h);
  for (size_t i = 0; i < im.p.size(); i++) { C3 c = im.p[i]; float l = lum(c); float k = std::max(0.f, l - limiar) / std::max(l, 1e-4f); b.p[i] = c * k; }
  Imagem b1 = b.borrada(sigma * 0.35f), b2 = b.borrada(sigma);
  for (size_t i = 0; i < im.p.size(); i++) im.p[i] = im.p[i] + (b1.p[i] * 0.5f + b2.p[i]) * forca;
}
inline void vinheta(Imagem& im, float forca, float raio = 0.75f) {
  im.pinta([&](float x, float y, C3 c) {
    float dx = (x / im.w - 0.5f) * 1.0f, dy = (y / im.h - 0.5f) * (float)im.h / im.w * 0.62f;
    float d = std::sqrt(dx * dx + dy * dy) / raio;
    return c * (1 - forca * suave(0.35f, 1.1f, d));
  });
}
inline C3 aces(C3 c) {
  auto f = [](float x) { return clamp01(x * (2.51f * x + 0.03f) / (x * (2.43f * x + 0.59f) + 0.14f)); };
  return {f(c.r), f(c.g), f(c.b)};
}

// ---------- gravação ----------
// grao = intensidade do grão de filme (0..0.1); aplica em sRGB, igual em todos os canais (grão de luminância)
inline void salvaPPM(const Imagem& im, const std::string& caminho, float grao = 0, int semente = 1, bool tonemap = false) {
  std::vector<uint8_t> b((size_t)im.w * im.h * 3);
#pragma omp parallel for schedule(static)
  for (int y = 0; y < im.h; y++)
    for (int x = 0; x < im.w; x++) {
      size_t i = (size_t)y * im.w + x; C3 c = tonemap ? aces(im.p[i]) : im.p[i];
      float g = (hash(x, y, semente) + hash(x, y, semente + 31) - 1) * grao * 255;
      float v[3] = {l2s(c.r), l2s(c.g), l2s(c.b)};
      for (int k = 0; k < 3; k++) {
        float d = hash(x, y, semente + 97 + k) - 0.5f;  // pontilhado contra faixas no degradê
        b[i * 3 + k] = (uint8_t)clampf(v[k] * 255 + g + d, 0, 255);
      }
    }
  FILE* f = std::fopen(caminho.c_str(), "wb");
  if (!f) { std::fprintf(stderr, "não consegui gravar %s\n", caminho.c_str()); return; }
  std::fprintf(f, "P6\n%d %d\n255\n", im.w, im.h);
  std::fwrite(b.data(), 1, b.size(), f);
  std::fclose(f);
}
inline Imagem lePPM(const std::string& caminho) {
  FILE* f = std::fopen(caminho.c_str(), "rb");
  if (!f) { std::fprintf(stderr, "não achei %s\n", caminho.c_str()); return Imagem(2, 2, C3(1, 0, 1)); }
  char mg[3] = {0}; int w = 0, h = 0, mx = 0;
  if (std::fscanf(f, "%2s %d %d %d", mg, &w, &h, &mx) != 4) { std::fclose(f); return Imagem(2, 2); }
  std::fgetc(f);
  std::vector<uint8_t> b((size_t)w * h * 3);
  size_t lidos = std::fread(b.data(), 1, b.size(), f); (void)lidos;
  std::fclose(f);
  Imagem im(w, h);
  for (size_t i = 0; i < im.p.size(); i++) im.p[i] = {s2l(b[i * 3] / 255.f), s2l(b[i * 3 + 1] / 255.f), s2l(b[i * 3 + 2] / 255.f)};
  return im;
}

// ---------- textos (quem escreve é o FFmpeg, com drawtext) ----------
struct Texto {
  std::string s, fonte = "inter-bold.ttf";
  float tam = 60; uint32_t cor = cor::CREME; float alfa = 1;
  float x = W / 2.f, y = 100; char ancora = 'c';  // 'l', 'c' ou 'r'; y = topo da linha
  float borda = 0; uint32_t corBorda = 0; float sombra = 0; uint32_t corSombra = 0; float alfaSombra = 0.5f; float entrelinha = 0;
};
inline std::vector<Texto>& textos() { static std::vector<Texto> t; return t; }
inline void texto(const Texto& t) { textos().push_back(t); }

inline std::string hex6(uint32_t c) { char b[8]; std::snprintf(b, sizeof b, "%06x", c & 0xffffff); return b; }
// Grava <base>.filtro.txt (cadeia de drawtext para o FFmpeg) e um <base>.tN.txt com cada texto.
// Caminhos relativos à pasta motor-cpp, para o FFmpeg não tropeçar no "C:" do Windows.
inline void salvaFiltro(const std::string& base) {
  std::ofstream f(base + ".filtro.txt", std::ios::binary);
  if (textos().empty()) { f << "null"; return; }
  for (size_t i = 0; i < textos().size(); i++) {
    const Texto& t = textos()[i];
    std::string arq = base + ".t" + std::to_string(i) + ".txt";
    std::ofstream(arq, std::ios::binary) << t.s;
    std::string x = t.ancora == 'l' ? std::to_string((int)t.x) : (t.ancora == 'r' ? std::to_string((int)t.x) + "-text_w" : std::to_string((int)t.x) + "-text_w/2");
    if (i) f << ",\n";
    f << "drawtext=fontfile=fontes/" << t.fonte << ":textfile=" << arq << ":fontsize=" << t.tam << ":fontcolor=0x" << hex6(t.cor) << "@" << t.alfa
      << ":text_align=" << (t.ancora == 'l' ? "L" : (t.ancora == 'r' ? "R" : "C")) << ":y_align=font:x=" << x << ":y=" << (int)t.y;
    if (t.entrelinha != 0) f << ":line_spacing=" << (int)t.entrelinha;
    if (t.borda > 0) f << ":borderw=" << t.borda << ":bordercolor=0x" << hex6(t.corBorda);
    if (t.sombra > 0) f << ":shadowx=0:shadowy=" << t.sombra << ":shadowcolor=0x" << hex6(t.corSombra) << "@" << t.alfaSombra;
  }
}

}  // namespace fio
