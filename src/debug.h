// ---------------------------------------------------------------------------
// FERRAMENTAS DE DEBUG
// ---------------------------------------------------------------------------
// O que existe so com o modo debug ligado (F1). Com ele desligado, nada daqui
// acontece - e essa e a razao de o modulo existir: tudo que e ferramenta fica
// num lugar so, e da para ler de fora o que o jogo faz e o que o jogo so faz
// quando esta sendo depurado.
//
// Nao confunda com o DESENHO do debug (caixas de colisao, linha de mira, area
// de coleta, a seed na tela), que mora onde o resto do desenho mora: o do
// mundo no worldDraw.cpp, o da tela no userInterface.cpp. Aqui so entram as
// teclas.

#pragma once

// Mostra a seed no console, uma vez por run, no startGame.
void printSeedDebug(unsigned int seed);

// Um frame das teclas de debug: o F1 que liga e desliga o modo, o F2 que troca
// a skin e o CTRL+U que sobe um nivel.
//
// O F1 e a UNICA que funciona com o modo desligado - as outras duas exigem
// `GAME.debugModeON`, e e por isso que elas estao aqui e nao junto das teclas
// de tela: F2 e CTRL+U nao sao do jogo, sao ferramenta.
//
// Chamada sem guarda nenhuma pelo main(), todo frame: a guarda de cada tecla
// esta dentro, junto do motivo dela.
void handleDebugKeys();
