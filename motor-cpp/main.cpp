// fio: desenha um quadro de uma cena e grava em PPM + o filtro de textos para o FFmpeg.
//   fio <cena> --saida=saida/x.ppm [--t=0] [--aa=2] [--tex=saida/tela-final.ppm]
// Cenas: papel, riso, cinema (2D) ; argila, diorama, estudio (3D) ; tela (textura do celular)
#include <chrono>
#include <cstring>

#include "cenas2d.hpp"
#include "cenas3d.hpp"

using namespace fio;

static std::string arg(int argc, char** argv, const char* nome, const char* padrao) {
  std::string k = std::string("--") + nome + "=";
  for (int i = 2; i < argc; i++) if (std::strncmp(argv[i], k.c_str(), k.size()) == 0) return argv[i] + k.size();
  return padrao;
}

// Texto preso a um ponto 3D (o FFmpeg escreve por cima, no lugar onde o ponto aparece na tela)
static void textoEm(const Camera& cam, V3 p, Texto t, float ajusteY = 0) {
  V2 s = cam.projeta(p); t.x = s.x; t.y = s.y - t.tam * 0.62f + ajusteY; texto(t);
}

// Mola: sai de 0, passa um pouco de 1 e volta (o "pop" com sobra)
static float mola(float x) { return x <= 0 ? 0.f : 1 - std::exp(-6.5f * x) * std::cos(12.5f * x); }
static std::string reais(int v) {
  std::string n = std::to_string(v), out; int k = 0;
  for (int i = (int)n.size() - 1; i >= 0; i--) { out.insert(out.begin(), n[i]); if (++k % 3 == 0 && i > 0) out.insert(out.begin(), '.'); }
  return "R$ " + out;
}

// Um quadro do vídeo da argila no tempo t: posição de tudo, câmera e textos
static Imagem quadroArgila(float t, float dur, bool silencio) {
  CenaArgila c; c.t = t;
  const float t0 = 0.15f, tq = 0.75f, alto = 3.2f;  // cadeira cai e amassa ao tocar o pedestal
  if (t < t0) { c.cadY = alto; c.cadSy = 1.1f; }
  else if (t < tq) { float u = (t - t0) / (tq - t0); c.cadY = alto * (1 - u * u); c.cadSy = 1 + 0.12f * u; }
  else { float x = t - tq; c.cadY = 0; c.cadSy = 1 - 0.24f * std::exp(-7 * x) * std::cos(15 * x); }
  for (int i = 0; i < 4; i++) c.escMoeda[i] = mola(t - (1.05f + 0.17f * i));
  c.escPilha = mola(t - 1.85f);
  c.escTag = mola(t - 2.25f);
  float k = suave(0, dur, t);
  float th = 0.36f + 0.32f * k, dist = 7.5f - 0.6f * k;
  V3 alvo(0.1f, 1.13f, 0);
  Camera cam{alvo + norm(V3(std::sin(th) * 0.97f, 0.23f, std::cos(th) * 0.97f)) * dist, alvo, 30}; cam.prepara();
  V3 d = cam.pos - c.tag; c.tagAng = std::atan2(d.x, d.z);
  Imagem im = Render3D<CenaArgila>(c).renderiza(cam, 3, nullptr, 1, silencio);
  vinheta(im, 0.18f);
  float a1 = suave(0.85f, 1.25f, t), a2 = suave(1.0f, 1.4f, t);
  if (a1 > 0) texto({"Quanto custa montar", "georgia-bold.ttf", 76, cor::PRETO, a1, 540, 130 + 30 * (1 - a1)});
  if (a2 > 0) texto({"uma barbearia?", "georgia-bold.ttf", 76, cor::COURO_CLARO, a2, 540, 222 + 30 * (1 - a2)});
  if (c.escTag > 0.3f) {
    float u = clamp01((t - 2.4f) / 1.4f), v = 1 - (1 - u) * (1 - u) * (1 - u);
    int valor = (int)std::round(7500 * v / 10) * 10;
    textoEm(cam, c.tag, {reais(valor), "georgia-bold.ttf", 58 * std::min(c.escTag, 1.15f), cor::PRETO, clamp01((c.escTag - 0.3f) / 0.5f)});
  }
  float a3 = suave(4.3f, 4.8f, t);
  if (a3 > 0) texto({"Cadeira profissional · preço médio", "inter-regular.ttf", 36, 0x5c4032, 0.9f * a3, 540, 1790 + 20 * (1 - a3)});
  return im;
}

int main(int argc, char** argv) {
  if (argc < 2) { std::fprintf(stderr, "uso: fio <cena> --saida=arq.ppm [--t=0] [--aa=2] [--tex=tela.ppm]\n"); return 1; }
  std::string cena = argv[1], saida = arg(argc, argv, "saida", "saida/quadro.ppm");
  float t = std::stof(arg(argc, argv, "t", "0"));
  int aa = std::stoi(arg(argc, argv, "aa", "2"));
  std::string base = saida.substr(0, saida.rfind('.'));
  auto ini = std::chrono::steady_clock::now();

  if (cena == "argila-video") {  // grava q_0000.ppm (+ filtro de textos) para cada quadro
    float dur = std::stof(arg(argc, argv, "dur", "8"));
    int fps = std::stoi(arg(argc, argv, "fps", "30"));
    std::string pasta = arg(argc, argv, "pasta", "saida/argila-video");
    int n = (int)std::lround(dur * fps), de = std::stoi(arg(argc, argv, "de", "0")), ate = std::stoi(arg(argc, argv, "ate", std::to_string(n).c_str()));
    for (int f = de; f < ate && f < n; f++) {
      char nome[256]; std::snprintf(nome, sizeof nome, "%s/q_%04d", pasta.c_str(), f);
      std::string b = nome;
      if (FILE* e = std::fopen((b + ".png").c_str(), "rb")) { std::fclose(e); continue; }  // já feito
      auto q0 = std::chrono::steady_clock::now();
      textos().clear();
      Imagem im = quadroArgila(f / (float)fps, dur, true);
      salvaPPM(im, b + ".ppm", 0.02f, f + 1, true);
      salvaFiltro(b);
      std::fprintf(stderr, "quadro %d/%d: %.1f s\n", f + 1, n, std::chrono::duration<double>(std::chrono::steady_clock::now() - q0).count());
    }
    return 0;
  }
  if (cena == "papel") salvaPPM(cenaPapel(t), saida, 0.035f);
  else if (cena == "riso") salvaPPM(cenaRiso(t), saida, 0.05f);
  else if (cena == "cinema") salvaPPM(cenaCinema(t), saida, 0.045f);
  else if (cena == "tela") salvaPPM(telaAgenda(), saida, 0.0f);
  else if (cena == "argila") {
    CenaArgila c; c.t = t;
    V3 alvoA(0.1f, 1.13f, 0); Camera cam{alvoA + norm(V3(0.51f, 0.23f, 0.83f)) * 7.0f, alvoA, 30}; cam.prepara();
    V3 d = cam.pos - c.tag; c.tagAng = std::atan2(d.x, d.z);
    Imagem im = Render3D<CenaArgila>(c).renderiza(cam, aa);
    vinheta(im, 0.18f);
    salvaPPM(im, saida, 0.02f, 1, true);
    texto({"Quanto custa montar", "georgia-bold.ttf", 76, cor::PRETO, 1, 540, 130});
    texto({"uma barbearia?", "georgia-bold.ttf", 76, cor::COURO_CLARO, 1, 540, 222});
    textoEm(cam, c.tag, {"R$ 7.500", "georgia-bold.ttf", 58, cor::PRETO, 1});
    texto({"Cadeira profissional · preço médio", "inter-regular.ttf", 36, 0x5c4032, 0.9f, 540, 1790});
  } else if (cena == "diorama") {
    CenaDiorama c; c.t = t;
    V3 alvo(0, 0.62f, -0.12f), dir = norm(V3(1.0f, 0.95f, 1.12f));
    Camera cam{alvo + dir * 14.5f, alvo, 29}; cam.prepara();
    Imagem im = Render3D<CenaDiorama>(c).renderiza(cam, aa);
    miniatura(im, cam.projeta(V3(0, 0.6f, 0)).y, 150, 380, 14);
    // cartão de preços (2D por cima do 3D)
    Mascara m; m.soma(ret(140, 1450, 940, 1800, 36)); im.sombra(m, V2(0, 20), 26, 0.6f);
    im.preenche(m, hex(0x1a1511), 0.88f);
    Mascara l; l.soma(ret(190, 1566, 890, 1569)); im.preenche(l, hex(0x5a4a40));
    vinheta(im, 0.3f);
    salvaPPM(im, saida, 0.025f, 1, true);
    texto({"Quanto custa", "georgia-bold.ttf", 76, cor::CREME, 1, 540, 120});
    texto({"montar 3 cadeiras?", "georgia-bold.ttf", 76, cor::OURO, 1, 540, 212});
    texto({"TOTAL", "inter-bold.ttf", 30, 0xb8a898, 1, 190, 1490, 'l'});
    texto({"R$ 22.300", "georgia-bold.ttf", 64, cor::OURO, 1, 890, 1478, 'r'});
    texto({"3 cadeiras", "inter-regular.ttf", 36, cor::CREME, 1, 190, 1598, 'l'});
    texto({"R$ 7.500", "inter-bold.ttf", 36, cor::CREME, 1, 890, 1598, 'r'});
    texto({"Hidráulica", "inter-regular.ttf", 36, cor::CREME, 1, 190, 1650, 'l'});
    texto({"R$ 1.500", "inter-bold.ttf", 36, cor::CREME, 1, 890, 1650, 'r'});
    texto({"Elétrica e luz", "inter-regular.ttf", 36, cor::CREME, 1, 190, 1702, 'l'});
    texto({"R$ 4.500", "inter-bold.ttf", 36, cor::CREME, 1, 890, 1702, 'r'});
  } else if (cena == "estudio") {
    Imagem tela = lePPM(arg(argc, argv, "tex", "saida/tela-final.ppm"));
    CenaEstudio c; c.t = t; c.tela = &tela;
    V3 alvoE(0, 1.2f, 0); Camera cam{alvoE + norm(V3(0.15f, 0.08f, 1.0f)) * 5.1f, alvoE, 33}; cam.prepara();
    Imagem im = Render3D<CenaEstudio>(c).renderiza(cam, aa);
    brilho(im, 1.1f, 30, 0.35f);
    vinheta(im, 0.35f);
    salvaPPM(im, saida, 0.025f, 1, true);
    texto({"Agenda cheia", "georgia-bold.ttf", 92, cor::CREME, 1, 540, 120});
    texto({"sem responder ninguém.", "inter-bold.ttf", 54, cor::OURO, 1, 540, 236});
    texto({"agendafio.com.br", "inter-bold.ttf", 34, cor::CREME, 0.75f, 540, 1820});
  } else { std::fprintf(stderr, "cena desconhecida: %s\n", cena.c_str()); return 1; }

  salvaFiltro(base);
  double s = std::chrono::duration<double>(std::chrono::steady_clock::now() - ini).count();
  std::fprintf(stderr, "%s: %.1f s\n", cena.c_str(), s);
  return 0;
}
