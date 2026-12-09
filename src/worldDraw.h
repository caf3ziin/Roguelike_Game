// ---------------------------------------------------------------------------
// O DESENHO DO MUNDO
// ---------------------------------------------------------------------------
// O que e desenhado em coordenada de MUNDO, dentro do BeginMode2D - ao
// contrario do userInterface.cpp, que desenha telas em coordenada de tela.
//
// SAO DUAS FUNCOES SEPARADAS, e nao uma que desenha tudo, pelo mesmo motivo
// que as fez virarem lambdas um dia: a fila ordenada por Y precisa chamar o
// inimigo e o player INTERCALADOS com os props, em ordem que muda a cada
// frame. Quem esta mais abaixo na tela e desenhado por ultimo, senao um
// arbusto aparece por cima de quem esta na frente dele.
//
// As duas de sprite nao recebem a camera: desenham em coordenada de mundo e
// pronto. Quem recebe e o drawWorld(), que abre e fecha o BeginMode2D e
// precisa dela para o grid de debug.

#ifndef WORLD_DRAW_H
#define WORLD_DRAW_H

#include "gameTypes.h"

// Desenha um inimigo do vetor GAME.enemies: a folha de animacao certa para o
// estado dele, com a ancora propria daquela animacao, mais o pisca de dano, a
// barra de vida e, no modo debug, a caixa de colisao.
//
// index - a posicao no vetor, e nao uma referencia, porque e assim que a fila
//         ordenada por Y guarda quem desenhar.
void drawEnemySprite(int index);

// Desenha o player: a folha da skin e do estado atuais, o pisca de
// invulnerabilidade (cuja COR diz de onde veio a imunidade) e, no modo debug,
// a caixa de colisao.
void drawPlayerSprite();

// O MUNDO INTEIRO, um frame. Abre e fecha o BeginMode2D por conta propria.
//
// Desenha, nesta ordem: o chao, os props rasteiros, o grid de colisao (so no
// debug), os drops, as balas, os efeitos, e por fim a FILA ORDENADA POR Y, que
// e onde props, inimigos e player sao intercalados - quem esta mais abaixo na
// tela e desenhado por ultimo.
//
// camera       - para o BeginMode2D e para o grid de colisao do modo debug,
//                que precisa saber que pedaco do mundo cabe na tela.
//
// visibleWorld - o retangulo visivel, usado para nao desenhar o que esta fora
//                da tela. Vem de fora, e nao e recalculado aqui, porque o
//                main() ja o calculou antes do laco de desenho e o mesmo valor
//                tem que servir para tudo que corta pelo que esta visivel.
void drawWorld(Camera2D camera, Rectangle visibleWorld);

#endif   // WORLD_DRAW_H