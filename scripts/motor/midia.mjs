// Onde ficam os vídeos e as imagens que o Instagram baixa na hora de postar: nas "releases" deste repositório público
// no GitHub (uma por dia, com a tag midia-AAAA-MM-DD). Desde 14/12/2026 NADA de vídeo ou imagem vai para o Supabase do
// Fio: o bucket "instagram" lotou o plano grátis e travou o app. No Supabase fica só a linha da fila (instagram_post),
// com o endereço público do arquivo no campo "video" (ou "imagens", no carrossel).
//
// Uso em outros scripts:  import { subirMidia, urlDaMidia } from "./midia.mjs";
// Na linha de comando:    node scripts/motor/midia.mjs limpar [dias=10]   → apaga as releases midia-* mais antigas
// Precisa do gh logado (no GitHub Actions: GH_TOKEN = github.token, com permissão contents: write).
import { execFileSync } from "node:child_process";
import { copyFileSync, mkdtempSync, rmSync } from "node:fs";
import { tmpdir } from "node:os";
import { join } from "node:path";
import { fileURLToPath } from "node:url";

export const REPO = process.env.FIO_MIDIA_REPO ?? "luisinacio1/fio-videos";
export const SUPABASE_URL = process.env.FIO_SUPABASE_URL ?? "https://ohvlpgesrlknqgiylpbr.supabase.co";

const gh = (args, silencioso = false) =>
  execFileSync("gh", args, { encoding: "utf8", stdio: silencioso ? ["ignore", "pipe", "ignore"] : ["ignore", "pipe", "inherit"] });

/** a tag da release de um dia */
export const tagDoDia = (dia) => `midia-${dia}`;

/** o nome do arquivo na release: só letras, números, ponto, hífen e sublinhado (o GitHub troca o resto) */
export const nomeSeguro = (nome) => nome.replace(/[^A-Za-z0-9._-]+/g, "-");

/** o endereço público (o Instagram baixa daqui) de um arquivo da release do dia */
export const urlDaMidia = (dia, nome) => `https://github.com/${REPO}/releases/download/${tagDoDia(dia)}/${nomeSeguro(nome)}`;

function garantirRelease(dia) {
  const tag = tagDoDia(dia);
  try {
    gh(["release", "view", tag, "-R", REPO, "--json", "tagName"], true);
  } catch {
    gh(["release", "create", tag, "-R", REPO, "--title", `Mídia dos posts de ${dia}`, "--notes", "Vídeos e imagens que o Instagram baixa na hora de postar. Apagada sozinha depois de alguns dias.", "--latest=false"]);
  }
}

/** sobe um arquivo para a release do dia (troca se já existir) e devolve o endereço público */
export function subirMidia(dia, arquivoLocal, nome) {
  garantirRelease(dia);
  const pasta = mkdtempSync(join(tmpdir(), "fio-midia-"));
  try {
    const copia = join(pasta, nomeSeguro(nome)); // o nome do arquivo vira o nome na release
    copyFileSync(arquivoLocal, copia);
    gh(["release", "upload", tagDoDia(dia), copia, "--clobber", "-R", REPO]);
  } finally {
    rmSync(pasta, { recursive: true, force: true });
  }
  return urlDaMidia(dia, nome);
}

/** apaga as releases midia-* de dias mais antigos que `dias` atrás (o post já saiu faz tempo) */
export function limparMidias(dias = 10) {
  const limite = new Date(Date.now() - dias * 864e5).toISOString().slice(0, 10);
  const lista = JSON.parse(gh(["release", "list", "-R", REPO, "--limit", "200", "--json", "tagName"]));
  const velhas = lista.map((r) => r.tagName).filter((t) => /^midia-\d{4}-\d{2}-\d{2}$/.test(t) && t.slice(6) < limite);
  for (const tag of velhas) {
    gh(["release", "delete", tag, "-R", REPO, "--yes", "--cleanup-tag"]);
    console.log(`apagada: ${tag}`);
  }
  console.log(`releases de mídia apagadas: ${velhas.length}`);
}

if (process.argv[1] && fileURLToPath(import.meta.url) === process.argv[1]) {
  const [comando, dias] = process.argv.slice(2);
  if (comando === "limpar") limparMidias(Number(dias ?? 10));
  else {
    console.error("uso: node scripts/motor/midia.mjs limpar [dias]");
    process.exit(1);
  }
}
