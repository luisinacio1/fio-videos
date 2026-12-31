// 3D do motor: cenas descritas por distância (SDF), percorridas raio a raio. Sombra macia, oclusão de ambiente,
// reflexo e brilho são calculados de verdade em cada pixel, sem placa de vídeo.
#pragma once
#include "fio.hpp"

namespace fio {

struct V3 { float x = 0, y = 0, z = 0; V3() = default; V3(float a, float b, float c) : x(a), y(b), z(c) {} };
inline V3 operator+(V3 a, V3 b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline V3 operator-(V3 a, V3 b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline V3 operator-(V3 a) { return {-a.x, -a.y, -a.z}; }
inline V3 operator*(V3 a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline V3 operator*(V3 a, V3 b) { return {a.x * b.x, a.y * b.y, a.z * b.z}; }
inline V3 operator/(V3 a, float s) { return {a.x / s, a.y / s, a.z / s}; }
inline float dot(V3 a, V3 b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline V3 cross(V3 a, V3 b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float len(V3 a) { return std::sqrt(dot(a, a)); }
inline V3 norm(V3 a) { return a / std::max(len(a), 1e-8f); }
inline V3 vabs(V3 a) { return {std::fabs(a.x), std::fabs(a.y), std::fabs(a.z)}; }
inline V3 vmax(V3 a, float m) { return {std::max(a.x, m), std::max(a.y, m), std::max(a.z, m)}; }
inline V3 refletir(V3 d, V3 n) { return d - n * (2 * dot(d, n)); }
inline V3 rotX(V3 p, float a) { float c = std::cos(a), s = std::sin(a); return {p.x, c * p.y - s * p.z, s * p.y + c * p.z}; }
inline V3 rotY(V3 p, float a) { float c = std::cos(a), s = std::sin(a); return {c * p.x + s * p.z, p.y, -s * p.x + c * p.z}; }
inline V3 rotZ(V3 p, float a) { float c = std::cos(a), s = std::sin(a); return {c * p.x - s * p.y, s * p.x + c * p.y, p.z}; }

// ---------- formas 3D ----------
inline float sdEsfera(V3 p, float r) { return len(p) - r; }
inline float sdCaixa(V3 p, V3 b, float r = 0) {
  V3 q = vabs(p) - b + V3(r, r, r);
  return len(vmax(q, 0)) + std::min(std::max(q.x, std::max(q.y, q.z)), 0.f) - r;
}
inline float sdCilindro(V3 p, float r, float h, float rr = 0) {  // em pé, meia altura h, cantos arredondados rr
  float dx = std::sqrt(p.x * p.x + p.z * p.z) - r + rr, dy = std::fabs(p.y) - h + rr;
  return std::min(std::max(dx, dy), 0.f) + std::sqrt(std::max(dx, 0.f) * std::max(dx, 0.f) + std::max(dy, 0.f) * std::max(dy, 0.f)) - rr;
}
inline float sdToro(V3 p, float R, float r) { float q = std::sqrt(p.x * p.x + p.z * p.z) - R; return std::sqrt(q * q + p.y * p.y) - r; }
inline float sdCapsula(V3 p, V3 a, V3 b, float r) {
  V3 pa = p - a, ba = b - a; float h = clamp01(dot(pa, ba) / dot(ba, ba));
  return len(pa - ba * h) - r;
}
inline float uniaoSuave(float a, float b, float k) { float h = clamp01(0.5f + 0.5f * (b - a) / k); return mixf(b, a, h) - k * h * (1 - h); }

struct Hit { float d; int m; };
inline Hit un(Hit a, Hit b) { return a.d < b.d ? a : b; }

struct Material {
  C3 cor = C3(0.5f); float rug = 1;  // rugosidade 0 (espelho) .. 1 (fosco)
  float spec = 0.04f;                // reflexo de frente (F0)
  bool metal = false;
  float reflexo = 0;                 // quanto traçar de reflexo de verdade (0 = só o ambiente)
  C3 emite = C3(0);
};

// ---------- câmera ----------
struct Camera {
  V3 pos, alvo; float fovV = 35;  // graus
  V3 f, r, u; float tv = 0, th = 0;
  void prepara() {
    f = norm(alvo - pos); r = norm(cross(f, V3(0, 1, 0))); u = cross(r, f);
    tv = std::tan(fovV * 3.14159265f / 360.f); th = tv * W / H;
  }
  V3 raio(float px, float py) const {  // pixel -> direção
    float sx = 2 * px / W - 1, sy = 1 - 2 * py / H;
    return norm(f + r * (sx * th) + u * (sy * tv));
  }
  V2 projeta(V3 p) const {  // ponto 3D -> pixel
    V3 d = p - pos; float z = dot(d, f);
    float x = dot(d, r) / (z * th), y = dot(d, u) / (z * tv);
    return {(x + 1) / 2 * W, (1 - y) / 2 * H};
  }
};

struct LuzExtra { V3 dir; C3 cor; };

// ---------- render ----------
// A cena precisa ter: Hit mapa(V3) ; Material material(int m, V3 p, V3 n) ; C3 fundo(float px, float py) ;
// C3 ambiente(V3 dir) ; e os campos luzDir, luzCor, ceuCor, chaoCor, penumbra, extras, distMax, neblina.
template <class Cena> struct Render3D {
  const Cena& c;
  explicit Render3D(const Cena& c_) : c(c_) {}

  float marcha(V3 ro, V3 rd, float tmax, int& mat) const {
    float t = 0.002f;
    for (int i = 0; i < 260; i++) {
      Hit h = c.mapa(ro + rd * t);
      if (h.d < 0.0004f * (1 + t)) { mat = h.m; return t; }
      t += h.d * 0.92f;
      if (t > tmax) break;
    }
    mat = -1; return -1;
  }
  V3 normal(V3 p) const {
    const float e = 0.0007f;
    V3 a(1, -1, -1), b(-1, -1, 1), cc(-1, 1, -1), d(1, 1, 1);
    return norm(a * c.mapa(p + a * e).d + b * c.mapa(p + b * e).d + cc * c.mapa(p + cc * e).d + d * c.mapa(p + d * e).d);
  }
  // Sombra macia: o quanto o raio até a luz passa perto de alguma coisa. O início sorteado (jit) troca
  // as faixas por um ruído fino que o antisserrilhado apaga.
  float sombra(V3 ro, V3 rd, float k, float jit) const {
    float res = 1, t = 0.01f + 0.02f * jit;
    for (int i = 0; i < 160; i++) {
      float h = c.mapa(ro + rd * t).d;
      if (h < 0.0003f) return 0;
      res = std::min(res, k * h / t);
      t += clampf(h, 0.006f, 0.09f);
      if (res < 0.002f || t > c.distSombra) break;
    }
    res = clamp01(res);
    return res * res * (3 - 2 * res);
  }
  float oclusao(V3 p, V3 n) const {
    float oc = 0, s = 1;
    for (int i = 0; i < 6; i++) {
      float h = 0.01f + 0.16f * i / 5.f;
      oc += (h - c.mapa(p + n * h).d) * s; s *= 0.9f;
    }
    return clamp01(1 - 2.2f * oc);
  }
  C3 sombreia(V3 p, V3 n, V3 rd, int mid, int prof, float jit1, float jit2) const {
    Material m = c.material(mid, p, n);
    V3 L = c.luzDir; V3 v = -rd;
    float ndl = std::max(0.f, dot(n, L));
    float sh = ndl > 0 ? sombra(p + n * 0.003f, L, c.penumbra, jit1) : 0;
    float oc = oclusao(p, n);
    float ceu = clamp01(0.5f + 0.5f * n.y), chao = clamp01(0.5f - 0.5f * n.y);
    C3 difuso = c.luzCor * (ndl * sh) + c.ceuCor * (ceu * oc) + c.chaoCor * (chao * oc);
    for (auto& e : c.extras) difuso = difuso + e.cor * (std::max(0.f, dot(n, e.dir)) * oc);
    // brilho especular (GGX simplificado)
    V3 hv = norm(L + v); float ndh = std::max(0.f, dot(n, hv)), ndv = std::max(1e-3f, dot(n, v));
    float a = std::max(0.02f, m.rug * m.rug), a2 = a * a, dd = ndh * ndh * (a2 - 1) + 1;
    float D = a2 / (3.14159f * dd * dd);
    C3 F0 = m.metal ? m.cor : C3(m.spec);
    float fr = std::pow(1 - ndv, 5);
    C3 F = F0 + (C3(1) - F0) * fr;
    C3 espec = c.luzCor * F * (D * ndl * sh * 0.25f / ndv) * (m.rug > 0.95f ? 0.f : 1.f);
    for (auto& e : c.extras) {
      V3 h2 = norm(e.dir + v); float n2 = std::max(0.f, dot(n, h2)), d2 = n2 * n2 * (a2 - 1) + 1;
      espec = espec + e.cor * F * (a2 / (3.14159f * d2 * d2) * std::max(0.f, dot(n, e.dir)) * 0.25f / ndv) * (m.rug > 0.95f ? 0.f : 1.f);
    }
    // metal "de desenho": um pouco de cor difusa para o ouro ler como ouro mesmo num ambiente escuro
    C3 base = m.cor * difuso * (m.metal ? 0.28f : 1.f);
    // reflexo do ambiente / da cena
    C3 refl(0);
    float kRef = m.metal ? 1.f : lum(F) * (1 - m.rug);
    if (kRef > 0.002f) {
      V3 rr = refletir(rd, n);
      if (m.rug > 0.02f) {  // reflexo borrado pela rugosidade
        V3 t1 = norm(cross(rr, std::fabs(rr.y) < 0.9f ? V3(0, 1, 0) : V3(1, 0, 0))), t2 = cross(rr, t1);
        float ang = jit1 * 6.2831f, rad = std::sqrt(jit2) * m.rug * 0.5f;
        rr = norm(rr + t1 * (std::cos(ang) * rad) + t2 * (std::sin(ang) * rad));
      }
      C3 cr = c.ambiente(rr);
      if (m.reflexo > 0 && prof < 1) {
        int m2; float t2 = marcha(p + n * 0.004f, rr, c.distMax, m2);
        if (t2 > 0) { V3 p2 = p + n * 0.004f + rr * t2; cr = sombreia(p2, normal(p2), rr, m2, prof + 1, jit2, jit1); }
      }
      refl = cr * (m.metal ? F : F * (1 - m.rug)) * (m.metal ? 1.f : std::max(m.reflexo, 0.25f)) * oc;
    }
    return base + espec + refl + m.emite;
  }
  C3 amostra(const Camera& cam, float px, float py, int x, int y, int k, int& mid, float& t) const {
    V3 rd = cam.raio(px, py);
    t = marcha(cam.pos, rd, c.distMax, mid);
    if (t < 0) return c.fundo(px, py);
    V3 p = cam.pos + rd * t;
    C3 col = sombreia(p, normal(p), rd, mid, 0, hash(x, y, 300 + k), hash(x, y, 600 + k));
    if (c.neblina > 0) col = mix(col, c.fundo(px, py), clamp01(1 - std::exp(-c.neblina * std::max(0.f, t - c.neblinaInicio))));
    return col;
  }
  // Renderiza a imagem inteira em duas passadas: 'base' x 'base' amostras em todo pixel e, só nas bordas
  // (onde muda o objeto, a cor ou a distância), 'aa' x 'aa' amostras. base = -1 usa aa em tudo (mais lento).
  Imagem renderiza(const Camera& cam, int aa, std::vector<float>* profOut = nullptr, int base = -1, bool silencio = false) const {
    if (base < 0) base = aa;
    Imagem im(W, H);
    std::vector<int> mats((size_t)W * H);
    std::vector<float> prof((size_t)W * H);
    auto pixel = [&](int x, int y, int n, bool guarda) {
      C3 soma(0);
      for (int sy = 0; sy < n; sy++)
        for (int sx = 0; sx < n; sx++) {
          float jx = n == 1 ? 0.5f : (sx + hash(x, y, sy * 7 + sx)) / n, jy = n == 1 ? 0.5f : (sy + hash(x, y, 91 + sy * 7 + sx)) / n;
          int mid; float t;
          soma = soma + amostra(cam, x + jx, y + jy, x, y, sy * 5 + sx, mid, t);
          if (guarda && sx == 0 && sy == 0) { mats[(size_t)y * W + x] = mid; prof[(size_t)y * W + x] = t < 0 ? 1e9f : t; }
        }
      im.at(x, y) = soma / (float)(n * n);
    };
#pragma omp parallel for schedule(dynamic, 4)
    for (int y = 0; y < H; y++)
      for (int x = 0; x < W; x++) pixel(x, y, base, true);
    if (aa > base) {
      std::vector<uint8_t> borda((size_t)W * H, 0);
      auto difere = [&](size_t a, size_t b) {
        if (mats[a] != mats[b]) return true;
        if (std::fabs(prof[a] - prof[b]) > 0.02f * std::min(prof[a], prof[b])) return true;
        return std::fabs(l2s(lum(aces(im.p[a]))) - l2s(lum(aces(im.p[b])))) > 0.03f;
      };
      for (int y = 0; y < H - 1; y++)
        for (int x = 0; x < W - 1; x++) {
          size_t i = (size_t)y * W + x;
          if (difere(i, i + 1)) { borda[i] = 1; borda[i + 1] = 1; }
          if (difere(i, i + W)) { borda[i] = 1; borda[i + W] = 1; }
        }
      int n = 0;
      for (auto b : borda) n += b;
#pragma omp parallel for schedule(dynamic, 4)
      for (int y = 0; y < H; y++)
        for (int x = 0; x < W; x++)
          if (borda[(size_t)y * W + x]) pixel(x, y, aa, false);
      if (!silencio) std::fprintf(stderr, "  bordas: %.1f%% dos pixels\n", 100.0 * n / (W * H));
    }
    if (profOut) *profOut = prof;
    return im;
  }
};

// Desfoque de miniatura (tilt-shift): nítido numa faixa horizontal, borrado acima e abaixo
inline void miniatura(Imagem& im, float yFoco, float faixa, float rampa, float sigmaMax) {
  Imagem b1 = im.borrada(sigmaMax * 0.33f), b2 = im.borrada(sigmaMax * 0.66f), b3 = im.borrada(sigmaMax);
  im.pinta([&](float x, float y, C3 c) {
    float k = suave(faixa, faixa + rampa, std::fabs(y - yFoco)) * 3;
    size_t i = (size_t)y * im.w + (size_t)x;
    if (k < 1) return mix(c, b1.p[i], k);
    if (k < 2) return mix(b1.p[i], b2.p[i], k - 1);
    return mix(b2.p[i], b3.p[i], k - 2);
  });
}

}  // namespace fio
