import React, { useId } from "react";
import { AbsoluteFill } from "remotion";
import { C, F } from "../base";

/**
 * 5 modelos de personagem para o dono escolher (proposta, ainda não usada nos vídeos).
 * Cada modelo desenha o mesmo elenco (Rafa, o barbeiro, e Matheus, o cliente) num quadro de 500 × 640,
 * com 3 expressões: neutro, feliz e surpreso.
 */

type Exp = "neutro" | "feliz" | "surpreso";
type Pessoa = {
  pele: string;
  sombra: string;
  labio: string;
  cabelo: "curto" | "baguncado";
  corCabelo: string;
  barba?: string;
  roupa: string;
  sombraRoupa: string;
  avental: boolean;
  formato: "largo" | "fino";
};
type PM = { p: Pessoa; e: Exp };

const RAFA: Pessoa = { pele: "#a86c4a", sombra: "#8a5537", labio: "#7a3f2c", cabelo: "curto", corCabelo: "#1f1612", barba: "#2a1c15", roupa: "#1f1b17", sombraRoupa: "#2e2823", avental: true, formato: "largo" };
const MATHEUS: Pessoa = { pele: "#e2b38f", sombra: "#c99474", labio: "#b8705a", cabelo: "baguncado", corCabelo: "#5b3a26", roupa: "#e8b04a", sombraRoupa: "#d9a03d", avental: false, formato: "fino" };

const ESCURO = "#1a1511";
const BOCA = "#4a2a20";
const LINGUA = "#c8604f";
const CLARO_NA_BARBA = "#f0d9c8";
const RUBOR = "#e0734f";
const uid = () => useId().replace(/[^a-zA-Z0-9]/g, "");

// ---------- 1. Fofo: cabeça grande e redonda, olhos grandes e brilhantes, sem contorno ----------

function Fofo({ p, e }: PM) {
  const id = uid();
  const sob = e === "surpreso" ? -14 : 0;
  return (
    <g>
      <defs>
        <radialGradient id={`f${id}`} cx="0.38" cy="0.3" r="0.78">
          <stop offset="0.5" stopColor={p.pele} />
          <stop offset="1" stopColor={p.sombra} />
        </radialGradient>
      </defs>
      <path d="M110 640 C110 530 170 480 250 480 C330 480 390 530 390 640 Z" fill={p.roupa} />
      {p.avental && <path d="M180 530 Q250 552 320 530 L326 640 L174 640 Z" fill={C.acento} />}
      <rect x={215} y={420} width={70} height={80} rx={20} fill={p.sombra} />
      <circle cx={92} cy={300} r={28} fill={p.sombra} />
      <circle cx={408} cy={300} r={28} fill={p.sombra} />
      <circle cx={250} cy={280} r={165} fill={`url(#f${id})`} />
      {p.barba && <path d="M96 310 C110 410 180 448 250 448 C320 448 390 410 404 310 C372 372 330 384 250 384 C170 384 128 372 96 310 Z" fill={p.barba} />}
      <path d="M88 275 C80 150 160 100 250 100 C340 100 420 150 412 275 C385 205 330 178 250 178 C170 178 115 205 88 275 Z" fill={p.corCabelo} />
      {p.cabelo === "curto" && <path d="M235 108 C240 80 262 72 282 84 C266 88 258 98 256 112 Z" fill={p.corCabelo} />}
      {p.cabelo === "baguncado" && <path d="M100 230 L92 170 L135 190 L140 128 L180 160 L200 100 L232 148 L262 92 L285 146 L322 104 L330 160 L372 136 L366 192 L410 178 L398 236 Z" fill={p.corCabelo} />}
      <path d="M150 130 C180 112 214 106 246 108" stroke="#fff" strokeOpacity={0.22} strokeWidth={10} strokeLinecap="round" fill="none" />
      <ellipse cx={150} cy={350} rx={30} ry={17} fill={RUBOR} opacity={0.33} />
      <ellipse cx={350} cy={350} rx={30} ry={17} fill={RUBOR} opacity={0.33} />
      <g transform={`translate(0 ${sob})`} stroke={p.corCabelo} strokeWidth={9} strokeLinecap="round" fill="none">
        <path d="M168 248 Q190 238 212 248" />
        <path d="M288 248 Q310 238 332 248" />
      </g>
      {[190, 310].map((x) =>
        e === "feliz" ? (
          <path key={x} d={`M${x - 20} 304 Q${x} 280 ${x + 20} 304`} stroke={ESCURO} strokeWidth={9} strokeLinecap="round" fill="none" />
        ) : (
          <g key={x}>
            <ellipse cx={x} cy={300} rx={e === "surpreso" ? 22 : 19} ry={e === "surpreso" ? 31 : 26} fill={ESCURO} />
            <circle cx={x + 7} cy={289} r={8} fill="#fff" />
            <circle cx={x - 6} cy={311} r={4} fill="#fff" opacity={0.85} />
          </g>
        ),
      )}
      {e === "neutro" && <path d="M236 372 Q250 380 264 372" stroke={p.barba ? CLARO_NA_BARBA : BOCA} strokeWidth={7} strokeLinecap="round" fill="none" />}
      {e === "feliz" && (
        <>
          <path d="M222 362 Q250 402 278 362 Z" fill={BOCA} stroke={p.barba ? CLARO_NA_BARBA : "none"} strokeWidth={4} strokeLinejoin="round" />
          <ellipse cx={250} cy={386} rx={12} ry={6} fill={LINGUA} />
        </>
      )}
      {e === "surpreso" && <ellipse cx={250} cy={380} rx={11} ry={14} fill={BOCA} stroke={p.barba ? CLARO_NA_BARBA : "none"} strokeWidth={4} />}
    </g>
  );
}

// ---------- 2. Adesivo: contorno grosso, cores chapadas e uma borda branca em volta, como figurinha ----------

function Adesivo({ p, e }: PM) {
  const id = uid();
  const sob = e === "surpreso" ? -14 : 0;
  const pecas = (sil: boolean) => {
    const cor = (c: string) => (sil ? "#fff" : c);
    return (
      <g stroke={sil ? "#fff" : ESCURO} strokeWidth={sil ? 34 : 7} strokeLinejoin="round" strokeLinecap="round">
        <path d="M90 640 C90 510 160 450 250 450 C340 450 410 510 410 640 Z" fill={cor(p.roupa)} />
        {p.avental && !sil && <path d="M172 510 Q250 534 328 510 L338 640 L162 640 Z" fill={C.acento} />}
        <rect x={215} y={350} width={70} height={110} rx={20} fill={cor(p.sombra)} />
        <ellipse cx={134} cy={255} rx={22} ry={32} fill={cor(p.pele)} />
        <ellipse cx={366} cy={255} rx={22} ry={32} fill={cor(p.pele)} />
        <ellipse cx={250} cy={245} rx={118} ry={138} fill={cor(p.pele)} />
        {!sil && (
          <g clipPath={`url(#a${id})`} stroke="none">
            <path d="M318 110 C372 170 384 300 318 390 L380 390 L380 110 Z" fill={p.sombra} opacity={0.55} />
          </g>
        )}
        {p.barba && <path d="M134 252 C138 352 190 386 250 386 C310 386 362 352 366 252 C350 302 322 314 300 314 C280 298 220 298 200 314 C178 314 150 302 134 252 Z" fill={cor(p.barba)} />}
        {p.cabelo === "curto" ? (
          <path d="M132 245 C122 135 180 92 250 92 C320 92 378 135 368 245 C352 185 318 168 250 168 C182 168 148 185 132 245 Z" fill={cor(p.corCabelo)} />
        ) : (
          <path d="M130 240 C118 160 148 104 196 94 L204 62 L232 88 L254 54 L274 88 L302 64 L308 96 C356 110 382 165 370 240 C352 182 318 164 250 164 C182 164 148 182 130 240 Z" fill={cor(p.corCabelo)} />
        )}
      </g>
    );
  };
  return (
    <g>
      <defs>
        <clipPath id={`a${id}`}>
          <ellipse cx={250} cy={245} rx={118} ry={138} />
        </clipPath>
      </defs>
      {pecas(true)}
      {pecas(false)}
      <circle cx={178} cy={300} r={18} fill={RUBOR} opacity={0.35} />
      <circle cx={322} cy={300} r={18} fill={RUBOR} opacity={0.35} />
      <g transform={`translate(0 ${sob})`} stroke={ESCURO} strokeWidth={12} strokeLinecap="round" fill="none">
        <path d="M182 208 Q206 196 232 206" />
        <path d="M268 206 Q294 196 318 208" />
      </g>
      {[208, 292].map((x) =>
        e === "feliz" ? (
          <path key={x} d={`M${x - 24} 254 Q${x} 230 ${x + 24} 254`} stroke={ESCURO} strokeWidth={8} strokeLinecap="round" fill="none" />
        ) : (
          <g key={x}>
            <ellipse cx={x} cy={248} rx={e === "surpreso" ? 27 : 24} ry={e === "surpreso" ? 31 : 27} fill="#fff" stroke={ESCURO} strokeWidth={6} />
            <circle cx={x + 3} cy={252} r={e === "surpreso" ? 8 : 11} fill={ESCURO} />
            <circle cx={x + 7} cy={246} r={4} fill="#fff" />
          </g>
        ),
      )}
      <path d="M250 262 Q236 296 258 300" stroke={ESCURO} strokeWidth={6} strokeLinecap="round" fill="none" />
      {e === "neutro" && <path d="M228 334 Q250 342 272 334" stroke={p.barba ? CLARO_NA_BARBA : ESCURO} strokeWidth={7} strokeLinecap="round" fill="none" />}
      {e === "feliz" && (
        <>
          <path d="M214 322 Q250 372 286 322 Z" fill={BOCA} stroke={ESCURO} strokeWidth={6} strokeLinejoin="round" />
          <path d="M222 325 Q250 334 278 325 L274 334 Q250 342 226 334 Z" fill="#fff" />
        </>
      )}
      {e === "surpreso" && <ellipse cx={250} cy={338} rx={14} ry={18} fill={BOCA} stroke={ESCURO} strokeWidth={6} />}
    </g>
  );
}

// ---------- 3. Geométrico: formas simples (cabeça em cápsula, olhos em traço), sombra reta, sem contorno ----------

function Geometrico({ p, e }: PM) {
  const id = uid();
  const sob = e === "surpreso" ? -13 : 0;
  const naBarba = p.barba ? CLARO_NA_BARBA : BOCA;
  return (
    <g>
      <defs>
        <clipPath id={`g${id}`}>
          <rect x={145} y={120} width={210} height={270} rx={100} />
        </clipPath>
      </defs>
      <path d="M120 640 L120 525 Q120 465 180 465 L320 465 Q380 465 380 525 L380 640 Z" fill={p.roupa} />
      <path d="M250 465 L320 465 Q380 465 380 525 L380 640 L250 640 Z" fill="#000" opacity={0.12} />
      {p.avental && (
        <>
          <rect x={190} y={505} width={120} height={135} rx={10} fill={C.acento} />
          <rect x={196} y={465} width={10} height={46} fill={C.acento} />
          <rect x={294} y={465} width={10} height={46} fill={C.acento} />
        </>
      )}
      <rect x={225} y={370} width={50} height={110} fill={p.sombra} />
      <circle cx={145} cy={262} r={22} fill={p.sombra} />
      <circle cx={355} cy={262} r={22} fill={p.sombra} />
      <rect x={145} y={120} width={210} height={270} rx={100} fill={p.pele} />
      <g clipPath={`url(#g${id})`}>
        <rect x={250} y={110} width={120} height={290} fill={p.sombra} opacity={0.32} />
      </g>
      {p.barba && <path d="M145 280 L145 300 Q145 395 250 395 Q355 395 355 300 L355 280 Q345 345 300 345 L200 345 Q155 345 145 280 Z" fill={p.barba} />}
      <path d="M140 236 L140 205 Q140 108 250 108 Q360 108 360 205 L360 236 Q352 178 300 170 L200 170 Q148 178 140 236 Z" fill={p.corCabelo} />
      {p.cabelo === "baguncado" && (
        <g fill={p.corCabelo}>
          <path d="M168 142 L188 88 L216 128 Z" />
          <path d="M224 118 L252 66 L276 116 Z" />
          <path d="M284 128 L316 86 L332 144 Z" />
        </g>
      )}
      <circle cx={185} cy={302} r={14} fill={RUBOR} opacity={0.3} />
      <circle cx={315} cy={302} r={14} fill={RUBOR} opacity={0.3} />
      <g transform={`translate(0 ${sob})`} fill={p.corCabelo}>
        <rect x={180} y={206} width={40} height={9} rx={4.5} transform="rotate(-6 200 210)" />
        <rect x={280} y={206} width={40} height={9} rx={4.5} transform="rotate(6 300 210)" />
      </g>
      {[200, 300].map((x) =>
        e === "feliz" ? (
          <path key={x} d={`M${x - 13} 252 Q${x} 236 ${x + 13} 252`} stroke={ESCURO} strokeWidth={7} strokeLinecap="round" fill="none" />
        ) : e === "surpreso" ? (
          <circle key={x} cx={x} cy={247} r={11} fill={ESCURO} />
        ) : (
          <rect key={x} x={x - 7} y={232} width={14} height={30} rx={7} fill={ESCURO} />
        ),
      )}
      <path d="M250 268 a 15 15 0 0 1 0 30 Z" fill={p.sombra} />
      {e === "neutro" && <rect x={232} y={322} width={36} height={6} rx={3} fill={naBarba} />}
      {e === "feliz" && <path d="M222 314 a 28 28 0 0 0 56 0 Z" fill={BOCA} stroke={p.barba ? CLARO_NA_BARBA : "none"} strokeWidth={4} />}
      {e === "surpreso" && <circle cx={250} cy={326} r={11} fill={BOCA} stroke={p.barba ? CLARO_NA_BARBA : "none"} strokeWidth={4} />}
    </g>
  );
}

// ---------- 4. Ilustrado: proporção mais real (queixo, nariz, lábios, olho amendoado), sombra em duas cores ----------

const CABECA_ILUSTRADA = "M150 228 C150 140 195 98 250 98 C305 98 350 140 350 228 C350 300 332 348 302 376 C286 391 268 400 250 400 C232 400 214 391 198 376 C168 348 150 300 150 228 Z";

function Ilustrado({ p, e }: PM) {
  const id = uid();
  const sob = e === "surpreso" ? -10 : 0;
  const olho = (cx: number) => {
    const branco =
      e === "surpreso"
        ? `M${cx - 22} 252 Q${cx} 228 ${cx + 22} 252 Q${cx} 268 ${cx - 22} 252 Z`
        : e === "feliz"
          ? `M${cx - 22} 252 Q${cx} 240 ${cx + 22} 252 Q${cx} 256 ${cx - 22} 252 Z`
          : `M${cx - 22} 252 Q${cx} 236 ${cx + 22} 252 Q${cx} 262 ${cx - 22} 252 Z`;
    return (
      <g key={cx}>
        <clipPath id={`o${id}${cx}`}>
          <path d={branco} />
        </clipPath>
        <path d={branco} fill="#fbf6ef" />
        <g clipPath={`url(#o${id}${cx})`}>
          <circle cx={cx + 2} cy={251} r={9.5} fill="#3b2618" />
          <circle cx={cx + 2} cy={251} r={4.5} fill="#120c09" />
          <circle cx={cx + 5} cy={248} r={2.6} fill="#fff" />
        </g>
        <path d={`M${cx - 24} 252 Q${cx} ${e === "surpreso" ? 226 : 232} ${cx + 24} 251`} stroke="#1f1612" strokeWidth={5} strokeLinecap="round" fill="none" />
        <path d={`M${cx - 18} 257 Q${cx} ${e === "feliz" ? 260 : 265} ${cx + 18} 257`} stroke={p.sombra} strokeWidth={3} strokeLinecap="round" fill="none" />
      </g>
    );
  };
  return (
    <g>
      <defs>
        <clipPath id={`i${id}`}>
          <path d={CABECA_ILUSTRADA} />
        </clipPath>
        <radialGradient id={`r${id}`}>
          <stop offset="0" stopColor={RUBOR} stopOpacity={0.28} />
          <stop offset="1" stopColor={RUBOR} stopOpacity={0} />
        </radialGradient>
      </defs>
      <path d="M60 640 C68 530 140 486 212 470 Q250 490 288 470 C360 486 432 530 440 640 Z" fill={p.roupa} />
      <path d="M330 480 C390 500 430 550 440 640 L370 640 C368 570 356 520 330 480 Z" fill="#000" opacity={0.18} />
      {p.avental && (
        <>
          <path d="M168 520 Q250 548 332 520 L344 640 L156 640 Z" fill={C.acento} />
          <path d="M190 522 L206 478 M310 522 L294 478" stroke={C.acento} strokeWidth={12} strokeLinecap="round" />
        </>
      )}
      <path d="M212 360 L212 472 Q250 492 288 472 L288 360 Z" fill={p.pele} />
      <path d="M212 380 Q250 432 288 380 L288 424 Q250 452 212 424 Z" fill={p.sombra} opacity={0.7} />
      <path d="M212 470 L250 516 L288 470" stroke={p.sombraRoupa} strokeWidth={8} fill="none" strokeLinejoin="round" />
      <path d="M152 236 C132 222 124 250 132 272 C138 290 150 296 158 292 Z" fill={p.pele} />
      <path d="M348 236 C368 222 376 250 368 272 C362 290 350 296 342 292 Z" fill={p.sombra} />
      <path d={CABECA_ILUSTRADA} fill={p.pele} />
      <g clipPath={`url(#i${id})`}>
        <path d="M296 104 C338 132 356 180 352 236 C350 300 332 348 302 376 C286 391 268 400 250 400 C292 356 314 300 312 236 C310 176 304 132 296 104 Z" fill={p.sombra} opacity={0.6} />
        <ellipse cx={200} cy={170} rx={60} ry={40} fill="#fff" opacity={0.08} />
      </g>
      <ellipse cx={194} cy={298} rx={26} ry={16} fill={`url(#r${id})`} />
      <ellipse cx={306} cy={298} rx={26} ry={16} fill={`url(#r${id})`} />
      {p.barba && <path d="M152 250 C154 330 190 380 214 392 C230 402 240 410 250 410 C260 410 270 402 286 392 C310 380 346 330 348 250 C340 300 326 320 306 326 C290 316 270 318 250 320 C230 318 210 316 194 326 C174 320 160 300 152 250 Z" fill={p.barba} />}
      {p.cabelo === "curto" ? (
        <>
          <path d="M146 222 C138 128 190 84 250 84 C310 84 362 128 354 222 C348 186 338 162 320 152 C292 138 208 138 180 152 C162 162 152 186 146 222 Z" fill={p.corCabelo} />
          <path d="M180 118 C205 100 240 94 280 100" stroke="#fff" strokeOpacity={0.18} strokeWidth={7} strokeLinecap="round" fill="none" />
        </>
      ) : (
        <g fill={p.corCabelo}>
          <path d="M144 230 C132 130 186 80 250 80 C314 80 368 130 356 230 C350 190 336 166 316 156 C290 142 210 142 184 156 C164 166 150 190 144 230 Z" />
          <path d="M160 160 C150 110 190 74 230 80 C200 92 186 120 190 150 Z" />
          <path d="M230 76 C260 50 310 60 330 96 C300 86 270 92 252 112 Z" />
          <path d="M300 100 C340 100 366 140 356 190 C346 160 326 140 300 130 Z" />
          <path d="M196 156 C218 124 262 118 290 140 C262 140 240 154 228 178 Z" />
          <path d="M186 110 C214 92 250 90 282 102 M210 132 C236 120 262 122 284 130" stroke="#fff" strokeOpacity={0.2} strokeWidth={5} strokeLinecap="round" fill="none" />
        </g>
      )}
      <g transform={`translate(0 ${sob})`} fill={p.corCabelo}>
        <path d="M182 228 C192 214 214 210 234 218 C234 223 231 225 227 224 C214 220 200 222 188 232 C184 234 181 231 182 228 Z" />
        <path d="M318 228 C308 214 286 210 266 218 C266 223 269 225 273 224 C286 220 300 222 312 232 C316 234 319 231 318 228 Z" />
      </g>
      {olho(208)}
      {olho(292)}
      <path d="M246 262 C242 284 238 298 236 306" stroke={p.sombra} strokeWidth={4} strokeLinecap="round" fill="none" opacity={0.8} />
      <ellipse cx={252} cy={322} rx={20} ry={5} fill={p.sombra} opacity={0.45} />
      <path d="M232 306 Q240 318 250 314 Q260 318 268 306" stroke={p.sombra} strokeWidth={4} strokeLinecap="round" fill="none" />
      <ellipse cx={241} cy={311} rx={5} ry={3} fill={p.sombra} />
      <ellipse cx={259} cy={311} rx={5} ry={3} fill={p.sombra} />
      {e === "neutro" && (
        <>
          <path d="M222 340 Q236 332 250 336 Q264 332 278 340 Q250 346 222 340 Z" fill={p.labio} />
          <path d="M226 342 Q250 358 274 342 Q250 348 226 342 Z" fill={p.labio} opacity={0.75} />
          <path d="M240 350 Q250 353 260 350" stroke="#fff" strokeOpacity={0.25} strokeWidth={3} strokeLinecap="round" fill="none" />
        </>
      )}
      {e === "feliz" && (
        <>
          <path d="M216 336 Q250 374 284 336 Q250 344 216 336 Z" fill={BOCA} />
          <path d="M223 338 Q250 346 277 338 L273 347 Q250 353 227 347 Z" fill="#fff" />
          <path d="M210 330 Q212 340 220 344 M290 330 Q288 340 280 344" stroke={p.sombra} strokeWidth={3} strokeLinecap="round" fill="none" />
        </>
      )}
      {e === "surpreso" && <ellipse cx={250} cy={346} rx={12} ry={15} fill={BOCA} stroke={p.labio} strokeWidth={5} />}
      {p.barba && <path d="M222 332 C232 322 244 324 250 328 C256 324 268 322 278 332 C266 334 256 334 250 332 C244 334 234 334 222 332 Z" fill={p.barba} />}
    </g>
  );
}

// ---------- 5. Caricatura: traços exagerados (queixo, nariz, orelhas), contorno e hachura ----------

function Caricatura({ p, e }: PM) {
  const id = uid();
  const largo = p.formato === "largo";
  const L = "#2a1c15";
  const cabeca = largo
    ? "M138 210 C138 110 190 66 250 66 C310 66 362 110 362 210 L372 330 C372 430 318 480 250 480 C182 480 128 430 128 330 Z"
    : "M172 200 C172 100 208 56 250 56 C292 56 328 100 328 200 C328 330 304 470 250 476 C196 470 172 330 172 200 Z";
  const ey = largo ? 232 : 214;
  const ex = largo ? 28 : 22;
  const sob = e === "surpreso" ? -12 : 0;
  const my = largo ? 380 : 362;
  return (
    <g>
      <defs>
        <clipPath id={`c${id}`}>
          <path d={cabeca} />
        </clipPath>
      </defs>
      <g stroke={L} strokeWidth={5} strokeLinejoin="round">
        <path d="M160 640 C160 560 196 520 250 520 C304 520 340 560 340 640 Z" fill={p.roupa} />
        {p.avental && <path d="M196 562 Q250 578 304 562 L310 640 L190 640 Z" fill={C.acento} />}
        <rect x={226} y={440} width={48} height={92} fill={p.sombra} />
        {largo ? (
          <>
            <ellipse cx={130} cy={250} rx={26} ry={40} fill={p.pele} />
            <ellipse cx={370} cy={250} rx={26} ry={40} fill={p.pele} />
          </>
        ) : (
          <>
            <ellipse cx={168} cy={232} rx={32} ry={48} fill={p.pele} />
            <ellipse cx={332} cy={232} rx={32} ry={48} fill={p.pele} />
          </>
        )}
        <path d={cabeca} fill={p.pele} />
      </g>
      <g clipPath={`url(#c${id})`} stroke={p.sombra} strokeWidth={3} opacity={0.75}>
        {Array.from({ length: 8 }, (_, i) => (
          <line key={i} x1={300 + i * 12} y1={100} x2={276 + i * 12} y2={500} />
        ))}
      </g>
      <g stroke={L} strokeWidth={5} strokeLinejoin="round">
        {p.barba && largo && <path d="M130 300 C134 420 190 500 250 500 C310 500 366 420 370 300 C350 360 320 380 290 380 C275 360 225 360 210 380 C180 380 150 360 130 300 Z" fill={p.barba} />}
        {largo ? (
          <path d="M138 170 L136 84 Q250 40 364 84 L362 170 Q250 130 138 170 Z" fill={p.corCabelo} />
        ) : (
          <path d="M176 180 C160 100 190 40 230 50 C220 20 270 10 280 44 C300 20 340 40 326 90 C350 110 340 160 324 182 C310 140 280 124 250 126 C216 128 190 146 176 180 Z" fill={p.corCabelo} />
        )}
      </g>
      <g transform={`translate(0 ${sob})`}>
        {largo ? (
          <g fill={L}>
            <path d="M192 204 L244 212 L242 224 L190 218 Z" />
            <path d="M308 204 L256 212 L258 224 L310 218 Z" />
          </g>
        ) : (
          <g stroke={p.corCabelo} strokeWidth={6} strokeLinecap="round" fill="none">
            <path d="M206 186 Q226 176 242 186" />
            <path d="M258 186 Q274 176 294 186" />
          </g>
        )}
      </g>
      {[250 - ex, 250 + ex].map((x) =>
        e === "feliz" ? (
          <path key={x} d={`M${x - 12} ${ey + 4} Q${x} ${ey - 10} ${x + 12} ${ey + 4}`} stroke={L} strokeWidth={6} strokeLinecap="round" fill="none" />
        ) : e === "surpreso" ? (
          <g key={x}>
            <circle cx={x} cy={ey} r={15} fill="#fff" stroke={L} strokeWidth={4} />
            <circle cx={x} cy={ey} r={6} fill={L} />
          </g>
        ) : (
          <g key={x}>
            <circle cx={x} cy={ey} r={8} fill={L} />
            <circle cx={x + 2.5} cy={ey - 2.5} r={2.5} fill="#fff" />
          </g>
        ),
      )}
      {largo ? (
        <g stroke={L} strokeWidth={5} strokeLinejoin="round">
          <path d="M236 238 C214 300 216 330 250 334 C284 330 286 300 264 238" fill={p.pele} />
          <circle cx={238} cy={318} r={5} fill={L} stroke="none" />
          <circle cx={262} cy={318} r={5} fill={L} stroke="none" />
        </g>
      ) : (
        <path d="M246 214 C238 268 220 300 236 314 C246 320 262 314 264 304" stroke={L} strokeWidth={5} strokeLinecap="round" strokeLinejoin="round" fill={p.pele} />
      )}
      {e === "neutro" && <path d={largo ? `M218 ${my - 6} Q250 ${my + 4} 286 ${my - 12}` : `M222 ${my - 4} Q240 ${my + 6} 272 ${my - 10}`} stroke={largo ? CLARO_NA_BARBA : BOCA} strokeWidth={6} strokeLinecap="round" fill="none" />}
      {e === "feliz" && (
        <g stroke={L} strokeWidth={5} strokeLinejoin="round">
          <path d={largo ? `M200 ${my - 20} Q250 ${my + 40} 300 ${my - 20} Z` : `M206 ${my - 14} Q244 ${my + 38} 290 ${my - 18} Z`} fill={BOCA} />
          <path d={largo ? `M206 ${my - 18} Q250 ${my - 2} 294 ${my - 18} L290 ${my - 8} Q250 ${my + 6} 210 ${my - 8} Z` : `M212 ${my - 12} Q246 ${my + 2} 284 ${my - 16} L281 ${my - 7} Q246 ${my + 8} 215 ${my - 4} Z`} fill="#fff" strokeWidth={0} />
        </g>
      )}
      {e === "surpreso" && <ellipse cx={250} cy={my} rx={largo ? 16 : 12} ry={largo ? 20 : 16} fill={BOCA} stroke={largo ? CLARO_NA_BARBA : L} strokeWidth={4} />}
    </g>
  );
}

// ---------- a folha de cada modelo ----------

const MODELOS: { nome: string; texto: string; Desenho: React.FC<PM> }[] = [
  { nome: "Fofo", texto: "Cabeça grande e redonda, olhos grandes e brilhantes. Simpático e fácil de reconhecer.", Desenho: Fofo },
  { nome: "Adesivo", texto: "Contorno grosso e borda branca, como figurinha. Chama atenção no feed.", Desenho: Adesivo },
  { nome: "Geométrico", texto: "Formas simples e sombra reta. Limpo e moderno, combina com o app.", Desenho: Geometrico },
  { nome: "Ilustrado", texto: "Proporção mais real: queixo, nariz, lábios e olhos desenhados. Mais sério.", Desenho: Ilustrado },
  { nome: "Caricatura", texto: "Traços exagerados e hachura. Divertido, cara de cartum de jornal.", Desenho: Caricatura },
];

export type PropsModelosPersonagens = { modelo: number };

function Quadro({ Desenho, p, e, largura, recorte }: { Desenho: React.FC<PM>; p: Pessoa; e: Exp; largura: number; recorte?: boolean }) {
  const vb = recorte ? "60 30 380 480" : "0 0 500 640";
  const [, , w, h] = vb.split(" ").map(Number);
  return (
    <svg viewBox={vb} width={largura} height={(largura * h) / w} style={{ overflow: "visible" }}>
      <Desenho p={p} e={e} />
    </svg>
  );
}

const ROTULO: React.CSSProperties = { fontFamily: F.sans, fontWeight: 700, fontSize: 30, color: C.texto2, textAlign: "center" };

export function ModelosPersonagens({ modelo }: PropsModelosPersonagens) {
  const m = MODELOS[Math.min(MODELOS.length, Math.max(1, modelo)) - 1];
  const exps: Exp[] = ["neutro", "feliz", "surpreso"];
  return (
    <AbsoluteFill style={{ background: C.fundo }}>
      <AbsoluteFill style={{ background: "radial-gradient(1100px 900px at 85% 0%, rgba(176,81,58,0.10), transparent 60%)" }} />
      <div style={{ position: "absolute", left: 70, right: 70, top: 70 }}>
        <div style={{ fontFamily: F.sans, fontWeight: 800, fontSize: 34, color: C.acento, letterSpacing: "0.08em" }}>MODELO {modelo} DE 5</div>
        <div style={{ fontFamily: F.serif, fontWeight: 700, fontSize: 104, color: C.texto, lineHeight: 1.05, marginTop: 6 }}>{m.nome}</div>
        <div style={{ fontFamily: F.sans, fontWeight: 500, fontSize: 36, color: C.texto2, lineHeight: 1.3, marginTop: 14 }}>{m.texto}</div>
      </div>
      <div style={{ position: "absolute", left: 40, right: 40, top: 400, display: "flex", justifyContent: "space-around" }}>
        {[RAFA, MATHEUS].map((p, i) => (
          <div key={i} style={{ display: "flex", flexDirection: "column", alignItems: "center", gap: 10 }}>
            <Quadro Desenho={m.Desenho} p={p} e={i ? "neutro" : "feliz"} largura={440} />
            <div style={{ ...ROTULO, fontSize: 34, color: C.texto }}>{i ? "Matheus, o cliente" : "Rafa, o barbeiro"}</div>
          </div>
        ))}
      </div>
      <div style={{ position: "absolute", left: 60, right: 60, top: 1020, display: "flex", justifyContent: "space-around" }}>
        {exps.map((e) => (
          <div key={e} style={{ ...ROTULO, width: 250 }}>{e[0].toUpperCase() + e.slice(1)}</div>
        ))}
      </div>
      {[RAFA, MATHEUS].map((p, linha) => (
        <div key={linha} style={{ position: "absolute", left: 60, right: 60, top: 1080 + linha * 400, display: "flex", justifyContent: "space-around" }}>
          {exps.map((e) => (
            <div key={e} style={{ display: "flex", flexDirection: "column", alignItems: "center" }}>
              <Quadro Desenho={m.Desenho} p={p} e={e} largura={250} recorte />

            </div>
          ))}
        </div>
      ))}
    </AbsoluteFill>
  );
}
