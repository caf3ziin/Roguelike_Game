// Implementacao de economy.h - ver a documentacao dele.

#include "economy.h"
#include "gameState.h"
#include "saveFile.h"

using namespace std;


// Que fatia do ouro em risco o player levaria se a run acabasse AGORA.
float currentGoldKeepRatio() {
    // O facil ja larga menos ouro por drop (1 a 2 em vez de 1 a 3). Cobrar a
    // rampa em cima disso seria castigar duas vezes quem ja esta apanhando.
    if (GAME.difficulty == DIFFICULTY_EASY)
        return 1.0f;

    // Ainda ha chefe a vencer nesta run? Enquanto houver, a rampa para antes
    // dos 100%: os ultimos pontos sao do chefe, e quem fecha e o deposito do
    // bankRunGold. Com os tres mortes nao sobra chefe de quem ganhar isso, e a
    // rampa volta a fechar sozinha.
    const bool bossPending = GAME.bossesKilled < 3;

    return runGoldKeepRatio(GAME.killsSinceBank, bossPending);
}

// Guarda o ouro em risco. Chamado ao matar um chefe: dali em diante aquele
// trecho esta garantido, e a rampa recomeca do zero para o que vier depois.
void bankRunGold() {
    GAME.bankedGold += GAME.runGold;
    GAME.runGold = 0;
    GAME.killsSinceBank = 0;
}

// Fecha a run e credita o ouro de verdade. PORTA UNICA: morrer, abandonar pela
// pausa, sair pela tela de chefe, vencer e ate fechar a janela passam por aqui.
// Ter um lugar so e o que garante que nenhum caminho credite errado nem
// esqueca de creditar - e tambem o que torna a regra explicavel em uma frase.
void cashOutRun() {
    const int payout =
        GAME.bankedGold +
        (int)(GAME.runGold * currentGoldKeepRatio());   // trunca: sempre a favor da casa

    GAME.lastRunEarned = GAME.bankedGold + GAME.runGold;
    GAME.lastRunPayout = payout;

    GAME.gold += payout;

    GAME.bankedGold = 0;
    GAME.runGold = 0;
    GAME.killsSinceBank = 0;

    saveGame();
}
