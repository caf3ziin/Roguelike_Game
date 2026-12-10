// ---------------------------------------------------------------------------
// POSICAO E TAMANHO DE TUDO NA INTERFACE
// ---------------------------------------------------------------------------
// Todo retangulo de janela, painel e botao do jogo, num lugar so. Antes eram
// variaveis locais do main(), espalhadas por umas duzentas linhas de setup:
// mexer na posicao de um botao exigia achar o botao dentro de um arquivo de
// 7000 linhas.
//
// Tudo em coordenada VIRTUAL de 1280x720. O jogo e desenhado nessa resolucao
// numa textura e depois esticado para o tamanho real da janela, e o
// SetMouseOffset/SetMouseScale faz o GetMousePosition() devolver nessa mesma
// escala. Por isso um retangulo daqui serve para desenhar E para testar
// clique, sem conversao nenhuma.
//
// inline constexpr: sao constantes de compilacao, entao nao ha copia por
// arquivo nem custo em tempo de execucao.
//
// Ao acrescentar tela nova, ponha os retangulos dela aqui e deixe no main() so
// o que for ESTADO (qual pagina esta aberta, qual aba, quanto esta arrastado).

#ifndef UI_LAYOUT_H
#define UI_LAYOUT_H

#include "raylib.h"
#include "gameTypes.h"

// Atalho para o centro da tela virtual. As medidas abaixo que dependem dele
// (a pilha de botoes do menu) saem daqui, e nao de GAME.screen, para poderem
// ser constantes de compilacao.
inline constexpr Vector2 uiScreenCenter = GameStructure::WindowConfig::Center;


inline constexpr Rectangle gameOverWindow = { 440.0f, 230.0f, 400.0f, 260.0f };

inline constexpr Rectangle gameOverMenuButton = { 490.0f, 390.0f, 300.0f, 55.0f };

    // ---- TELA DE VITORIA ----
    // Dois botoes lado a lado: um fecha a run, o outro segue jogando com os
    // inimigos apertando sozinhos dali em diante.
    // ---- TELA DE CHEFE DERROTADO ----
    // Mesma forma da de vitoria, menor: e um respiro no meio da run, nao um fim.
inline constexpr Rectangle bossWindow = { 340.0f, 190.0f, 600.0f, 340.0f };

inline constexpr Rectangle bossContinueButton = { 375.0f, 430.0f, 260.0f, 56.0f };

inline constexpr Rectangle bossMenuButton = { 645.0f, 430.0f, 260.0f, 56.0f };

inline constexpr Rectangle victoryWindow = { 300.0f, 150.0f, 680.0f, 420.0f };

inline constexpr Rectangle victoryContinueButton = { 340.0f, 470.0f, 290.0f, 56.0f };

inline constexpr Rectangle victoryMenuButton = { 650.0f, 470.0f, 290.0f, 56.0f };

    // Os cinco botoes do menu, empilhados a partir de um ponto so: mexendo no
    // menuButtonTop ou no menuButtonStep a pilha inteira se reajusta.
inline constexpr float menuButtonTop = uiScreenCenter.y - 90.0f;

inline constexpr float menuButtonStep = 80.0f;

inline constexpr float menuButtonW = 240.0f;

inline constexpr float menuButtonH = 60.0f;

inline constexpr Rectangle startButton = {
        uiScreenCenter.x - menuButtonW / 2.0f,
        menuButtonTop, menuButtonW, menuButtonH
    };

inline constexpr Rectangle statusTreeButton = {
        uiScreenCenter.x - menuButtonW / 2.0f,
        menuButtonTop + menuButtonStep, menuButtonW, menuButtonH
    };

inline constexpr Rectangle instructionsButton = {
        uiScreenCenter.x - menuButtonW / 2.0f,
        menuButtonTop + menuButtonStep * 2, menuButtonW, menuButtonH
    };

inline constexpr Rectangle menuSettingsButton = {
        uiScreenCenter.x - menuButtonW / 2.0f,
        menuButtonTop + menuButtonStep * 3, menuButtonW, menuButtonH
    };

inline constexpr Rectangle quitButton = {
        uiScreenCenter.x - menuButtonW / 2.0f,
        menuButtonTop + menuButtonStep * 4, menuButtonW, menuButtonH
    };

// ---- A ARVORE DE HABILIDADES ----
// O centro da arvore na imagem de fundo (1376x768), nao no meio da tela: e o
// ponto de onde todos os ramos saem.
inline constexpr Vector2 statusTreeCenter = { 700.0f, 430.0f };

inline constexpr float statusNodeRadius = 12.0f;

// O espacamento encolheu de ~110 para 48 quando os ramos passaram de tres nos
// para ate seis: com o antigo, os ramos de seis nos saiam da imagem de fundo.
inline constexpr float skillNodeSpacing = 48.0f;

inline constexpr float skillTreeZoom = 1.6f;

inline constexpr Rectangle statusTreeBackButton = { 20.0f, 20.0f, 140.0f, 45.0f };

    // ---- TELA DE INSTRUCOES ----
inline constexpr Rectangle instructionsPanel = { 220.0f, 60.0f, 840.0f, 600.0f };

inline constexpr Rectangle instructionsBackButton = { 490.0f, 585.0f, 300.0f, 50.0f };

    // Setas de troca de pagina, ladeando o indicador "1/3".
inline constexpr Rectangle instructionsPrevButton = { 420.0f, 585.0f, 50.0f, 50.0f };

inline constexpr Rectangle instructionsNextButton = { 810.0f, 585.0f, 50.0f, 50.0f };

    // Fica abaixo das cartas e so responde depois que uma delas e marcada.
inline constexpr Rectangle levelUpConfirmButton = { 490.0f, 538.0f, 300.0f, 54.0f };

    // Abre e fecha o quadro de status por cima da tela de melhoria. No canto,
    // longe das cartas: quem nao quiser nem repara que existe.
inline constexpr Rectangle levelUpStatsButton = { 40.0f, 548.0f, 210.0f, 44.0f };

    // Mesma altura da versao da pausa, pelo mesmo motivo. Comeca em x=384, que
    // deixa o proprio botao VER STATUS (x 40..250) de fora - senao abrir o
    // quadro cobriria o botao de fechar.
inline constexpr Rectangle levelUpStatsPanel = { 384.0f, 58.0f, 512.0f, 588.0f };

inline constexpr Rectangle pauseWindow = { 440.0f, 150.0f, 400.0f, 420.0f };

    // Alto o bastante para o pior caso: 14 linhas de stat mais os seis
    // poderes no nivel maximo (511px de conteudo).
    // Cresceu junto com o conteudo: com as secoes separando os grupos, o pior
    // caso (19 linhas, 5 titulos, os 4 slots de poder cheios) pede 579px. Fica
    // ao LADO da janela de pausa, com 12px de folga, entao os botoes dela
    // continuam livres.
inline constexpr Rectangle pauseStatsPanel = { 852.0f, 58.0f, 398.0f, 588.0f };

inline constexpr Rectangle resumeButton = { 490.0f, 260.0f, 300.0f, 55.0f };

inline constexpr Rectangle restartButton = { 490.0f, 330.0f, 300.0f, 55.0f };

inline constexpr Rectangle menuButton = { 490.0f, 400.0f, 300.0f, 55.0f };

inline constexpr Rectangle settingsButton = { 490.0f, 470.0f, 300.0f, 55.0f };

inline constexpr Rectangle settingsBackButton = { 490.0f, 500.0f, 300.0f, 55.0f };

    // ---- TELA DE DIFICULDADE ----
    // Tres cartas lado a lado, no mesmo desenho das cartas de melhoria de
    // nivel, que o player ja conhece.
inline constexpr Rectangle difficultyPanel = { 220.0f, 120.0f, 840.0f, 440.0f };

inline constexpr float difficultyCardW = 240.0f;

inline constexpr float difficultyCardH = 230.0f;

inline constexpr float difficultyCardGap = 30.0f;

inline constexpr float difficultyCardY = 230.0f;

inline constexpr float difficultyFirstCardX =
        uiScreenCenter.x - (difficultyCardW * 3 + difficultyCardGap * 2) / 2.0f;

// O retangulo da carta de dificuldade de indice i. As tres saem do mesmo
// ponto de partida, entao mexer no difficultyFirstCardX desloca a fileira
// inteira junta.
//
// E funcao e nao array de propriedade: um array dimensionado por
// DIFFICULTY_COUNT fica zerado em silencio no dia em que uma quarta
// dificuldade entrar no enum sem entrar na tabela. A funcao nao tem como
// ficar desencontrada do enum.
inline Rectangle difficultyCard(int index) {
    return {
        difficultyFirstCardX + (difficultyCardW + difficultyCardGap) * index,
        difficultyCardY, difficultyCardW, difficultyCardH
    };
}

inline constexpr Rectangle difficultyBackButton = { 490.0f, 500.0f, 300.0f, 48.0f };

inline constexpr Rectangle musicSlider = { 500.0f, 330.0f, 280.0f, 8.0f };

inline constexpr Rectangle musicSliderHitArea = { 475.0f, 300.0f, 330.0f, 70.0f };

    // Caixa de "Tela Cheia". A area clicavel inclui o texto ao lado, porque
    // acertar um quadradinho de 26px com o mouse e chato.
inline constexpr Rectangle fullscreenBox = { 500.0f, 408.0f, 26.0f, 26.0f };

inline constexpr Rectangle fullscreenHitArea = { 495.0f, 403.0f, 290.0f, 36.0f };

    // Caixa de "orbes de xp divididos". Marcada = muitos orbes de 1 xp;
    // desmarcada = um orbe so com o valor inteiro, que pesa bem menos quando
    // a tela enche de inimigo.
inline constexpr Rectangle xpOrbModeBox = { 500.0f, 448.0f, 26.0f, 26.0f };

inline constexpr Rectangle xpOrbModeHitArea = { 495.0f, 443.0f, 290.0f, 36.0f };

#endif   // UI_LAYOUT_H
