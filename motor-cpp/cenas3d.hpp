// Os 3 modelos 3D.
#pragma once
#include "tres.hpp"

namespace fio {

// Cadeira de barbeiro, com a base no chão (y=0) e virada para +z. Unidade: metro.
inline Hit cadeira(V3 p, int mAssento, int mMetal, int mEscuro) {
  float caixaFora = sdCaixa(p - V3(0, 0.8f, 0.02f), V3(0.48f, 0.82f, 0.56f));
  if (caixaFora > 0.15f) return {caixaFora, mAssento};
  Hit h{sdCilindro(p - V3(0, 0.025f, 0), 0.33f, 0.025f, 0.012f), mMetal};
  h = un(h, {sdCilindro(p - V3(0, 0.32f, 0), 0.055f, 0.28f), mMetal});
  h = un(h, {sdCilindro(p - V3(0, 0.56f, 0), 0.11f, 0.03f, 0.01f), mMetal});
  h = un(h, {sdCaixa(p - V3(0, 0.65f, 0.03f), V3(0.29f, 0.07f, 0.28f), 0.06f), mAssento});
  h = un(h, {sdCaixa(rotX(p - V3(0, 1.03f, -0.25f), 0.17f), V3(0.26f, 0.33f, 0.06f), 0.06f), mAssento});
  h = un(h, {sdCaixa(rotX(p - V3(0, 1.49f, -0.33f), 0.17f), V3(0.15f, 0.07f, 0.055f), 0.05f), mAssento});
  h = un(h, {sdCaixa(rotX(p - V3(0, 1.39f, -0.32f), 0.17f), V3(0.03f, 0.07f, 0.02f), 0.01f), mMetal});
  V3 b(std::fabs(p.x), p.y, p.z);
  h = un(h, {sdCaixa(b - V3(0.37f, 0.84f, 0.04f), V3(0.055f, 0.035f, 0.27f), 0.03f), mEscuro});
  h = un(h, {sdCaixa(b - V3(0.37f, 0.73f, 0.0f), V3(0.022f, 0.08f, 0.022f), 0.008f), mMetal});
  h = un(h, {sdCaixa(p - V3(0, 0.30f, 0.43f), V3(0.22f, 0.018f, 0.08f), 0.015f), mMetal});
  h = un(h, {sdCapsula(p, V3(0, 0.30f, 0.38f), V3(0, 0.56f, 0.16f), 0.02f), mMetal});
  return h;
}
inline Hit cadeiraEm(V3 p, V3 pos, float ang, float escala, int a, int m, int e) {
  Hit h = cadeira(rotY(p - pos, -ang) / escala, a, m, e);
  h.d *= escala;
  return h;
}
// Moeda: cilindro baixo, girada por (ax, az)
inline float moeda(V3 p, V3 c, float ax, float az, float r = 0.12f) {
  V3 q = rotZ(rotX(p - c, ax), az);
  return sdCilindro(q, r, 0.016f, 0.008f);
}

// ============ 3D-1: ARGILA ============
// Tudo fosco, como massinha, com luz macia de estúdio: a sombra e a oclusão fazem o trabalho.
struct CenaArgila {
  enum { CHAO, PEDESTAL, ASSENTO, METAL, ESCURO, OURO };
  float t = 0;
  V3 tag{0.56f, 2.06f, 0.3f}; float tagAng = 0;
  V3 luzDir = norm(V3(-0.65f, 1.0f, 0.5f)); C3 luzCor = C3(1.0f, 0.93f, 0.85f) * 1.75f;
  C3 ceuCor = hex(0xf3dcc8) * 0.36f, chaoCor = hex(0xe9b896) * 0.16f; float penumbra = 5;
  std::vector<LuzExtra> extras; float distMax = 40, neblina = 0.22f, neblinaInicio = 7.2f, distSombra = 4;
  // animação: queda e achatamento da cadeira, tamanho de cada moeda, da pilha e da plaquinha
  float cadY = 0, cadSy = 1, escPilha = 1, escTag = 1; std::vector<float> escMoeda{1, 1, 1, 1};
  struct M { V3 c; float ax, az; };
  std::vector<M> moedas{{{-0.72f, 1.62f, 0.35f}, 1.0f, 0.35f}, {{-0.82f, 0.95f, 0.1f}, 0.45f, 1.2f}, {{0.86f, 1.18f, 0.45f}, 1.25f, 0.2f}, {{0.62f, 0.157f, 0.6f}, 0, 0}};
  Hit mapa(V3 p) const {
    Hit h{p.y, CHAO};
    h = un(h, {sdCilindro(p - V3(0, 0.07f, 0), 0.98f, 0.07f, 0.035f), PEDESTAL});
    {  // cadeira: achata em y e alarga em x/z (volume igual), como massinha caindo
      float sy = cadSy, sxz = 1 / std::sqrt(sy);
      V3 q = rotY(p - V3(0, 0.14f + cadY, 0), -0.32f);
      Hit hc = cadeira(V3(q.x / sxz, q.y / sy, q.z / sxz), ASSENTO, METAL, ESCURO);
      hc.d *= std::min(sy, sxz);
      h = un(h, hc);
    }
    if (escTag > 0.002f) {
      V3 q = rotZ(rotY(p - tag, -tagAng), 0.05f) / escTag;
      h = un(h, {sdCaixa(q, V3(0.37f, 0.135f, 0.03f), 0.03f) * escTag, OURO});
    }
    for (size_t i = 0; i < moedas.size(); i++) {
      float e = escMoeda[i]; if (e < 0.002f) continue;
      float gira = i < 3 ? t * (0.8f + 0.3f * i) : 0;
      V3 c = moedas[i].c;
      h = un(h, {moeda(c + (p - c) / e, c, moedas[i].ax + gira, moedas[i].az) * e, OURO});
    }
    if (escPilha > 0.002f) {
      V3 c(-0.55f, 0.14f, 0.62f);
      V3 q = c + (p - c) / escPilha;
      for (int i = 0; i < 3; i++) h = un(h, {moeda(q, V3(-0.55f, 0.157f + i * 0.034f, 0.62f), 0, 0.02f * i) * escPilha, OURO});
    }
    return h;
  }
  Material material(int m, V3, V3) const {
    Material r;
    switch (m) {
      case CHAO: r.cor = hex(0xedcdb3); break;
      case PEDESTAL: r.cor = hex(0xf6efe6); break;
      case ASSENTO: r.cor = hex(0xc95b41); r.rug = 0.7f; r.spec = 0.03f; break;
      case METAL: r.cor = hex(0xd8d2cc); r.rug = 0.55f; break;
      case ESCURO: r.cor = hex(0x5c4032); r.rug = 0.8f; break;
      case OURO: r.cor = hex(0xe8ad45); r.rug = 0.5f; r.spec = 0.06f; break;
    }
    return r;
  }
  C3 fundo(float, float py) const { return mix(hex(0xf1dccb), hex(0xd9b49a), suave(0, H, py)) * 0.92f; }
  C3 ambiente(V3 d) const { return mix(hex(0xedd1bb), hex(0xfaf0e6), clamp01(d.y * 0.5f + 0.5f)); }
};

// ============ 3D-2: DIORAMA EM MINIATURA ============
// A barbearia como maquete vista de cima, com desfoque de lente de miniatura (tilt-shift).
struct CenaDiorama {
  enum { PISO, PAREDE, ASSENTO, METAL, ESCURO, ESPELHO, MOLDURA, BANCADA, VASO, PLANTA, POSTE, LAMPADA, JANELA, FRASCO };
  float t = 0;
  V3 luzDir = norm(V3(0.5f, 1.0f, 0.72f)); C3 luzCor = C3(1.0f, 0.91f, 0.8f) * 2.5f;
  C3 ceuCor = hex(0x9a8aa0) * 0.36f, chaoCor = hex(0xc08060) * 0.16f; float penumbra = 9;
  std::vector<LuzExtra> extras; float distMax = 45, neblina = 0, neblinaInicio = 0, distSombra = 6;
  Hit mapa(V3 p) const {
    float fora = sdCaixa(p - V3(0, 1.0f, 0), V3(1.75f, 1.35f, 1.75f));
    if (fora > 0.3f) return {fora, PISO};
    Hit h{sdCaixa(p - V3(0, -0.16f, 0), V3(1.6f, 0.16f, 1.6f), 0.02f), PISO};
    h = un(h, {sdCaixa(p - V3(0, 1.1f, -1.52f), V3(1.6f, 1.1f, 0.08f), 0.012f), PAREDE});
    float esq = std::max(sdCaixa(p - V3(-1.52f, 1.1f, 0), V3(0.08f, 1.1f, 1.6f), 0.012f), -sdCaixa(p - V3(-1.52f, 1.32f, 0.55f), V3(0.2f, 0.36f, 0.3f)));
    h = un(h, {esq, PAREDE});
    h = un(h, {sdCaixa(p - V3(-1.56f, 1.32f, 0.55f), V3(0.01f, 0.36f, 0.3f)), JANELA});
    h = un(h, {std::min(sdCaixa(p - V3(-1.5f, 1.32f, 0.55f), V3(0.03f, 0.36f, 0.014f)), sdCaixa(p - V3(-1.5f, 1.32f, 0.55f), V3(0.03f, 0.014f, 0.3f))), ESCURO});
    for (float x : {-0.92f, 0.0f, 0.92f}) {
      h = un(h, cadeiraEm(p, V3(x, 0, -0.76f), 0, 0.58f, ASSENTO, METAL, ESCURO));
      h = un(h, {sdCaixa(p - V3(x, 1.44f, -1.43f), V3(0.29f, 0.42f, 0.012f), 0.05f), MOLDURA});
      h = un(h, {sdCaixa(p - V3(x, 1.44f, -1.414f), V3(0.255f, 0.38f, 0.008f), 0.04f), ESPELHO});
      h = un(h, {sdEsfera(p - V3(x, 2.02f, -1.37f), 0.065f), LAMPADA});
      h = un(h, {sdCaixa(p - V3(x, 2.02f, -1.41f), V3(0.012f, 0.012f, 0.04f)), METAL});
    }
    h = un(h, {sdCaixa(p - V3(0, 0.86f, -1.36f), V3(1.3f, 0.025f, 0.11f), 0.01f), BANCADA});
    for (float x : {-1.22f, -0.5f, -0.44f, 0.46f, 1.2f}) h = un(h, {sdCilindro(p - V3(x, 0.93f, -1.36f), 0.028f, 0.05f, 0.01f), FRASCO});
    h = un(h, {sdCilindro(p - V3(-1.26f, 0.16f, -1.17f), 0.14f, 0.16f, 0.025f), VASO});
    float folha = uniaoSuave(uniaoSuave(sdEsfera(p - V3(-1.26f, 0.48f, -1.17f), 0.17f), sdEsfera(p - V3(-1.16f, 0.6f, -1.1f), 0.13f), 0.06f),
                             uniaoSuave(sdEsfera(p - V3(-1.34f, 0.62f, -1.2f), 0.12f), sdEsfera(p - V3(-1.24f, 0.72f, -1.15f), 0.1f), 0.06f), 0.06f);
    h = un(h, {folha, PLANTA});
    h = un(h, {sdCilindro(p - V3(-1.395f, 1.3f, -0.7f), 0.055f, 0.3f), POSTE});
    h = un(h, {std::min(sdEsfera(p - V3(-1.395f, 1.63f, -0.7f), 0.07f), sdEsfera(p - V3(-1.395f, 0.97f, -0.7f), 0.07f)), MOLDURA});
    h = un(h, {sdCaixa(p - V3(-1.24f, 0.34f, 0.55f), V3(0.18f, 0.05f, 0.5f), 0.035f), ASSENTO});
    h = un(h, {sdCaixa(p - V3(-1.38f, 0.56f, 0.55f), V3(0.04f, 0.2f, 0.5f), 0.035f), ASSENTO});
    V3 pe(std::fabs(p.x + 1.24f), p.y, std::fabs(p.z - 0.55f));
    h = un(h, {sdCaixa(pe - V3(0.13f, 0.14f, 0.42f), V3(0.02f, 0.14f, 0.02f)), ESCURO});
    return h;
  }
  Material material(int m, V3 p, V3) const {
    Material r;
    switch (m) {
      case PISO:
        if (p.y > -0.012f) {
          int i = (int)std::floor((p.x + 1.6f) / 0.4f), j = (int)std::floor((p.z + 1.6f) / 0.4f);
          r.cor = ((i + j) & 1) ? hex(0xefe6da) : hex(0x2a211b); r.rug = 0.32f; r.spec = 0.04f;
        } else r.cor = hex(0x6b4430) * (0.9f + 0.15f * ruido(p.x * 3, p.y * 60, 4));
        break;
      case PAREDE:
        if (p.y < 0.68f) r.cor = hex(0x5a3024);
        else if (p.y < 0.73f) r.cor = hex(0xefe3d4);
        else r.cor = hex(0xc4553c);
        break;
      case ASSENTO: r.cor = hex(0x8e2f25); r.rug = 0.45f; r.spec = 0.05f; break;
      case METAL: r.cor = hex(0xd9dde0); r.metal = true; r.rug = 0.3f; break;
      case ESCURO: r.cor = hex(0x2a211b); r.rug = 0.6f; break;
      case ESPELHO: r.cor = hex(0xc9d6dc); r.metal = true; r.rug = 0.0f; r.reflexo = 1; break;
      case MOLDURA: r.cor = hex(0xe8b04a); r.metal = true; r.rug = 0.35f; break;
      case BANCADA: r.cor = hex(0xf3ece4); r.rug = 0.5f; break;
      case VASO: r.cor = hex(0xa8442f); break;
      case PLANTA: r.cor = hex(0x3d7a4c) * (0.85f + 0.3f * ruido(p.x * 40, p.y * 40 + p.z * 30, 6)); break;
      case POSTE: { float a = std::atan2(p.z + 0.7f, p.x + 1.395f); float f = std::fmod(a / 6.2831f * 2 + p.y * 7 + 100, 1.f); r.cor = f < 0.5f ? hex(0xf3ece4) : hex(0xc4553c); r.rug = 0.3f; r.spec = 0.06f; break; }
      case LAMPADA: r.cor = C3(1); r.emite = hex(0xffd48a) * 4; break;
      case JANELA: r.cor = C3(0); r.emite = hex(0xffe2b8) * 1.4f; break;
      case FRASCO: r.cor = (std::fmod(p.x * 10 + 50, 2.f) < 1) ? hex(0x3d7a4c) : hex(0xe8b04a); r.rug = 0.2f; r.spec = 0.08f; break;
    }
    return r;
  }
  C3 fundo(float px, float py) const { float d = len(V2(px - 540, (py - 960) * 0.75f)) / 900; return mix(hex(0x3d2c25), hex(0x130e0c), suave(0, 1.1f, d)); }
  C3 ambiente(V3 d) const { return mix(hex(0x2a1f1a), hex(0x8a7068), clamp01(d.y)); }
};

// ============ 3D-3: ESTÚDIO ============
// Peça de produto: celular de vidro com o app aceso, moedas de ouro, chão que reflete e luz de recorte.
struct CenaEstudio {
  enum { CHAO, CORPO, VIDRO, OURO };
  float t = 0; const Imagem* tela = nullptr;
  V3 cel{0, 1.08f, 0}; float ry = -0.42f, rx = 0.14f, rz = 0.07f;
  V3 luzDir = norm(V3(-0.35f, 1.0f, 0.75f)); C3 luzCor = C3(1.0f, 0.9f, 0.8f) * 1.9f;
  C3 ceuCor = hex(0x6a4234) * 0.25f, chaoCor = hex(0x40261c) * 0.06f; float penumbra = 12;
  std::vector<LuzExtra> extras{{norm(V3(0.9f, 0.35f, -0.8f)), hex(0xff7a4a) * 1.5f}, {norm(V3(-0.9f, 0.5f, -0.6f)), hex(0xf2c063) * 1.0f}};
  float distMax = 25, neblina = 0.18f, neblinaInicio = 4.5f, distSombra = 5;
  struct M { V3 c; float ax, az; };
  std::vector<M> moedas{{{-0.64f, 1.72f, 0.3f}, 1.1f, 0.4f}, {{0.66f, 1.84f, -0.1f}, 0.5f, 1.0f}, {{0.7f, 0.74f, 0.42f}, 1.4f, -0.3f},
                        {{-0.62f, 0.62f, 0.5f}, 0.3f, 0.8f}, {{0.3f, 2.08f, -0.3f}, 0.9f, -0.6f}, {{-0.4f, 0.017f, 0.3f}, 0, 0.3f}};
  V3 paraCel(V3 p) const { return rotZ(rotX(rotY(p - cel, -ry), -rx), -rz); }
  Hit mapa(V3 p) const {
    Hit h{p.y, CHAO};
    V3 q = paraCel(p);
    h = un(h, {sdCaixa(q, V3(0.37f, 0.76f, 0.04f), 0.07f), CORPO});
    h = un(h, {sdCaixa(q - V3(0, 0, 0.004f), V3(0.36f, 0.75f, 0.038f), 0.065f), VIDRO});
    for (size_t i = 0; i < moedas.size(); i++) { float gira = i < 5 ? t * (0.7f + 0.25f * i) : 0; h = un(h, {moeda(p, moedas[i].c, moedas[i].ax + gira, moedas[i].az, 0.13f), OURO}); }
    for (int i = 0; i < 4; i++) h = un(h, {moeda(p, V3(0.48f, 0.017f + i * 0.034f, 0.22f), 0, 0.15f * i, 0.13f), OURO});
    return h;
  }
  Material material(int m, V3 p, V3) const {
    Material r;
    switch (m) {
      case CHAO: r.cor = hex(0x1c1613); r.rug = 0.07f; r.spec = 0.05f; r.reflexo = 0.6f; break;
      case CORPO: r.cor = hex(0x5a524c); r.metal = true; r.rug = 0.28f; break;
      case VIDRO: {
        V3 q = paraCel(p);
        r.cor = hex(0x050404); r.rug = 0.04f; r.spec = 0.05f;
        if (q.z > 0.025f) {
          float u = (q.x + 0.34f) / 0.68f, v = 1 - (q.y + 0.725f) / 1.45f;
          V2 c(std::fabs(q.x) - 0.34f + 0.05f, std::fabs(q.y) - 0.725f + 0.05f);
          float dentro = len(V2(std::max(c.x, 0.f), std::max(c.y, 0.f))) + std::min(std::max(c.x, c.y), 0.f) - 0.05f;
          if (dentro < 0 && tela) r.emite = tela->amostra(clamp01(u), clamp01(v)) * 1.1f;
        }
        break;
      }
      case OURO: r.cor = hex(0xf5c25e); r.metal = true; r.rug = 0.15f; break;
    }
    return r;
  }
  C3 fundo(float px, float py) const { float d = len(V2(px - 560, (py - 820) * 0.8f)) / 950; return mix(hex(0x9a3a26), hex(0x140e0c), suave(0, 1, d)); }
  C3 ambiente(V3 d) const {
    C3 c = mix(hex(0x2a1a14), hex(0xa04028), clamp01(1 - std::fabs(d.y) * 2.2f));
    float caixa1 = suave(0.5f, 0.62f, d.y) * suave(-0.05f, -0.25f, d.x) * suave(-0.98f, -0.8f, d.x);
    float caixa2 = suave(0.0f, 0.12f, d.y) * suave(0.55f, 0.4f, d.y) * suave(0.45f, 0.6f, d.x);
    float caixa3 = suave(0.6f, 0.75f, d.y);
    return c + hex(0xfff1e0) * (6 * caixa1) + hex(0xffa060) * (3 * caixa2) + hex(0xffe8cc) * (0.25f * caixa3);
  }
};

}  // namespace fio
