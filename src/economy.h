// ---------------------------------------------------------------------------
// OURO DA RUN
// ---------------------------------------------------------------------------
// A regra toda em tres funcoes. O ouro da run fica EM RISCO ate ser depositado,
// e a fatia que o player leva embora sobe com as mortes desde o ultimo
// deposito.
//
// A rampa para abaixo de 100% enquanto houver chefe por matar: os ultimos pontos
// sao do deposito, e deposito acontece ao matar chefe. Ver runGoldBossKeep no
// runProgression.h para o porque.
//
// cashOutRun() e a porta UNICA de saida de run: morte, pausa->menu,
// pausa->reiniciar, tela de chefe, vitoria e fechar a janela passam todos por
// ela. Qualquer caminho novo de fim de run tem que chamar esta funcao, senao o
// ouro da run some sem pagar.

#ifndef ECONOMY_H
#define ECONOMY_H

#include "gameTypes.h"


// ---- o que este modulo oferece ----
float currentGoldKeepRatio();
void bankRunGold();
void cashOutRun();

#endif   // ECONOMY_H
