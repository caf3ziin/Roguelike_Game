// ---------------------------------------------------------------------------
// O ESTADO DA INTERFACE
// ---------------------------------------------------------------------------
// O que a interface precisa lembrar de um frame para o outro: em que pagina a
// tela COMO JOGAR esta, de onde as CONFIGURACOES foram abertas, quanto tempo
// falta do aviso de save apagado.
//
// POR QUE E UM GLOBAL, e nao uma struct passada por parametro: e como este
// projeto ja funciona. `GAME`, `player` e `gen` sao globais desde sempre, e as
// funcoes que sairam do main() ate agora (updatePlayer, updateProjectiles,
// updateEffects) nao recebem parametro nenhum por causa disso. Uma struct de
// contexto passada a cada funcao de desenho seria encanamento em todas as
// chamadas, contra o grao do resto do codigo.
//
// NAO e estado de jogo, e por isso nao mora no GAME: nada aqui dentro muda o
// que acontece na partida. Apagar este arquivo inteiro nao mudaria uma unica
// vida, um unico dano, um unico spawn - so a tela.
//
// Fica num .cpp proprio e nao junto das tres globais do gameState.cpp porque
// a regra daquele arquivo e sobre ordem de construcao entre si, e este struct
// nao toca em nenhuma das tres ao nascer: sao todos valores simples.
//
// Este struct CRESCE a cada fatia do desenho que sai do main(). Hoje tem o que
// as telas de menu precisam.

#ifndef UI_STATE_H
#define UI_STATE_H

#include "gameTypes.h"

struct UiState {
    // Pagina aberta na tela COMO JOGAR.
    int instructionPage = 0;

    // De onde a tela de configuracoes foi aberta: e para ca que o VOLTAR e o
    // ESC devolvem o jogador. Evita precisar de um estado separado so para o
    // menu. E tambem o que decide qual musica continua tocando com as
    // configuracoes abertas - ver audioUpdate().
    GameState settingsReturnState = PAUSED;

    // Tempo restante do aviso de save apagado (CTRL+F10) na tela.
    float saveResetMessageTimer = 0.0f;

    // Quanto tempo ja passou desde que a tela de GAME OVER abriu. E o que faz
    // o preto entrar escurecendo em vez de aparecer de uma vez. Zerado em todo
    // comeco de run e em toda volta ao menu, nao so na morte: se sobrasse
    // valor de uma run anterior, a tela seguinte ja nasceria no escuro.
    float gameOverFadeTimer = 0.0f;
};

extern UiState UI;

#endif   // UI_STATE_H
