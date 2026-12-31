#!/usr/bin/env bash
# Vídeo de teste da argila: o C++ desenha os quadros, o FFmpeg escreve os textos, mistura os efeitos e grava o MP4.
# Se parar no meio, é só rodar de novo: os quadros prontos (.png) são pulados.
set -e
cd "$(dirname "$0")"
P=saida/argila-video; DUR=${DUR:-8}; FPS=30
mkdir -p "$P" modelos
if [ "${SO_MONTAR:-0}" != 1 ]; then  # no GitHub os quadros chegam prontos dos pedaços
  ./saida/fio.exe argila-video --pasta="$P" --dur=$DUR --fps=$FPS
  # textos de cada quadro (6 de cada vez)
  ls "$P"/q_*.ppm 2>/dev/null | sed 's/\.ppm$//' | xargs -r -P 6 -I{} sh -c 'bash textos.sh {} {}.png && rm {}.ppm'
fi

# efeitos sonoros: nome:segundo:volume
SFX=../public/motor/sfx
eventos="whoosh:0.12:0.8 bumbo:0.75:1.0 boing:0.77:0.4 whooshLongo:0.85:0.35 pop:1.05:0.7 pop:1.22:0.7 pop:1.39:0.7 pop:1.56:0.7 pop:1.85:0.8 pop:2.25:0.9 sucesso:3.82:0.6"
for k in $(seq 0 13); do eventos="$eventos tecla:$(awk "BEGIN{print 2.4 + $k*0.1}"):0.22"; done
args=(); filtro=""; mix=""; i=0
for e in $eventos; do
  IFS=: read -r nome seg vol <<< "$e"
  ms=$(awk "BEGIN{printf \"%d\", $seg*1000}")
  args+=(-i "$SFX/$nome.wav"); i=$((i + 1))
  filtro+="[$i:a]aformat=sample_rates=48000:channel_layouts=stereo,adelay=delays=${ms}:all=1,volume=${vol}[a$i];"
  mix+="[a$i]"
done
filtro+="${mix}amix=inputs=$i:normalize=0,apad,atrim=0:$DUR,alimiter=limit=0.9[som]"

ffmpeg -loglevel error -y -framerate $FPS -i "$P/q_%04d.png" "${args[@]}" -filter_complex "$filtro" \
  -map 0:v -map "[som]" -c:v libx264 -crf 12 -preset slow -pix_fmt yuv420p \
  -colorspace bt709 -color_primaries bt709 -color_trc bt709 -c:a aac -b:a 192k -t $DUR -movflags +faststart modelos/argila-teste.mp4
echo "pronto: modelos/argila-teste.mp4"
