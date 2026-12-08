// ---------------------------------------------------------------------------
// AS BALAS
// ---------------------------------------------------------------------------
// A cadencia de tiro e as balas que ja estao no ar: o relogio do disparo, o
// nascimento da bala e o passo dela pelo mundo com os acertos.
//
// Saiu inteiro do main(). A unica coisa que o bloco usava de fora era o rumo
// do mouse ja convertido para o mundo, que virou parametro: converter de tela
// para mundo exige a camera, e camera e desenho.

#ifndef PROJECTILES_H
#define PROJECTILES_H

#include "gameTypes.h"

// Roda um frame das balas: adianta o relogio do disparo, cria bala nova se o
// botao estiver pedindo e o relogio deixar, e anda com as que ja existem.
//
// Atirar so acontece com o player vivo; as balas ja no ar seguem andando
// mesmo durante a morte dele, em camera lenta junto com o resto do mundo.
//
// aimWorld - para onde o mouse aponta, em coordenada de MUNDO. E a direcao em
//            que a bala nasce. O mesmo valor que o sopro de dragao recebe, e
//            pelo mesmo motivo: este modulo nao precisa saber que existe uma
//            camera.
void updateProjectiles(Vector2 aimWorld);

#endif   // PROJECTILES_H
