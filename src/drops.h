// ---------------------------------------------------------------------------
// O QUE FICA NO CHAO
// ---------------------------------------------------------------------------
// Ouro, orbes de vida, orbes de xp e machado: as quatro coisas que o jogo
// deixa cair no mundo esperando o player passar. Todas seguem a mesma regra -
// fora do raio do ima ficam paradas, dentro dele sao puxadas acelerando ate
// encostar.
//
// SAO TRES FUNCOES E NAO UMA de proposito. No main() este trecho tinha a
// chamada dos poderes no meio dele, entre os orbes de vida e o xp, e juntar
// tudo numa funcao so mudaria essa ordem. Ordem de quem machuca quem, num
// frame, nao e detalhe: continua sendo o main() que decide a sequencia.
//
// O playerCenter vem de fora, e nao e recalculado em cada uma, porque as tres
// tem que medir a distancia a partir do MESMO ponto - se divergirem, o ouro e
// o xp passam a ser coletados em raios diferentes sem que nada acuse.

#ifndef DROPS_H
#define DROPS_H

#include "gameTypes.h"

// O ouro no chao: bob, ima e coleta.
void updateGoldDrops(Vector2 playerCenter);

// Os orbes de vida: ima, coleta, e o nascimento de orbe novo quando ha menos
// que o maximo ativo no mapa.
void updateHealthOrbs(Vector2 playerCenter);

// Os orbes de xp e o machado largado pelo chefe.
//
// xpPercentPerLevel - quanto xp a mais por nivel o ramo da arvore da. Vem de
//                     fora porque a tabela de ramos ainda mora no main(), com
//                     ponteiros para campos do player; quando ela sair, este
//                     parametro sai junto.
void updateXpAndAxeDrops(Vector2 playerCenter, int xpPercentPerLevel);

#endif   // DROPS_H
