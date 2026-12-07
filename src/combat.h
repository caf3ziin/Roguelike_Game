// ---------------------------------------------------------------------------
// DANO, CURA E EFEITOS DE ACERTO
// ---------------------------------------------------------------------------
// Todo ponto de vida que entra ou sai passa por aqui. Vale a pena passar por
// estas quatro funcoes em vez de mexer em healthPoints direto: elas e que
// aplicam a defesa, o piso de 1 de dano, a invulnerabilidade depois do tranco e
// o teto da vida maxima.

#ifndef COMBAT_H
#define COMBAT_H

#include "gameTypes.h"


// ---- o que este modulo oferece ----
void spawnImpact(Vector2 position, Vector2 direction);
void damagePlayer(int rawDamage);
void damageEnemyFromPower(Enemy& enemy, int damage, bool fromShrapnel = false);
int powerDamage(float scale);
bool spawnHealthOrb(RunProgress& run);
void healPlayer(int amount);

#endif   // COMBAT_H
