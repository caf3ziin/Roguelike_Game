// ---------------------------------------------------------------------------
// MAPA E COLISAO
// ---------------------------------------------------------------------------
// O mapa e um vetor unico de tiles, de uma dimensao: tileAt() faz a conta de
// (x, y) para indice. Em cima dele vem a colisao, que e toda por caixa alinhada
// aos eixos.
//
// moveWithCollision() e a funcao que importa: ela tenta os dois eixos
// separados, e e por isso que o player desliza na parede em vez de grudar nela.

#ifndef WORLD_COLLISION_H
#define WORLD_COLLISION_H

#include "gameTypes.h"

#include <vector>


// ---- o que este modulo oferece ----
extern std::vector<TileType> tiles;
extern std::vector<Prop> worldProps;
TileType& tileAt(int x, int y);
bool isWall(float x, float y);
Rectangle getHitbox(Vector2 pos, const Collider& c);
bool hitsWall(Vector2 position, const Collider& collider);
Vector2 moveWithCollision(Vector2 position, Vector2 delta, const Collider& collider);

#endif   // WORLD_COLLISION_H
