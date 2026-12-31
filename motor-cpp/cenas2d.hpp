// Os 3 modelos 2D. Cada função desenha um quadro no tempo t (segundos) e registra os textos para o FFmpeg.
#pragma once
#include "fio.hpp"

namespace fio {

// Textura de papel: fibras compridas + manchas suaves
inline C3 papel(C3 base, float x, float y, int s, float forca = 1) {
  float manchas = fbm(x * 0.012f, y * 0.012f, 4, s);
  float fibras = ruido(x * 0.9f, y * 0.035f, s + 5) * 0.6f + ruido(x * 0.03f, y * 0.8f, s + 9) * 0.4f;
  return base * (1 + forca * (0.10f * (manchas - 0.5f) + 0.05f * (fibras - 0.5f)));
}

// Pequeno laço (símbolo do Fio) desenhado com formas
inline void laco(Mascara& m, V2 c, float s) {
  for (float lado : {-1.f, 1.f}) {
    V2 o = c + V2(lado * 0.5f * s, -0.12f * s);
    m.soma(menos(elipse(o, 0.5f * s, 0.32f * s, lado * 0.42f), elipse(o + V2(lado * 0.04f * s, 0), 0.27f * s, 0.13f * s, lado * 0.42f)));
    m.soma(traco(c, c + V2(lado * 0.34f * s, 0.62f * s), 0.1f * s));
  }
  m.soma(circulo(c, 0.18f * s));
}

// ============ 2D-1: PAPEL RECORTADO ============
// Camadas de papel com sombra real entre elas, borda cortada à mão e fibra do papel.
inline Imagem cenaPapel(float t) {
  Imagem im;
  im.pinta([](float, float y, C3) { return mix(hex(0x1c1626), hex(0x4a2b3b), suave(0, 1500, y)); });
  const C3 sombraTom = hex(0x0c0910);
  auto camada = [&](const Mascara& m, C3 cor, int s, float forca, float alt = 12) {
    im.sombra(m, V2(0, alt), alt * 1.3f, forca, sombraTom);
    im.preenche(m, [&](float x, float y) { return papel(cor, x, y, s); });
  };
  // estrelas
  Mascara est;
  for (int i = 0; i < 80; i++) {
    float x = hash(i, 1, 3) * W, y = 40 + hash(i, 2, 3) * 820, r = 1.2f + hash(i, 3, 3) * 2.2f;
    float pisca = 0.55f + 0.45f * std::sin(t * 2.3f + i * 1.7f);
    est.soma(circulo({x, y}, r), pisca);
  }
  im.somaLuz(est, hex(cor::CREME) * 0.8f);
  // lua com halo
  V2 lua(890, 715);
  im.pinta([&](float x, float y, C3 c) { float d = len(V2(x, y) - lua); return c + hex(0xf6d9b0) * (0.22f * std::exp(-d * d / (2 * 150.f * 150.f))); });
  { Mascara m; m.soma(rugoso(circulo(lua, 60), 1.2f, 0.08f, 4)); camada(m, hex(0xf3e2c8), 11, 0.35f, 6); }
  { Mascara m; m.soma(circulo(lua + V2(-18, -11), 11)).soma(circulo(lua + V2(15, 16), 8)).soma(circulo(lua + V2(21, -19), 6)); im.preenche(m, hex(0xe0c9a8), 0.8f); }
  // prédios do fundo
  {
    Mascara m; float x = -20; int i = 0;
    while (x < W + 20) { float w = 90 + hash(i, 5, 1) * 120, h = 420 + hash(i, 6, 1) * 340; m.soma(rugoso(ret(x, 1660 - h - 300, x + w, 1700), 1.5f, 0.05f, 20 + i)); x += w + 6; i++; }
    camada(m, hex(0x3a2738), 21, 0.5f, 10);
    Mascara jan; x = -20; i = 0;
    while (x < W + 20) {
      float w = 90 + hash(i, 5, 1) * 120, h = 420 + hash(i, 6, 1) * 340, topo = 1660 - h - 300;
      for (float jy = topo + 40; jy < 1300; jy += 70)
        for (float jx = x + 18; jx < x + w - 30; jx += 44)
          if (hash((int)jx, (int)jy, 8) > 0.72f) jan.soma(ret(jx, jy, jx + 18, jy + 30, 3));
      x += w + 6; i++;
    }
    im.preenche(jan, hex(0xd99b4e), 0.55f);
  }
  // prédios da frente (laterais)
  { Mascara m; m.soma(rugoso(ret(-30, 880, 170, 1700), 1.5f, 0.05f, 31)).soma(rugoso(ret(905, 960, 1110, 1700), 1.5f, 0.05f, 32)); camada(m, hex(0x4d3142), 33, 0.55f, 14);
    Mascara jan; for (float jy = 950; jy < 1550; jy += 110) { jan.soma(ret(30, jy, 110, jy + 60, 4)); jan.soma(ret(960, jy + 40, 1040, jy + 100, 4)); }
    im.preenche(jan, hex(0x2a1c26), 0.9f); }
  // fachada
  { Mascara m; m.soma(rugoso(ret(150, 820, 930, 1665), 1.6f, 0.05f, 41)); camada(m, hex(cor::COURO_CLARO), 42, 0.6f, 16); }
  { Mascara m; m.soma(rugoso(ret(128, 785, 952, 838, 4), 1.2f, 0.06f, 43)); camada(m, hex(0x2a1d1b), 44, 0.5f, 8); }
  // letreiro
  { Mascara m; m.soma(rugoso(ret(250, 870, 830, 1000, 12), 1.2f, 0.06f, 45)); camada(m, hex(cor::PRETO), 46, 0.5f, 10);
    Mascara f; f.soma(menos(ret(266, 886, 814, 984, 8), ret(272, 892, 808, 978, 6))); im.preenche(f, hex(cor::OURO), 0.9f); }
  // toldo listrado com recorte ondulado
  {
    Mascara m; m.soma(rugoso(ret(170, 1020, 910, 1110), 1.2f, 0.05f, 47));
    for (int k = 0; k < 13; k++) m.soma(circulo({170 + 28.5f + k * 57.f, 1110}, 28.5f));
    im.sombra(m, V2(0, 22), 20, 0.6f, sombraTom);
    im.preenche(m, [&](float x, float y) { int faixa = (int)std::floor((x - 170) / 57.f); C3 c = (faixa % 2 == 0) ? hex(0xf1e4d2) : hex(cor::COURO); return papel(c, x, y, 48); });
  }
  // vitrine com luz quente lá dentro
  {
    Mascara m; m.soma(ret(205, 1165, 525, 1530, 6)); camada(m, hex(0x2a1d1b), 51, 0.4f, 6);
    Mascara v; v.soma(ret(222, 1182, 508, 1513, 4));
    im.preenche(v, [&](float x, float y) { float k = suave(1182, 1513, y); return mix(hex(0xf2c06a), hex(0xc8692e), k) * (0.95f + 0.1f * fbm(x * 0.02f, y * 0.02f, 3, 52)); });
    Mascara sil;  // cadeira e espelho lá dentro, em contraluz
    sil.soma(ret(300, 1230, 430, 1330, 30)).soma(ret(282, 1360, 448, 1405, 16)).soma(ret(352, 1405, 378, 1470)).soma(ret(305, 1470, 425, 1490, 8));
    sil.soma(ret(270, 1350, 300, 1390, 8)).soma(ret(430, 1350, 460, 1390, 8));
    im.preenche(sil, hex(0x6b2f1f), 0.85f);
    Mascara barra; barra.soma(ret(360, 1182, 368, 1513)); im.preenche(barra, hex(0x2a1d1b), 1);
  }
  // porta com placa FECHADO
  {
    Mascara m; m.soma(rugoso(ret(600, 1160, 805, 1665, 6), 1.2f, 0.06f, 55)); camada(m, hex(cor::MADEIRA), 56, 0.45f, 8);
    Mascara vid; vid.soma(ret(625, 1185, 780, 1380, 4)); im.preenche(vid, [&](float, float y) { return mix(hex(0xb5683a), hex(0x6e3a26), suave(1185, 1380, y)); });
    Mascara mac; mac.soma(circulo({775, 1430}, 9)); im.preenche(mac, hex(cor::OURO));
    float bal = std::sin(t * 1.6f) * 0.04f;
    V2 pc(702, 1295);
    Mascara fio; fio.soma(traco({655, 1200}, pc + girar(V2(-50, -28), bal), 1.6f)).soma(traco({750, 1200}, pc + girar(V2(50, -28), bal), 1.6f));
    im.preenche(fio, hex(0x2a1d1b));
    Mascara pl; pl.soma(caixa(pc, {80, 30}, 8, bal)); camada(pl, hex(0xf3e6d3), 57, 0.6f, 10);
    texto({"FECHADO", "inter-bold.ttf", 30, cor::COURO, 1, pc.x, pc.y - 19});
  }
  // poste de barbeiro listrado (cilindro com sombreado)
  {
    Mascara m; m.soma(ret(838, 1205, 882, 1475, 20)); im.sombra(m, V2(6, 10), 10, 0.5f, sombraTom);
    float desl = t * 60;
    im.preenche(m, [&](float x, float y) {
      float faixa = std::fmod(y - (x - 838) * 0.8f + desl + 4000, 56.f);
      C3 c = faixa < 28 ? hex(0xf3e6d3) : hex(cor::TERRACOTA);
      float u = (x - 838) / 44.f; float luz = 0.62f + 0.55f * std::sin(u * 3.14159f) - 0.15f * u;
      return papel(c * luz, x, y, 60, 0.5f);
    });
    Mascara tampa; tampa.soma(ret(828, 1182, 892, 1210, 8)).soma(ret(828, 1470, 892, 1498, 8)); camada(tampa, hex(cor::OURO), 61, 0.5f, 6);
  }
  // luz da vitrine na calçada
  { Mascara l; l.soma(poligono({{205, 1665}, {525, 1665}, {640, 1920}, {120, 1920}})); l = l.borrada(30); im.somaLuz(l, hex(0xf0a050) * 0.28f); }
  // calçada
  { Mascara m; m.soma(rugoso(ret(-20, 1665, 1100, 1940), 1.4f, 0.04f, 65)); camada(m, hex(0x2c2024), 66, 0.55f, 10);
    Mascara g; g.soma(ret(-20, 1665, 1100, 1686)); im.preenche(g, hex(0x3d2c30), 0.9f);
    Mascara l; l.soma(poligono({{205, 1686}, {525, 1686}, {640, 1920}, {120, 1920}})); l = l.borrada(34); im.somaLuz(l, hex(0xf0a050) * 0.12f); }
  // notificação flutuando (o centro da cena)
  {
    float flut = std::sin(t * 1.4f) * 6;
    V2 c(540, 520 + flut);
    Mascara m; m.soma(caixa(c, {430, 102}, 38)); im.sombra(m, V2(0, 26), 30, 0.75f, sombraTom);
    im.preenche(m, [&](float x, float y) { return papel(hex(0xfbf6ef), x, y, 70, 0.6f); });
    Mascara ic; ic.soma(caixa(c + V2(-335, 0), {56, 56}, 18)); im.preenche(ic, hex(cor::TERRACOTA));
    Mascara lc; laco(lc, c + V2(-335, 0), 36); im.preenche(lc, hex(cor::CREME));
    texto({"Agenda Fio · agora", "inter-regular.ttf", 30, 0x8a7a6c, 1, c.x - 250, c.y - 70, 'l'});
    texto({"Diego marcou corte", "inter-bold.ttf", 42, cor::TINTA, 1, c.x - 250, c.y - 30, 'l'});
    texto({"amanhã às 9h. Sozinho.", "inter-regular.ttf", 38, 0x4a3a30, 1, c.x - 250, c.y + 22, 'l'});
  }
  texto({"Sua barbearia fecha.", "georgia-bold.ttf", 78, cor::CREME, 1, 540, 150});
  texto({"A agenda, não.", "georgia-bold.ttf", 78, cor::OURO, 1, 540, 248});
  texto({"BARBEARIA", "georgia-bold.ttf", 66, cor::OURO, 1, 540, 898});
  vinheta(im, 0.35f);
  return im;
}

// ============ 2D-2: RISOGRAFIA ============
// Impressão de 3 tintas que se sobrepõem (multiplicam), reticula de pontos no lugar do degradê,
// tinta levemente fora de registro e papel com grão.
inline float reticula(float x, float y, float tom, float celula, float ang) {
  V2 q = girar(V2(x, y), ang) / celula;
  V2 f(q.x - std::floor(q.x) - 0.5f, q.y - std::floor(q.y) - 0.5f);
  float d = len(f) * celula, r = std::sqrt(clamp01(tom)) * celula * 0.72f;
  return clamp01(0.5f + (r - d));
}
inline Imagem cenaRiso(float t) {
  Imagem im;
  im.pinta([](float x, float y, C3) { return papel(hex(0xf2eadc), x, y, 3, 0.7f); });
  Mascara Y, R, D;  // tintas: amarelo-ouro, terracota, marrom escuro
  auto tinta = [](Mascara& alvo, const Mascara& forma, auto tom, float cel, float ang) {
    for (int y = 0; y < alvo.h; y++)
      for (int x = 0; x < alvo.w; x++) {
        size_t i = (size_t)y * alvo.w + x; float c = forma.a[i]; if (c <= 0) continue;
        float k = c * reticula(x + 0.5f, y + 0.5f, tom(x + 0.5f, y + 0.5f), cel, ang);
        alvo.a[i] = std::max(alvo.a[i], k);
      }
  };
  auto solido = [](float, float) { return 1.f; };
  // sol terracota atrás da cadeira, desmanchando em pontos embaixo
  { Mascara m; m.soma(circulo({540, 880}, 400)); tinta(R, m, [](float, float y) { return 1 - 0.8f * suave(760, 1290, y); }, 13, 0.26f); }
  // facho de luz da luminária (amarelo, em pontos)
  float bal = std::sin(t * 1.2f) * 0.03f;
  V2 lamp = V2(540, 0) + girar(V2(0, 300), bal);
  { Mascara m; m.soma(poligono({lamp + V2(-90, 30), lamp + V2(90, 30), {930, 1440}, {150, 1440}})); tinta(Y, m, [&](float, float y) { return 0.95f - 0.75f * suave(lamp.y, 1440, y); }, 11, 1.3f); }
  // chão
  { Mascara m; m.soma(ret(0, 1430, W, H)); tinta(D, m, [](float, float y) { return 0.6f * (1 - suave(1430, 1590, y)); }, 12, 0.78f); }
  { Mascara m; m.soma(ret(50, 1424, 1030, 1434)); tinta(D, m, solido, 12, 0); }
  // sombra da cadeira no chão
  { Mascara m; m.soma(elipse({600, 1462}, 290, 42)); tinta(D, m, [](float, float) { return 0.75f; }, 9, 0.78f); }
  // luminária
  { Mascara m; m.soma(traco({540, -10}, lamp, 3.5f)); m.soma(corteDe(elipse(lamp + V2(0, 40), 140, 90), ret(lamp.x - 150, lamp.y - 60, lamp.x + 150, lamp.y + 38))); tinta(D, m, solido, 10, 0); }
  { Mascara m; m.soma(circulo(lamp + V2(0, 40), 34)); tinta(Y, m, solido, 10, 0); }
  // relógio na parede às 15h
  {
    V2 c(185, 560);
    Mascara face; face.soma(circulo(c, 96)); tinta(Y, face, solido, 10, 0);
    Mascara aro; aro.soma(anel(c, 96, 14)).soma(traco(c, c + V2(0, -64), 7)).soma(traco(c, c + V2(52, 0), 7)).soma(circulo(c, 12));
    for (int k = 0; k < 12; k++) { V2 d = girar(V2(0, -78), k * 3.14159f / 6); aro.soma(circulo(c + d, k % 3 == 0 ? 6.f : 3.5f)); }
    tinta(D, aro, solido, 10, 0);
  }
  // vazado: tira a tinta do círculo e do facho em volta da cadeira, como se faz na riso
  {
    Mascara v;
    v.soma(ret(360, 715, 720, 1130, 70)).soma(ret(430, 615, 650, 705, 40)).soma(ret(300, 1130, 780, 1250, 46)).soma(ret(522, 700, 558, 730));
    v.soma(ret(240, 1080, 340, 1124, 22)).soma(ret(740, 1080, 840, 1124, 22));
    v = v.borrada(7);
    for (size_t i = 0; i < v.a.size(); i++) { float k = clamp01(v.a[i] * 3); R.a[i] *= 1 - k; Y.a[i] *= 1 - k; }
  }
  // cadeira de barbeiro (frente)
  {
    Mascara almof;  // estofado terracota sólido
    almof.soma(ret(360, 715, 720, 1130, 70)).soma(ret(430, 615, 650, 705, 40)).soma(ret(300, 1130, 780, 1250, 46));
    tinta(R, almof, solido, 12, 0);
    Mascara vol;  // volume do estofado: reticula escura nas bordas
    vol.soma(ret(360, 715, 720, 1130, 70)).soma(ret(300, 1130, 780, 1250, 46)).soma(ret(430, 615, 650, 705, 40));
    tinta(D, vol, [](float x, float y) { float bx = suave(560, 740, x) * 0.55f, by = suave(1180, 1250, y) * 0.5f, bt = suave(1080, 1130, y) * suave(1150, 1130, y) * 0.6f; return std::max({bx, by, bt}); }, 9, 0.78f);
    Mascara costura; costura.soma(menos(ret(392, 745, 688, 1100, 50), ret(400, 753, 680, 1092, 44)));
    tinta(Y, costura, solido, 8, 0);
    Mascara ferro;
    ferro.soma(ret(522, 705, 558, 725)).soma(ret(240, 1080, 340, 1124, 22)).soma(ret(740, 1080, 840, 1124, 22));
    ferro.soma(ret(274, 1124, 302, 1180)).soma(ret(778, 1124, 806, 1180));
    ferro.soma(ret(512, 1250, 568, 1380)).soma(ret(395, 1376, 685, 1398, 11)).soma(elipse({540, 1440}, 180, 30));
    tinta(D, ferro, solido, 10, 0);
  }
  // compõe as tintas (multiplicação), cada uma um pouco fora do lugar
  const C3 tY = hex(0xf1b43c), tR = hex(0xd24e35), tD = hex(0x2e2620);
  Mascara Yd = Y.deslocada(-3, 2), Dd = D.deslocada(3, -2);
  im.pinta([&](float x, float y, C3 c) {
    size_t i = (size_t)y * W + (size_t)x;
    float irregular = 0.92f + 0.08f * fbm(x * 0.05f, y * 0.05f, 3, 77);
    c = c * mix(C3(1), tY, Yd.a[i] * irregular * 0.92f);
    c = c * mix(C3(1), tR, R.a[i] * irregular * 0.95f);
    c = c * mix(C3(1), tD, Dd.a[i] * irregular * 0.96f);
    return c;
  });
  texto({"Cada horário vazio", "inter-bold.ttf", 74, 0x2e2620, 1, 540, 1600});
  texto({"é dinheiro parado.", "inter-bold.ttf", 74, 0xc9452e, 1, 540, 1692});
  texto({"O FIO ENCHE A AGENDA PRA VOCÊ", "inter-bold.ttf", 30, 0x2e2620, 0.85f, 540, 1820});
  return im;
}

// ============ 2D-3: LUZ DE CINEMA ============
// Formas planas, mas com luz de verdade: facho do luar com poeira, brilho do celular que vaza na parede
// (bloom), vinheta e grão de filme.
inline Imagem cenaCinema(float t) {
  Imagem im;
  im.pinta([](float x, float y, C3) { return mix(hex(0x1b1620), hex(0x2c212b), suave(0, 1700, y)) * (0.96f + 0.06f * fbm(x * 0.004f, y * 0.004f, 3, 2)); });
  // janela
  { Mascara m; m.soma(ret(140, 220, 570, 810, 8)); im.preenche(m, hex(0x1a1216)); }
  {
    Mascara vid; vid.soma(ret(162, 242, 548, 788, 4));
    im.preenche(vid, [](float, float y) { return mix(hex(0x1f2846), hex(0x3c3a5e), suave(242, 788, y)); });
    Mascara est; for (int i = 0; i < 26; i++) est.soma(circulo({170 + hash(i, 4, 9) * 370, 250 + hash(i, 5, 9) * 520}, 1.2f + hash(i, 6, 9) * 1.6f), 0.5f + 0.5f * std::sin(t * 2 + i));
    est.vezes(vid); im.somaLuz(est, hex(0xe8e4ff) * 0.9f);
    V2 lua(452, 345);
    Mascara halo; halo.soma(circulo(lua, 150)); halo.vezes(vid); halo.campo([&](float x, float y) { float d = len(V2(x, y) - lua); return std::exp(-d * d / (2 * 70.f * 70.f)); });
    im.somaLuz(halo, hex(0xcfd8ff) * 0.35f);
    Mascara lm; lm.soma(circulo(lua, 44)); lm.vezes(vid); im.preenche(lm, hex(0xf4f1e6));
    Mascara barras; barras.soma(ret(347, 242, 363, 788)).soma(ret(162, 507, 548, 523)); im.preenche(barras, hex(0x1a1216));
  }
  // cama
  { Mascara m; m.soma(ret(80, 1010, 780, 1330, 34)); im.preenche(m, [](float x, float y) { return mix(hex(0x4a2e26), hex(0x2c1c18), suave(1010, 1330, y)) * (0.92f + 0.12f * ruido(x * 0.6f, y * 0.01f, 5)); }); }
  { Mascara r; for (float x = 150; x < 760; x += 90) r.soma(ret(x, 1040, x + 6, 1320)); im.preenche(r, hex(0x1e1410), 0.6f); }
  { Mascara m; m.soma(ret(60, 1290, 805, 1540, 26)); im.preenche(m, [](float, float y) { return mix(hex(0xb8a898), hex(0x5e5048), suave(1290, 1540, y)); }); }
  { Mascara m; m.soma(elipse({270, 1292}, 165, 58)); im.preenche(m, [](float, float y) { return mix(hex(0xe2d6c8), hex(0x9a8c80), suave(1240, 1350, y)); }); }
  // pessoa dormindo
  {
    V2 cab(300, 1247);
    Mascara rosto; rosto.soma(circulo(cab, 64)); im.preenche(rosto, [&](float x, float y) { return mix(hex(0xb57a52), hex(0x7a4a30), suave(-60, 70, (x - cab.x) * 0.4f + (y - cab.y))); });
    Mascara cabelo; cabelo.soma(corteDe(elipse(cab + V2(-6, -18), 70, 56), ret(cab.x - 90, cab.y - 90, cab.x + 90, cab.y - 6)));
    cabelo.soma(elipse(cab + V2(-44, -2), 22, 40, 0.3f));
    im.preenche(cabelo, hex(0x241612));
    Mascara olho; olho.soma(traco(cab + V2(16, 6), cab + V2(42, 2), 3.2f)); im.preenche(olho, hex(0x2a1810));
    Mascara orelha; orelha.soma(circulo(cab + V2(-30, 10), 12)); im.preenche(orelha, hex(0x8f5a3c));
  }
  // cobertor terracota com dobras
  {
    float resp = std::sin(t * 1.3f) * 4;  // respiração
    Mascara m; m.soma(ret(60, 1335, 805, 1700, 30)).soma(elipse({520, 1355 - resp}, 300, 95 + resp)).soma(elipse({250, 1360}, 150, 50));
    im.sombra(m, V2(0, -10), 18, 0.5f);
    im.preenche(m, [&](float x, float y) {
      float dobra = 0.5f + 0.5f * std::sin(x * 0.018f + std::sin(y * 0.01f) * 2.2f);
      C3 c = mix(hex(0xa83f2f), hex(0x5c1f18), suave(1280, 1700, y));
      return c * (0.85f + 0.22f * dobra);
    });
    Mascara dobras;
    dobras.soma(traco({330, 1440}, {420, 1690}, 5)).soma(traco({560, 1420}, {530, 1690}, 6)).soma(traco({690, 1450}, {740, 1680}, 5)).soma(traco({170, 1470}, {220, 1690}, 4)).soma(traco({450, 1400}, {470, 1520}, 4));
    dobras.vezes(m);
    im.sombra(dobras, V2(0, 0), 9, 0.55f, hex(0x2a0c08));
    Mascara emb = m.deslocada(0, 16), borda = m;
    for (size_t i = 0; i < borda.a.size(); i++) borda.a[i] = std::max(0.f, m.a[i] - emb.a[i]);
    borda = borda.borrada(5);
    im.somaLuz(borda, hex(0xc8a0a0) * 0.35f);
  }
  // criado-mudo
  { Mascara m; m.soma(ret(830, 1235, 1040, 1700, 10)); im.preenche(m, [](float x, float y) { return mix(hex(0x3b2a24), hex(0x221714), suave(1235, 1700, y)) * (0.93f + 0.1f * ruido(x * 0.02f, y * 0.5f, 7)); }); }
  { Mascara m; m.soma(ret(808, 1214, 1062, 1246, 8)); im.preenche(m, hex(0x4e3830)); }
  { Mascara m; m.soma(ret(850, 1420, 1020, 1428, 3)); im.preenche(m, hex(0x1a1210)); Mascara k; k.soma(circulo({935, 1470}, 10)); im.preenche(k, hex(0x7a5a40)); }
  // relógio digital
  { Mascara m; m.soma(ret(838, 1158, 932, 1216, 10)); im.preenche(m, hex(0x3a2c28)); Mascara n; n.soma(ret(842, 1162, 928, 1212, 8)); im.preenche(n, hex(0x0e0a0b)); }
  // celular em pé, tela acesa
  float onda = 0.85f + 0.15f * std::sin(t * 3.0f);
  V2 cel(990, 1120);
  { Mascara m; m.soma(caixa(cel, {50, 96}, 14)); im.preenche(m, hex(0x0e0b0c)); }
  { Mascara m; m.soma(caixa(cel, {43, 88}, 10)); im.preenche(m, [&](float, float y) { return mix(hex(0xfff3e0), hex(0xf6d9b0), suave(cel.y - 88, cel.y + 88, y)) * 1.5f; });
    Mascara topo; topo.soma(caixa(cel + V2(0, -62), {43, 26}, 10)); topo.corta(ret(cel.x - 43, cel.y - 62, cel.x + 43, cel.y - 30)); topo.soma(ret(cel.x - 43, cel.y - 62, cel.x + 43, cel.y - 50));
    im.preenche(topo, hex(cor::TERRACOTA) * 1.3f);
    Mascara linhas; for (int k = 0; k < 4; k++) linhas.soma(ret(cel.x - 34, cel.y - 34 + k * 30, cel.x + 34, cel.y - 14 + k * 30, 5));
    im.preenche(linhas, hex(0xffffff) * 1.7f); }
  // brilho do celular: luz que vaza na parede, no criado-mudo e no rosto
  im.pinta([&](float x, float y, C3 c) {
    float d = len(V2(x, y) - cel);
    return c + hex(0xffd9a8) * (0.55f * onda * std::exp(-d * d / (2 * 140.f * 140.f)) + 0.12f * onda * std::exp(-d * d / (2 * 480.f * 480.f)));
  });
  im.pinta([&](float x, float y, C3 c) { float d = len(V2(x, y) - V2(885, 1187)); return c + hex(0xff3020) * (0.18f * std::exp(-d * d / (2 * 50.f * 50.f))); });
  // facho de luar entrando pela janela, com a sombra da barra e poeira
  {
    Mascara f; f.soma(poligono({{162, 242}, {548, 242}, {1010, 1180}, {1010, 1720}, {600, 1720}, {162, 788}}));
    f.corta(poligono({{347, 242}, {363, 242}, {840, 1180}, {820, 1180}}));
    f.corta(poligono({{162, 507}, {548, 507}, {1000, 1430}, {610, 1430}, {162, 523}}));
    f.campo([](float x, float y) { float k = (x - 160) * 0.35f + (y - 240) * 0.9f; return 0.9f * std::exp(-k / 1100.f); });
    f = f.borrada(22);
    im.somaLuz(f, hex(0x9fb0e0) * 0.16f);
    Mascara po;
    for (int i = 0; i < 140; i++) {
      float u = hash(i, 1, 41), v = hash(i, 2, 41);
      V2 p = V2(170, 250) + V2(440, 0) * u + V2(430, 900) * v + V2(std::sin(t * 0.7f + i) * 14, std::fmod(t * 9 + i * 13, 40.f));
      po.soma(circulo(p, 1 + hash(i, 3, 41) * 2.2f), 0.4f + 0.6f * hash(i, 4, 41));
    }
    po.vezes(f.borrada(4));
    po = po.borrada(1.2f);
    im.somaLuz(po, hex(0xdfe6ff) * 2.2f);
  }
  // chão
  { Mascara m; m.soma(ret(0, 1700, W, H)); im.preenche(m, [](float, float y) { return mix(hex(0x1a1418), hex(0x0e0b0d), suave(1700, 1920, y)); }); }
  // notificação acima do celular
  {
    float sobe = std::sin(t * 1.5f) * 5;
    V2 c(705, 930 + sobe);
    Mascara m; m.soma(caixa(c, {320, 74}, 30)); im.sombra(m, V2(0, 18), 26, 0.7f);
    im.preenche(m, hex(0xf6efe6) * 0.92f);
    Mascara ic; ic.soma(caixa(c + V2(-258, 0), {38, 38}, 12)); im.preenche(ic, hex(cor::TERRACOTA));
    Mascara lc; laco(lc, c + V2(-258, 0), 24); im.preenche(lc, hex(cor::CREME));
    Mascara seta; seta.soma(poligono({c + V2(200, 72), c + V2(240, 72), c + V2(240, 108)})); im.preenche(seta, hex(0xf6efe6) * 0.92f);
    texto({"Novo agendamento", "inter-bold.ttf", 34, cor::TINTA, 1, c.x - 200, c.y - 44, 'l'});
    texto({"Diego · corte · amanhã 9h", "inter-regular.ttf", 32, 0x5a4a40, 1, c.x - 200, c.y + 2, 'l'});
  }
  brilho(im, 0.6f, 40, 0.7f);
  vinheta(im, 0.55f, 0.7f);
  texto({"02:00", "inter-bold.ttf", 34, 0xff4a30, 1, 885, 1170});
  texto({"02:00. Você dormindo.", "inter-bold.ttf", 62, cor::CREME, 1, 540, 1745, 'c', 0, 0, 4, 0, 0.6f});
  texto({"E o cliente marcou sozinho.", "inter-bold.ttf", 62, cor::OURO, 1, 540, 1825, 'c', 0, 0, 4, 0, 0.6f});
  return im;
}

// Tela do app (textura do celular do modelo 3D-3). Tamanho próprio, não 1080x1920.
inline Imagem telaAgenda() {
  const int w = 600, h = 1240;
  Imagem im(w, h, hex(cor::CREME));
  { Mascara m(w, h); m.soma(ret(0, 0, w, 300)); im.preenche(m, [](float, float y) { return mix(hex(cor::TERRACOTA), hex(0xa8442f), y / 300); }); }
  { Mascara m(w, h); m.soma(caixa({300, 44}, {80, 20}, 20)); im.preenche(m, hex(0x0e0b0c)); }
  struct Slot { const char* hora; const char* nome; const char* serv; bool livre; };
  Slot s[] = {{"08:00", "Livre", "", true}, {"09:00", "Diego", "Corte", false}, {"10:00", "Marcos", "Barba", false},
              {"11:00", "Rafael", "Corte + barba", false}, {"14:00", "João", "Corte", false}, {"15:00", "Bruno", "Corte", false}};
  for (int i = 0; i < 6; i++) {
    float y = 340 + i * 145;
    Mascara m(w, h); m.soma(ret(36, y, 564, y + 122, 26)); im.sombra(m, V2(0, 6), 8, 0.25f, hex(0x6a5040));
    im.preenche(m, s[i].livre ? hex(0xf0e6d8) : hex(0xffffff));
    Mascara b(w, h); b.soma(ret(36, y, 50, y + 122, 6)); im.preenche(b, s[i].livre ? hex(0xcdbfae) : hex(cor::OURO));
    texto({s[i].hora, "inter-bold.ttf", 34, 0x8a7a6c, 1, 76, y + 22, 'l'});
    texto({s[i].nome, "inter-bold.ttf", 40, s[i].livre ? 0xa09080 : cor::TINTA, 1, 210, y + 18, 'l'});
    if (!s[i].livre) texto({s[i].serv, "inter-regular.ttf", 30, 0x7a6a5c, 1, 210, y + 70, 'l'});
  }
  texto({"9:41", "inter-bold.ttf", 28, cor::CREME, 1, 60, 30, 'l'});
  texto({"Hoje", "georgia-bold.ttf", 76, cor::CREME, 1, 50, 120, 'l'});
  texto({"5 clientes marcaram sozinhos", "inter-regular.ttf", 30, cor::CREME, 0.9f, 52, 220, 'l'});
  return im;
}

}  // namespace fio
