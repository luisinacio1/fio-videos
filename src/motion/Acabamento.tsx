import React from "react";
import { AbsoluteFill } from "remotion";

/**
 * Acabamento por cima de todas as cenas (tira a cara de "vetor chapado"):
 * luz quente vindo do alto, vinheta nas bordas e grão de filme que muda a cada 2 quadros.
 * Fica abaixo da legenda, para a legenda continuar nítida.
 */
export function Acabamento({ f }: { f: number }) {
  return (
    <AbsoluteFill style={{ pointerEvents: "none" }}>
      {/* luz quente vinda do alto (clareia de leve, como uma janela fora do quadro) */}
      <AbsoluteFill style={{ background: "radial-gradient(1300px 1000px at 30% -8%, rgba(255,214,160,0.16), transparent 62%)", mixBlendMode: "soft-light" }} />
      {/* vinheta: as bordas escurecem e o olho vai para o meio */}
      <AbsoluteFill style={{ background: "radial-gradient(130% 95% at 50% 46%, transparent 58%, rgba(20,12,8,0.32) 100%)" }} />
      {/* grão de filme */}
      <svg width={1080} height={1920} style={{ position: "absolute", inset: 0, opacity: 0.09, mixBlendMode: "overlay" }}>
        <filter id="acabamentoGrao">
          <feTurbulence type="fractalNoise" baseFrequency="0.85" numOctaves={2} seed={Math.floor(f / 2) % 12} stitchTiles="stitch" />
          <feColorMatrix type="saturate" values="0" />
        </filter>
        <rect width="100%" height="100%" filter="url(#acabamentoGrao)" />
      </svg>
    </AbsoluteFill>
  );
}
