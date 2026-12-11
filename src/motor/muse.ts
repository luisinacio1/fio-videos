// Roteiros que a Muse escreve a partir dos reels virais do nicho (pedido do dono em 11/12/2026).
// Ela grava no Google Drive (pasta "Fio - Vídeos da Muse/roteiros/novos"); uma tarefa no PC do dono copia cada
// arquivo para diario/muse/ neste repositório. A rotina diária usa 2 por dia, nos horários da Muse (10h e 16h).
//
// Formato de cada arquivo (.md): um bloco "## Roteiro N" por roteiro, com as falas numeradas ("1. …") na seção
// "Falas". O id de cada roteiro é muse-<nome do arquivo sem .md>-<N>; ele vai no campo "tema" do JSON do vídeo,
// e é por ele que a rotina sabe que aquele roteiro já foi usado.

export const HORARIOS_DA_MUSE = ["10h", "16h"] as const;

export type RoteiroMuse = { id: string; arquivo: string; numero: number; texto: string; falas: string[] };

/** o id de um roteiro: muse-<arquivo sem extensão, só letras, números e hífen>-<número> */
export function idDoRoteiro(arquivo: string, numero: number) {
  const base = arquivo
    .replace(/\.md$/i, "")
    .normalize("NFD")
    .replace(/[̀-ͯ]/g, "")
    .toLowerCase()
    .replace(/[^a-z0-9]+/g, "-")
    .replace(/^-|-$/g, "");
  return `muse-${base}-${numero}`;
}

/** separa um arquivo da Muse nos seus roteiros; blocos sem nenhuma fala escrita (o modelo vazio) ficam de fora */
export function lerArquivoMuse(arquivo: string, conteudo: string): RoteiroMuse[] {
  const texto = conteudo.replace(/\r\n/g, "\n");
  const partes = texto.split(/^##\s+Roteiro\s+(\d+)[^\n]*$/im);
  const roteiros: RoteiroMuse[] = [];
  for (let i = 1; i < partes.length; i += 2) {
    const numero = Number(partes[i]);
    const corpo = partes[i + 1] ?? "";
    const falas = [...corpo.matchAll(/^[ \t]*\d+[.)][ \t]+(.*\S)[ \t]*$/gm)].map((m) => m[1]);
    // sem fala escrita (o bloco vazio do modelo) ou o exemplo do modelo esquecido no arquivo
    if (!falas.length || /instagram\.com\/reel\/EXEMPLO/i.test(corpo)) continue;
    roteiros.push({ id: idDoRoteiro(arquivo, numero), arquivo, numero, texto: `## Roteiro ${numero}${corpo}`.trim(), falas });
  }
  return roteiros;
}

/** os próximos roteiros ainda não usados, na ordem: arquivo mais antigo (pelo nome) primeiro, depois o número */
export function proximosDaMuse(arquivos: { nome: string; conteudo: string }[], usados: Iterable<string>, quantos: number) {
  const ja = new Set(usados);
  const todos = [...arquivos]
    .sort((a, b) => a.nome.localeCompare(b.nome))
    .flatMap((a) => lerArquivoMuse(a.nome, a.conteudo).sort((x, y) => x.numero - y.numero));
  const livres = todos.filter((r) => !ja.has(r.id));
  return { proximos: livres.slice(0, quantos), restantes: livres.length };
}
