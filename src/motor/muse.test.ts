import test from "node:test";
import assert from "node:assert/strict";
import { idDoRoteiro, lerArquivoMuse, proximosDaMuse } from "./muse.ts";

const ARQUIVO = `# Roteiros da Muse: 2026-12-11

## Roteiro 1
- **Inspiração (reel viral):** https://www.instagram.com/reel/abc/
- **Falas:**
  1. Cliente que diz "só uma aparadinha".
  2. E sai daqui careca.

## Roteiro 2 (POV)
- **Falas:**
  1) Segunda fala de teste.

## Roteiro 3
- **Falas:**
  1.
`;

test("lerArquivoMuse separa os roteiros e ignora o bloco vazio do modelo", () => {
  const r = lerArquivoMuse("2026-12-11.md", ARQUIVO);
  assert.deepEqual(r.map((x) => x.id), ["muse-2026-12-11-1", "muse-2026-12-11-2"]);
  assert.deepEqual(r[0].falas, ['Cliente que diz "só uma aparadinha".', "E sai daqui careca."]);
  assert.deepEqual(r[1].falas, ["Segunda fala de teste."]);
  assert.match(r[0].texto, /instagram\.com\/reel\/abc/);
});

test("lerArquivoMuse ignora o exemplo do modelo esquecido no arquivo", () => {
  const exemplo = "## Roteiro 1\n- **Inspiração (reel viral):** https://www.instagram.com/reel/EXEMPLO/\n  1. Só uma aparadinha.\n";
  assert.deepEqual(lerArquivoMuse("2026-12-11.md", exemplo), []);
});

test("idDoRoteiro limpa acento, espaço e maiúscula do nome do arquivo", () => {
  assert.equal(idDoRoteiro("Semana 14 de Dezembro.md", 3), "muse-semana-14-de-dezembro-3");
});

test("proximosDaMuse pula os usados e começa pelo arquivo mais antigo", () => {
  const arquivos = [
    { nome: "2026-12-18.md", conteudo: ARQUIVO },
    { nome: "2026-12-11.md", conteudo: ARQUIVO },
  ];
  const { proximos, restantes } = proximosDaMuse(arquivos, ["muse-2026-12-11-1"], 2);
  assert.deepEqual(proximos.map((x) => x.id), ["muse-2026-12-11-2", "muse-2026-12-18-1"]);
  assert.equal(restantes, 3);
});

test("proximosDaMuse sem roteiros devolve lista vazia", () => {
  assert.deepEqual(proximosDaMuse([], [], 2), { proximos: [], restantes: 0 });
});
