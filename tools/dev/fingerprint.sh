#!/bin/bash
# Caminhos derivados da propria localizacao do script, para funcionar em
# qualquer maquina. SRC e a pasta de codigo do jogo; RL e onde estao os
# HEADERS do raylib (a biblioteca nao e necessaria: o stub cobre tudo).
AQUI="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
SRC="$AQUI/../../src"
RL="${RAYLIB_INCLUDE:-$AQUI/../../../raylib/src}"

if [ ! -f "$RL/raylib.h" ]; then
  echo "Nao achei raylib.h em $RL"
  echo "Aponte com: RAYLIB_INCLUDE=/caminho/para/raylib/src $0 $*"
  exit 1
fi
# Gera a impressao digital contra o codigo ANTIGO ou o NOVO.
#   ./fingerprint.sh antigo <commit-ou-HEAD>   -> usa o main.cpp daquele ponto
#   ./fingerprint.sh novo                      -> usa os modulos de hoje
set -e
OUT=/tmp/fp
mkdir -p $OUT

modo="$1"

if [ "$modo" = "antigo" ]; then
  # O main() comeca em "int main()"; tudo antes dele e o codigo de topo que a
  # refatoracao vai espalhar pelos modulos novos.
  ref="${2:-WORKDIR}"
  if [ "$ref" = "WORKDIR" ]; then
    cp "$SRC/main.cpp" "$OUT/fonte.cpp"
  else
    git -C "$REPO" show "$ref:src/main.cpp" > "$OUT/fonte.cpp"
  fi
  corte=$(grep -n "^int main()" "$OUT/fonte.cpp" | head -1 | cut -d: -f1)
  head -n $((corte - 1)) "$OUT/fonte.cpp" > "$OUT/preMain.inc"
  echo "// gerado por fingerprint.sh: o topo do main.cpp, sem o main()" > "$OUT/fingerprintTarget.h"
  echo '#include "preMain.inc"' >> "$OUT/fingerprintTarget.h"
  echo "  (recortadas $((corte - 1)) linhas de topo de $ref)"
else
  cp fingerprintTarget_novo.h "$OUT/fingerprintTarget.h"
fi

# Os .cpp do jogo que existirem viram dependencia; os novos entram sozinhos.
deps=""
for d in runProgression powers pathfinding skillTreeDescriptions worldGeneration \
         gameState worldCollision sprites enemies combat powersRuntime economy saveFile \
         uiState instructionsContent uiWidgets debug skillTree runFlow audio userInterface; do
  [ -f "$SRC/$d.cpp" ] && deps="$deps $SRC/$d.cpp"
done

# No modo antigo, os modulos novos nao podem entrar: as definicoes viriam em
# duplicata com as do preMain.inc.
if [ "$modo" = "antigo" ]; then
  deps=""
  for d in runProgression powers pathfinding skillTreeDescriptions worldGeneration; do
    [ -f "$SRC/$d.cpp" ] && deps="$deps $SRC/$d.cpp"
  done
fi

g++ -std=c++17 -O0 -g -I"$OUT" -I"$SRC" -I"$RL" \
    fingerprint.cpp $deps raylib_stub.cpp -o "$OUT/fp_$modo"

"$OUT/fp_$modo" > "$OUT/saida_$modo.txt"
echo "  -> $OUT/saida_$modo.txt  ($(wc -l < "$OUT/saida_$modo.txt") linhas)"
tail -1 "$OUT/saida_$modo.txt"