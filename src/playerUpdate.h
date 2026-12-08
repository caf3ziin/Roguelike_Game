// ---------------------------------------------------------------------------
// O PLAYER, UM FRAME
// ---------------------------------------------------------------------------
// Tudo que acontece com o player num frame que nao seja desenho: regeneracao
// passiva, animacao de andar, os timers do dash e da invulnerabilidade, a
// leitura do WASD, o disparo do dash e o movimento com colisao.
//
// Saiu inteiro do main(), onde eram 229 linhas soltas no meio do laco.
//
// NAO esta aqui, de proposito, o que estava entremeado no mesmo trecho mas nao
// e player: o ESC e o M sao maquina de estado (trocam de tela), e o brilho de
// cura e o efeito de level up sao efeitos visuais que o main() ainda dispara.

#ifndef PLAYER_UPDATE_H
#define PLAYER_UPDATE_H

// Roda um frame do player. Sem parametro nenhum: tudo que ela toca sao as
// globais GAME e player, e as constantes de ajuste. Chamar uma vez por frame.
//
// Cada pedaco se protege sozinho pelo GAME.gameState - a regeneracao, a
// animacao e o movimento so acontecem em PLAYING, pelo mesmo motivo do relogio
// da run: ficar parado na pausa ou na tela de melhoria nao pode ser uma forma
// de se curar nem de andar de graca.
void updatePlayer();

#endif   // PLAYER_UPDATE_H
