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
# Roda a suite inteira. Cada teste linka so o que ele inclui; os stubs de
# raylib existem porque os .cpp do jogo chamam TextFormat e companhia sem que
# o teste precise de janela.
SAN="${SAN:--fsanitize=address,undefined}"
ok=0; fail=0

for t in test_*.cpp; do
  n=$(basename "$t" .cpp)
  deps=""
  for d in runProgression powers pathfinding skillTreeDescriptions worldGeneration; do
    grep -q "$d.h" "$t" && deps="$deps $SRC/$d.cpp"
  done
  # Os .cpp do jogo usam TextFormat; os stubs cobrem isso fora da janela.
  # Qualquer teste que puxe powers.h ou um .cpp do jogo pode precisar do
  # TextFormat; o worldGeneration usa tambem GetRandomValue, que mora no stub
  # maior.
  case " $deps $t " in
    *worldGeneration*) deps="$deps raylib_stub.cpp" ;;
    *) deps="$deps tf_stub.cpp" ;;
  esac

  # Os testes de ORCAMENTO DE TEMPO medem contra o build de verdade do
  # build.bat (-g -Wall, sem -O2). Sob ASan+UBSan em -O0 eles medem o
  # sanitizador, nao o jogo: o A* da 0,5 ms no build real e estoura o
  # orcamento so por causa da instrumentacao.
  flags="-O0 -g $SAN"
  case "$n" in
    test_path|test_chase|test_realmap) flags="-g -Wall" ;;
  esac

  if g++ -std=c++17 $flags -I"$SRC" -I"$RL" "$t" $deps -o "/tmp/$n" 2>"/tmp/err_$n"; then
    if "/tmp/$n" >"/tmp/out_$n" 2>&1; then
      printf "  %-22s PASSOU\n" "$n"; ok=$((ok+1))
    else
      printf "  %-22s FALHOU\n" "$n"
      grep -i "FALHOU\|ERROR\|runtime error" "/tmp/out_$n" | head -3 | sed 's/^/      /'
      fail=$((fail+1))
    fi
  else
    printf "  %-22s nao compilou\n" "$n"
    head -3 "/tmp/err_$n" | sed 's/^/      /'
    fail=$((fail+1))
  fi
done

echo
echo "$ok passaram, $fail falharam"
exit $fail
