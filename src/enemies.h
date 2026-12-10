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
#include "pathfinding.h"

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

// Roda UM frame de um inimigo: adianta a animacao de andar, resolve o estado
// em que ele esta (morrendo, atacando, parado, vagando ou procurando) e, no
// fim, chama o enemyMovement. Uma chamada por inimigo por frame.
//
// Saiu inteiro do main(), onde era o corpo do laco de inimigos. Recebe o vetor
// e o indice, e nao a referencia direta, pelo mesmo motivo do enemyMovement
// logo acima: o movimento precisa enxergar os vizinhos para se afastar deles.
//
// O inimigo nunca e removido aqui, so marcado - quem limpa a lista e o laco de
// limpeza do main(), e e por isso que a referencia de dentro nunca invalida.
void updateEnemy(std::vector<Enemy>& enemies, int enemyIndex);

// O fim de vida dos inimigos, uma vez por frame e para todos de uma vez.
//
// Faz quatro coisas que so fazem sentido juntas, porque todas dependem da
// contagem de mortes DESTE frame: marca como DYING quem zerou a vida, tira do
// vetor quem terminou a animacao de morte (soltando ouro, xp e o estilhaco),
// despawna quem ficou longe demais, e repoe parte do que morreu.
//
// Separar isso em quatro funcoes exigiria passar a contagem de mortes entre
// elas, que e exatamente o acoplamento que a separacao tentaria evitar.
//
// Ninguem morre DENTRO de um poder ou de uma bala: todos so tiram vida, e e
// aqui que a morte e percebida. Um caminho so para morrer significa que ouro,
// xp, contagem e estilhaco funcionam igual venha o golpe de onde vier.
//
// xpOrbMode - a configuracao de quantos orbes de xp soltar por morte. Vem de
//             fora porque e configuracao, e configuracao mora com as outras no
//             main().
void updateEnemyLifecycle(XpOrbMode xpOrbMode);

// ---- AS LEVAS POR TEMPO ----
// De onde vem a escalada da run: as levas chegam cada vez mais seguidas e com
// mais inimigos, conforme o tempo e a contagem de mortes.
//
// A LEVA NAO TEM TAMANHO PROPRIO: ela preenche uma fatia do que falta para a
// populacao-alvo da dificuldade. Horda cheia, leva vazia. E o que impede o
// mapa de encher sem limite quando o jogador foge em vez de matar.
//
// So roda em PLAYING, pelo mesmo motivo dos relogios: com o jogo pausado, a
// horda nao pode engrossar sozinha.
//
// Chamada DEPOIS do updateRunClocks(), que e de onde sai o GAME.run.elapsed
// que a conta da leva usa neste frame.
void updateEnemyWaves();

#endif   // ENEMIES_H