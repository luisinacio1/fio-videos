// Os roteiros da Muse (src/motor/muse.ts explica o formato e de onde vêm).
//   node scripts/motor/muse.mjs proximos [quantos=2]  → o texto inteiro dos próximos roteiros ainda não usados, cada um
//                                                       com a linha "=== <id> ===" (o id vai no campo "tema" do vídeo)
//   node scripts/motor/muse.mjs restantes             → quantos roteiros ainda não foram usados
// Um roteiro conta como usado quando algum diario/AAAA-MM-DD/*.json tem "tema" igual ao id dele.
import { existsSync, readdirSync, readFileSync } from "node:fs";
import { dirname, join, resolve } from "node:path";
import { fileURLToPath } from "node:url";

const { proximosDaMuse } = await import("../../src/motor/muse.ts");

const RAIZ = resolve(dirname(fileURLToPath(import.meta.url)), "../..");
const PASTA_MUSE = join(RAIZ, "diario", "muse");

function arquivosDaMuse() {
  if (!existsSync(PASTA_MUSE)) return [];
  return readdirSync(PASTA_MUSE)
    .filter((n) => n.toLowerCase().endsWith(".md") && !n.startsWith("_"))
    .map((nome) => ({ nome, conteudo: readFileSync(join(PASTA_MUSE, nome), "utf8") }));
}

function temasUsados() {
  const usados = [];
  const base = join(RAIZ, "diario");
  for (const pasta of readdirSync(base, { withFileTypes: true })) {
    if (!pasta.isDirectory() || !/^\d{4}-\d{2}-\d{2}$/.test(pasta.name)) continue;
    for (const nome of readdirSync(join(base, pasta.name))) {
      if (!nome.endsWith(".json")) continue;
      try {
        const r = JSON.parse(readFileSync(join(base, pasta.name, nome), "utf8"));
        if (typeof r?.tema === "string" && r.tema.startsWith("muse-")) usados.push(r.tema);
      } catch {
        // um JSON quebrado não impede de listar os outros
      }
    }
  }
  return usados;
}

const [comando, quantosTexto] = process.argv.slice(2);
if (comando === "proximos") {
  const quantos = Number(quantosTexto ?? 2);
  const { proximos, restantes } = proximosDaMuse(arquivosDaMuse(), temasUsados(), quantos);
  if (!proximos.length) {
    console.log("nenhum roteiro da Muse livre: use temas atracao-2d do banco nos horários da Muse (veja a ROTINA)");
  }
  for (const r of proximos) console.log(`=== ${r.id} === (arquivo ${r.arquivo})\n${r.texto}\n`);
  console.log(`roteiros da Muse ainda livres (contando estes): ${restantes}`);
} else if (comando === "restantes") {
  console.log(proximosDaMuse(arquivosDaMuse(), temasUsados(), 0).restantes);
} else {
  console.error("uso: node scripts/motor/muse.mjs proximos [quantos] | restantes");
  process.exit(1);
}
