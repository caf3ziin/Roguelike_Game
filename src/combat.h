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

// ---- O BRILHO DA CURA ----
// Um frame da animacao de faisca que toca quando a vida sobe. Toca uma vez e
// para, em tempo real, sem travar nada: e so aviso visual.
//
// Mora aqui, e nao no effects.cpp, por dois motivos. O effects.cpp e de VETOR
// de coisa que nasce e some; isto e um sinalizador no player, um so. E o
// gemeo dele, o brilho do level up, nao poderia ir para la de jeito nenhum,
// porque ABRE a tela de melhoria - e separar dois efeitos identicos em dois
// arquivos diferentes e pior do que deixar cada um com o seu assunto. O
// assunto deste e a vida subindo, que e o assunto deste arquivo.
//
// Tres lugares ligam esse sinalizador: o healPlayer() aqui, uma carta no
// levelUp.cpp e a segunda chance no runFlow.cpp. Nenhum deles e dono, e e por
// isso que o contador nao mora junto de quem liga.
void updateHealGlow();

#endif   // COMBAT_H
