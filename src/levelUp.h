// ---------------------------------------------------------------------------
// A TELA DE MELHORIA DE NIVEL, O LADO QUE NAO E DESENHO
// ---------------------------------------------------------------------------
// Onde as cartas ficam na tela, o sorteio que abre a tela, e o clique que
// escolhe e confirma. O DESENHO fica no userInterface.cpp - aqui e so decisao.
//
// As tres funcoes andam juntas porque dividem o mesmo estado no UI: os
// retangulos das cartas (levelUpCards), se a tela e de poder (levelUpIsPower)
// e se o quadro de status esta aberto (levelUpStatsOpen).

#ifndef LEVEL_UP_H
#define LEVEL_UP_H

#include "gameTypes.h"

// ---------------- TELA DE MELHORIA DE NIVEL ----------------
// Tres cartas lado a lado, centralizadas nos 1280x720. Os retangulos
// moram no UI (uiState.h), porque o desenho e o clique usam os mesmos.
//
// count - quantas cartas esta tela vai ter. Nao e sempre tres: o ramo ESCOLHA
//         da arvore acrescenta uma quarta e uma quinta, e com mais cartas elas
//         estreitam para caber nos 1280.
void layoutLevelUpCards(int count);

// Sorteia 3 melhorias DISTINTAS entre as disponiveis e abre a tela. Nao
// mexe no worldTimeScale: o congelamento vem do proprio gameState, que e
// como a pausa ja funciona.
void openLevelUpScreen();

// O clique na tela de melhoria: marcar uma carta, abrir o quadro de status, e
// confirmar.
//
// frameState - o estado do jogo no COMECO do frame, e nao o de agora. Isso nao
//              e detalhe: confirmar a melhoria troca o gameState na hora, e
//              ler GAME.gameState aqui faria o mesmo clique atravessar para a
//              tela seguinte. O main() tira esse instantaneo no topo do laco
//              justamente por causa disso.
void handleLevelUpChoice(GameState frameState);

// ---- O BRILHO DO LEVEL UP ----
// Um frame da animacao que toca ao subir de nivel, e a porta por onde a tela
// de melhoria abre: quando o ultimo quadro passa, chama o openLevelUpScreen().
//
// O jogo NAO para durante o brilho - o player anda, atira e pode levar dano.
// Dai a guarda na hora de abrir: morrer durante o brilho encerra a partida, e
// a tela de melhoria nao pode subir por cima do game over.
//
// NAO PODE MORAR ONDE O EFEITO NASCE. Quem liga o run.effectPlaying e o
// grantXp(), no runProgression.cpp, que e modulo PURO - nao conhece GAME nem
// player, e catorze testes linkam ele sozinho. Por o contador la obrigaria
// aquele arquivo a ler GAME.gameState e a chamar openLevelUpScreen(), e os
// catorze passariam a arrastar o jogo inteiro atras. Entao o contador mora do
// lado da CONSEQUENCIA dele, que e esta tela.
void updateLevelUpGlow();

#endif   // LEVEL_UP_H
