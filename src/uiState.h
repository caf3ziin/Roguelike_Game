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
#include "uiLayout.h"   // levelUpMaxCards

struct UiState {
    // ---- DUAS DAS TRES CONFIGURACOES ----
    // Volume da musica, em PORCENTAGEM (0 a 100), que e como a tela mostra e
    // como o settings.txt guarda. O audio.cpp recebe o numero e converte.
    // 15 e o padrao de quem nunca abriu as configuracoes.
    int musicVolume = 15;

    // Tela cheia ligada?
    bool fullscreenEnabled = false;

    // A TERCEIRA configuracao, o xpOrbMode, NAO esta aqui de proposito: ela
    // muda quantos orbes de xp cada morte solta, ou seja, mexe no jogo. Este
    // struct so tem coisa que nao mexe (ver o cabecalho). Ela continua local
    // do main(), que a entrega por parametro a quem precisa.

    // ---- ARVORE DE HABILIDADES: ARRASTAR A TELA ----
    // Deslocamento atual da arvore. O clampSkillTreePan() o mantem dentro da
    // imagem de fundo, senao daria para arrastar a arvore para fora da tela.
    Vector2 skillTreePan = { 0.0f, 0.0f };

    // Onde o arraste comecou: a posicao do cursor e o pan daquele instante. O
    // deslocamento e sempre medido do inicio do arraste, e nao somado frame a
    // frame, para o erro nao acumular.
    Vector2 skillTreeDragStart = { 0.0f, 0.0f };
    Vector2 skillTreePanStart = { 0.0f, 0.0f };

    bool skillTreeDragging = false;

    // O cursor chegou a ANDAR durante o arraste? E o que separa arrastar de
    // clicar: soltar o botao sobre um no compra o no, mas soltar depois de ter
    // arrastado nao pode comprar nada - senao todo arraste que terminasse em
    // cima de um no gastaria ouro sem o jogador pedir.
    bool skillTreeDidDrag = false;

    // Pagina aberta na tela COMO JOGAR.
    int instructionPage = 0;

    // De onde a tela de configuracoes foi aberta: e para ca que o VOLTAR e o
    // ESC devolvem o jogador. Evita precisar de um estado separado so para o
    // menu. E tambem o que decide qual musica continua tocando com as
    // configuracoes abertas - ver audioUpdate().
    GameState settingsReturnState = PAUSED;

    // Tempo restante do aviso de save apagado (CTRL+F10) na tela.
    float saveResetMessageTimer = 0.0f;

    // ---- TELA DE MELHORIA DE NIVEL ----
    // As cartas deixaram de ser tres fixas: o ramo ESCOLHA da arvore
    // acrescenta uma quarta e uma quinta. Com mais cartas elas estreitam para
    // caber nos 1280 - por isso a posicao e calculada em vez de escrita a mao.
    Rectangle levelUpCards[levelUpMaxCards] = {};

    // Esta aberto o quadro de status na tela de melhoria? Nao carrega aberto
    // para a tela seguinte: e fechado a cada escolha.
    bool levelUpStatsOpen = false;

    // A tela aberta e de PODER ou de status? E de poder de powerLevelInterval
    // em powerLevelInterval niveis. Mora aqui, e nao dentro de quem sorteia,
    // porque o desenho E o clique precisam saber de que tipo ela e.
    bool levelUpIsPower = false;

    // Quanto tempo ja passou desde que a tela de GAME OVER abriu. E o que faz
    // o preto entrar escurecendo em vez de aparecer de uma vez. Zerado em todo
    // comeco de run e em toda volta ao menu, nao so na morte: se sobrasse
    // valor de uma run anterior, a tela seguinte ja nasceria no escuro.
    float gameOverFadeTimer = 0.0f;
};

extern UiState UI;

#endif   // UI_STATE_H