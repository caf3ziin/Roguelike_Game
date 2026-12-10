#include <iostream>
#include "debug.h"
#include "gameState.h"
#include "runProgression.h"   // grantXp e xpToNextLevel, no CTRL+U
using namespace std;

void printSeedDebug(unsigned int seed) {
    cout << "\nSeed gerada: " << seed << "\n" << endl;
}

// ---- AS TRES TECLAS ----
// Ver o debug.h: a guarda de cada uma esta junto do motivo dela, e so o F1
// funciona com o modo desligado.
void handleDebugKeys() {
    if (IsKeyPressed(KEY_F1)) GAME.debugModeON = (GAME.debugModeON + 1) % 2;
    // ---- F2: TROCA DE SKIN (SO NO DEBUG) ----
    // Antes isto valia sempre; agora e ferramenta de debug e exige o F1
    // ligado, para a skin nao ser trocada no meio de uma run de verdade.
    // a skin nao muda depois que o player morre: a animacao de morte tem que
    // terminar na mesma skin em que a run foi jogada
    if (GAME.debugModeON && IsKeyPressed(KEY_F2) &&
        GAME.gameState != PLAYER_DYING && GAME.gameState != GAME_OVER)
        player.skin = (PlayerSkin)((player.skin + 1) % 3);

    // ---- CTRL+U: SOBE UM NIVEL (SO NO DEBUG) ----
    // Passa pela porta de verdade com exatamente o xp que falta, em vez de
    // mexer em run.level na mao: assim pendingLevelUps, a tela de melhoria
    // e o brilho do level up acontecem igual a um nivel ganho jogando. Um
    // nivel por toque, porque grantXp ja desconta o xp antes de testar o
    // proximo limiar.
    //
    // CTRL+U e nao U sozinho, pelo mesmo motivo do CTRL+F10 do save: tecla
    // solta e facil de apertar sem querer, e aqui o estrago seria pular um
    // nivel no meio de um teste de balanceamento.
    if (GAME.debugModeON && GAME.gameState == PLAYING &&
        IsKeyPressed(KEY_U) &&
        (IsKeyDown(KEY_LEFT_CONTROL) || IsKeyDown(KEY_RIGHT_CONTROL)))
        grantXp(GAME.run, xpToNextLevel(GAME.run.level) - GAME.run.xp);
}
