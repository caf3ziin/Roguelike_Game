// ---------------------------------------------------------------------------
// INIMIGOS: CRIACAO, POPULACAO E IA
// ---------------------------------------------------------------------------
// Tres assuntos, nesta ordem no .cpp:
//
// 1. CRIACAO - createEnemy() monta um inimigo do tipo pedido. A ordem em que as
//    escalas sao aplicadas importa: dificuldade primeiro, depois a escalada da
//    run, depois o pos-vitoria. Trocar a ordem muda o resultado.
//
// 2. POPULACAO - o jogo mira ter enemyTargetPopulation() inimigos vivos, e a
//    leva traz uma fatia do que falta. Matar repoe so uma FRACAO das mortes
//    (enemyRespawnPerKill), senao a horda nunca encolhe.
//
// 3. IA - chaseDirection() tenta linha de visada primeiro, que e de graca, e so
//    chama o A* quando a visada falha. As buscas tem teto por frame.

#ifndef ENEMIES_H
#define ENEMIES_H

#include "gameTypes.h"
#include "Pathfinding.h"

#include <vector>


// ---- o que este modulo oferece ----
// nextEnemyId mora no enemies.cpp: e so o contador que da id unico a cada
// inimigo criado, e ninguem de fora precisa dele.
extern unsigned int nextEnemyId;
Enemy createEnemy(EnemyType type);
EnemyAttackProfile getAttackProfile(EnemyType type);
float getEnemyDeathHoldTime(EnemyType type);
void spawnEnemy(std::vector<Enemy>& enemies, EnemyType type);
int countLivingEnemies(const std::vector<Enemy>& enemies);
int spawnNormalEnemies(std::vector<Enemy>& enemies, int amount,
                       int limit = enemyPopulationCap);
void createEnemies(std::vector<Enemy>& enemies, int enemiesAmount);
PathfindingGrid getPathfindingGrid();
Vector2 chaseDirection(Enemy& enemy, bool isBoss, float deltaTime);
void enemyMovement(std::vector<Enemy>& enemies, int enemyIndex);

#endif   // ENEMIES_H
