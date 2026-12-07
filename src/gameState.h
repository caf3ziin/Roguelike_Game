// ---------------------------------------------------------------------------
// ESTADO GLOBAL DO JOGO
// ---------------------------------------------------------------------------
// As tres variaveis que o jogo inteiro le e escreve, e mais nada. Elas moram
// todas no MESMO .cpp por um motivo: a ordem de construcao de variaveis globais
// de arquivos DIFERENTES nao e definida em C++, e separar GAME de player abriria
// a porta para uma delas ser usada antes de existir.
//
// GAME    - estado da partida (tela atual, vetores de entidade, ouro, chefe)
// player  - o jogador, com os stats da run embutidos (ver Players em gameTypes.h)
// gen     - o aleatorio da jogabilidade, semeado com a seed da run no startGame

#ifndef GAME_STATE_H
#define GAME_STATE_H

#include "gameTypes.h"

#include <random>


// ---- o que este modulo oferece ----
extern std::mt19937 gen;
extern GameStructure GAME;
extern Players player;
float getWorldDeltaTime();

#endif   // GAME_STATE_H
