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
// Nenhuma das duas recebe a camera. Elas desenham em coordenada de mundo e
// pronto; quem abriu o BeginMode2D e o main(), e e ele que sabe da camera.

#ifndef WORLD_DRAW_H
#define WORLD_DRAW_H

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

#endif   // WORLD_DRAW_H
