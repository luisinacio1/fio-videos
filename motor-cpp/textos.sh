#!/usr/bin/env bash
# textos.sh <base> <saida> [opções extras do ffmpeg]
# Escreve os textos de um quadro (<base>.ppm + <base>.filtro.txt) com o drawtext do FFmpeg.
# O FFmpeg 7+ lê o filtro de arquivo com "-/vf"; o 6 (Ubuntu do GitHub) com "-filter_script:v".
b="$1"; s="$2"; shift 2
v=$(ffmpeg -version | head -1 | sed -E 's/^ffmpeg version n?([0-9]+).*/\1/')
case "$v" in ''|*[!0-9]*) v=7 ;; esac
if [ "$v" -ge 7 ]; then opt=-/vf; else opt=-filter_script:v; fi
exec ffmpeg -loglevel error -y -i "$b.ppm" "$opt" "$b.filtro.txt" "$@" "$s"
