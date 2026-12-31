#!/usr/bin/env bash
# Gera os 6 modelos em JPEG: o C++ desenha cada quadro, o FFmpeg escreve os textos e grava o JPEG.
#   bash modelos.sh            (todos)
#   bash modelos.sh papel riso (só alguns)
set -e
cd "$(dirname "$0")"
mkdir -p saida modelos
[ -f saida/fio.exe ] || g++ -O3 -march=native -fopenmp -std=c++17 -static main.cpp -o saida/fio.exe
AA=${AA:-2}

declare -A NOME=([papel]="2D-1-papel-recortado" [riso]="2D-2-risografia" [cinema]="2D-3-luz-de-cinema"
                 [argila]="3D-1-argila" [diorama]="3D-2-maquete-miniatura" [estudio]="3D-3-estudio-brilhante")
cenas=("$@"); [ ${#cenas[@]} -eq 0 ] && cenas=(papel riso cinema argila diorama estudio)

textos() { bash textos.sh "$@"; }  # $1 = base (sem extensão), $2 = saída

for c in "${cenas[@]}"; do
  if [ "$c" = estudio ]; then
    ./saida/fio.exe tela --saida=saida/tela.ppm
    textos saida/tela saida/tela-final.ppm
    ./saida/fio.exe estudio --saida=saida/estudio.ppm --tex=saida/tela-final.ppm --aa=$AA
  else
    ./saida/fio.exe "$c" --saida="saida/$c.ppm" --aa=$AA
  fi
  textos "saida/$c" "modelos/${NOME[$c]}.jpg" -q:v 2
  echo "ok: modelos/${NOME[$c]}.jpg"
done
