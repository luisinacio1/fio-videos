import React from "react";
import { AbsoluteFill } from "remotion";
import { C, F, Laco } from "../base";
import { Cabeca, ELENCO, Figurinha, TINTA, type Boca, type NomeElenco } from "./Personagens";

/**
 * Folhas de referência do estilo "Adesivo" (escolhido pelo dono em 10/12/2026), para mandar à Muse,
 * que faz vídeos mas não consegue assistir aos nossos: 1 = elenco, 2 = expressões, 3 = regras do estilo.
 */

export type PropsGuiaAdesivo = { pagina: number };

function Busto({ nome, boca = "sorriso", largura, fechados = false }: { nome: NomeElenco; boca?: Boca; largura: number; fechados?: boolean }) {
  const p = ELENCO[nome];
  return (
    <svg viewBox="-40 -50 380 540" width={largura} height={(largura * 540) / 380} style={{ overflow: "visible" }}>
      <Figurinha>
        <rect x={112} y={286} width={76} height={90} rx={24} fill={p.cabeca.sombra} stroke={TINTA} strokeWidth={6} />
        <path d="M14 480 C14 392 78 350 150 350 C222 350 286 392 286 480 Z" fill={p.roupa} stroke={TINTA} strokeWidth={6} strokeLinejoin="round" />
        <path d="M190 354 C246 368 286 410 286 480 L214 480 C222 430 214 386 190 354 Z" fill="#000" opacity={0.16} />
        {p.papel === "barbeiro" && <path d="M86 392 Q150 412 214 392 L222 480 L78 480 Z" fill={C.acento} stroke={TINTA} strokeWidth={5} strokeLinejoin="round" />}
        <Cabeca {...p.cabeca} boca={boca} olhar={[0, 2]} olhos={fechados ? "fechados" : "abertos"} />
      </Figurinha>
    </svg>
  );
}

function Titulo({ rotulo, titulo, texto }: { rotulo: string; titulo: string; texto: string }) {
  return (
    <div style={{ position: "absolute", left: 70, right: 70, top: 64 }}>
      <div style={{ fontFamily: F.sans, fontWeight: 800, fontSize: 32, color: C.acento, letterSpacing: "0.08em" }}>{rotulo}</div>
      <div style={{ fontFamily: F.serif, fontWeight: 700, fontSize: 92, color: C.texto, lineHeight: 1.05, marginTop: 6 }}>{titulo}</div>
      <div style={{ fontFamily: F.sans, fontWeight: 500, fontSize: 34, color: C.texto2, lineHeight: 1.3, marginTop: 12 }}>{texto}</div>
    </div>
  );
}

const NOME: React.CSSProperties = { fontFamily: F.sans, fontWeight: 800, fontSize: 32, color: C.texto, textAlign: "center", marginTop: 4 };
const PAPEL: React.CSSProperties = { fontFamily: F.sans, fontWeight: 600, fontSize: 26, color: C.texto2, textAlign: "center" };

function Elenco() {
  const nomes = Object.keys(ELENCO) as NomeElenco[];
  return (
    <>
      <Titulo rotulo="ESTILO ADESIVO · 1 DE 3" titulo="O elenco" texto="Os mesmos 7 personagens em todos os vídeos. Mesma cara, mesma roupa, mesmo jeito." />
      <div style={{ position: "absolute", left: 30, right: 30, top: 380, display: "flex", flexWrap: "wrap", justifyContent: "center", rowGap: 30 }}>
        {nomes.map((n) => (
          <div key={n} style={{ width: 340, display: "flex", flexDirection: "column", alignItems: "center" }}>
            <Busto nome={n} largura={250} />
            <div style={NOME}>{ELENCO[n].nome}</div>
            <div style={PAPEL}>{ELENCO[n].papel}</div>
          </div>
        ))}
      </div>
    </>
  );
}

function Expressoes() {
  const exps: { boca: Boca; rotulo: string; fechados?: boolean }[] = [
    { boca: "neutra", rotulo: "Neutro" },
    { boca: "sorriso", rotulo: "Feliz" },
    { boca: "aberta", rotulo: "Surpreso" },
    { boca: "torta", rotulo: "Preocupado" },
  ];
  return (
    <>
      <Titulo rotulo="ESTILO ADESIVO · 2 DE 3" titulo="Expressões" texto="A cara muda junto com a fala: surpresa no gancho, preocupação no problema, alegria na solução." />
      {(["rafa", "matheus", "bia"] as NomeElenco[]).map((n, linha) => (
        <div key={n} style={{ position: "absolute", left: 20, right: 20, top: 400 + linha * 490, display: "flex", justifyContent: "space-around" }}>
          {exps.map((e) => (
            <div key={e.rotulo} style={{ display: "flex", flexDirection: "column", alignItems: "center" }}>
              <Busto nome={n} boca={e.boca} largura={230} fechados={e.fechados} />
              <div style={{ ...PAPEL, fontWeight: 700 }}>{e.rotulo}</div>
            </div>
          ))}
        </div>
      ))}
    </>
  );
}

const CORES: { cor: string; nome: string }[] = [
  { cor: C.acento, nome: "Terracota #b0513a" },
  { cor: C.fundo, nome: "Creme #faf8f5" },
  { cor: C.escuro, nome: "Escuro #1a1511" },
  { cor: "#f2c063", nome: "Dourado #f2c063" },
];

function Regras() {
  const regras = [
    "Contorno escuro e grosso em tudo do personagem (#1a1511).",
    "Borda branca por fora do personagem inteiro, como figurinha.",
    "Cores lisas. Sombra chapada só de um lado do rosto e da roupa.",
    "Olhos brancos com contorno, pupila preta e um ponto de brilho.",
    "Cenário sem contorno e mais apagado: o personagem é o que salta.",
    "Legenda: palavra dita numa pílula dourada, uma por vez.",
    "Palavra de destaque com marca-texto terracota.",
    "Toda peça fecha com o laço do Fio, o nome e a chamada.",
  ];
  return (
    <>
      <Titulo rotulo="ESTILO ADESIVO · 3 DE 3" titulo="Regras do estilo" texto="Use estas regras em todo vídeo, story e carrossel do Fio." />
      <div style={{ position: "absolute", left: 70, right: 70, top: 380, display: "flex", flexDirection: "column", gap: 18 }}>
        {regras.map((r, i) => (
          <div key={i} style={{ display: "flex", gap: 20, alignItems: "flex-start" }}>
            <div style={{ flexShrink: 0, width: 54, height: 54, borderRadius: 99, background: C.acento, color: "#fff", fontFamily: F.sans, fontWeight: 800, fontSize: 30, display: "flex", alignItems: "center", justifyContent: "center", border: `4px solid ${TINTA}` }}>{i + 1}</div>
            <div style={{ fontFamily: F.sans, fontWeight: 600, fontSize: 34, lineHeight: 1.25, color: C.texto, paddingTop: 6 }}>{r}</div>
          </div>
        ))}
      </div>
      {/* cores */}
      <div style={{ position: "absolute", left: 70, right: 70, top: 1250, display: "flex", justifyContent: "space-between" }}>
        {CORES.map((c) => (
          <div key={c.nome} style={{ width: 220, display: "flex", flexDirection: "column", alignItems: "center", gap: 8 }}>
            <div style={{ width: 150, height: 110, borderRadius: 22, background: c.cor, border: `5px solid ${TINTA}` }} />
            <div style={{ fontFamily: F.sans, fontWeight: 700, fontSize: 24, color: C.texto2, textAlign: "center" }}>{c.nome}</div>
          </div>
        ))}
      </div>
      {/* legenda e marca-texto de exemplo */}
      <div style={{ position: "absolute", left: 40, right: 40, top: 1490, borderRadius: 36, background: C.escuro, padding: "40px 40px 44px", border: `5px solid ${TINTA}` }}>
        <div style={{ fontFamily: F.serif, fontWeight: 700, fontSize: 70, lineHeight: 1.15, color: "#f3ece4" }}>
          Não é só o{" "}
          <span style={{ background: "#e0734f", color: C.escuro, fontStyle: "italic", borderRadius: 14, padding: "0 12px" }}>seu</span> barbeiro.
        </div>
        <div style={{ marginTop: 30, display: "flex", gap: 10, alignItems: "center" }}>
          <span style={{ fontFamily: F.sans, fontWeight: 900, fontSize: 64, color: "#fff", textShadow: `0 0 0 ${TINTA}, 3px 3px 0 ${TINTA}, -3px -3px 0 ${TINTA}, 3px -3px 0 ${TINTA}, -3px 3px 0 ${TINTA}` }}>a</span>
          <span style={{ fontFamily: F.sans, fontWeight: 900, fontSize: 64, color: C.escuro, background: "#f2c063", borderRadius: 18, padding: "0 16px 4px", boxShadow: `0 0 0 4px ${TINTA}` }}>agenda</span>
          <span style={{ fontFamily: F.sans, fontWeight: 900, fontSize: 64, color: "#fff", textShadow: `3px 3px 0 ${TINTA}, -3px -3px 0 ${TINTA}, 3px -3px 0 ${TINTA}, -3px 3px 0 ${TINTA}` }}>cheia</span>
          <div style={{ marginLeft: "auto" }}>
            <Laco tamanho={120} cor={C.acento} espessura={3} />
          </div>
        </div>
      </div>
    </>
  );
}

export function GuiaAdesivo({ pagina }: PropsGuiaAdesivo) {
  return (
    <AbsoluteFill style={{ background: C.fundo }}>
      <AbsoluteFill style={{ background: "radial-gradient(1100px 900px at 85% 0%, rgba(176,81,58,0.10), transparent 60%)" }} />
      {pagina === 1 ? <Elenco /> : pagina === 2 ? <Expressoes /> : <Regras />}
    </AbsoluteFill>
  );
}
