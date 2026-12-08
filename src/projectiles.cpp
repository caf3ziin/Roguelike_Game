// Implementacao de projectiles.h - ver a documentacao dele.

#include "projectiles.h"
#include "gameState.h"
#include "worldCollision.h"
#include "combat.h"
#include "enemies.h"
#include "tuning.h"
#include "runProgression.h"

using namespace std;

void updateProjectiles(Vector2 aimWorld) {
    // ---------------- CADENCIA DE TIRO ----------------
    // O timer conta pra baixo todo frame e so libera outro disparo
    // quando chega a zero. Segurando o botao, sai uma rajada no ritmo
    // do attackDelay; como ele comeca em zero, o primeiro tiro e imediato.
    if (player.attackTimer > 0.0f)
        player.attackTimer -= getWorldDeltaTime();

    // atirar so enquanto vivo; as balas ja no ar seguem na camera lenta
    if (GAME.gameState == PLAYING && player.attackTimer <= 0.0f &&
        IsCursorOnScreen() && IsMouseButtonDown(MOUSE_BUTTON_LEFT)) {
        player.attackTimer = player.attackDelay;

        Vector2 shotDirection =
            Vector2Subtract(aimWorld, player.body.position);
        float shotLength = Vector2Length(shotDirection);

        if (shotLength > 0.0f) {
            shotDirection = Vector2Scale(shotDirection, 1.0f / shotLength);

            // Leque do tiro multiplo: com uma bala so ela sai reta na
            // mira; com mais, elas se abrem simetricamente em volta
            // dela, entao o centro do leque e sempre o cursor.
            const float shotSpreadStep = 9.0f;   // graus entre uma bala e a seguinte
            const float firstShotAngle =
                -shotSpreadStep * (player.projectileCount - 1) / 2.0f;

            for (int shot = 0; shot < player.projectileCount; shot++) {
                Projectile p;
                p.body.position = Vector2Add(player.body.position, player.projectileOffset);
                p.body.speed    = 10.0f;
                p.direction     = Vector2Rotate(shotDirection,
                    (firstShotAngle + shotSpreadStep * shot) * DEG2RAD);
                // O damageScale e o corte do SMG. Fica aqui, e nao no
                // attackPower, para as melhorias de dano continuarem
                // somando no valor cheio. Minimo 1: nunca vira tiro de
                // dano zero por arredondamento.
                p.damage        = (int)(player.attackPower * player.damageScale);
                if (p.damage < 1)
                    p.damage = 1;
                // life ja era o contador de quantos inimigos a bala
                // aguenta antes de sumir: o perfurante so soma nele.
                p.life          = 1 + player.projectilePierce;
                p.maxRange      = player.projectileRange;
                p.body.collider.offset = { 0, 0 };
                p.body.collider.size = { 10, 8 };
                GAME.projectiles.push_back(p);
            }
        }
    }

    // Botao direito usa o machado sem substituir a arma a distancia.
    if (GAME.gameState == PLAYING && GAME.axeOwned &&
        IsCursorOnScreen() && IsMouseButtonPressed(MOUSE_BUTTON_RIGHT) &&
        GAME.axeCooldownTimer <= 0.0f) {
        Vector2 attackDirection =
            Vector2Subtract(aimWorld, player.body.position);
        float attackLength = Vector2Length(attackDirection);

        if (attackLength > 0.0f) {
            attackDirection = Vector2Scale(attackDirection, 1.0f / attackLength);
            GAME.axeSwingDirection = attackDirection;
            float attackCos = cosf(axeAttackAngle * DEG2RAD);
            GAME.axeCooldownTimer = axeAttackCooldown;
            GAME.axeSwingTimer = axeSwingDuration;

            for (int i = (int)GAME.enemies.size() - 1; i >= 0; i--) {
                Enemy& enemy = GAME.enemies[i];

                if (enemy.enemyState == EnemyState::DYING)
                    continue;

                Vector2 toEnemy =
                    Vector2Subtract(enemy.body.position, player.body.position);
                float distance = Vector2Length(toEnemy);

                if (distance > 0.0f && distance <= axeAttackRange) {
                    Vector2 enemyDirection =
                        Vector2Scale(toEnemy, 1.0f / distance);
                    float directionDot =
                        Vector2DotProduct(attackDirection, enemyDirection);

                    if (directionDot >= attackCos) {
                        enemy.healthPoints -= axeDamage(player);
                        enemy.lastHitWasShrapnel = false;
                        enemy.hitFlashTimer = enemyHitFlashTime;
                        enemy.hitAnimTimer = enemyHitAnimTime;
                    }
                }
            }
        }
    }

    for (int i = (int)GAME.projectiles.size() - 1; i >= 0; i--) {
        Projectile& bullet = GAME.projectiles[i];

        bullet.screenTime += getWorldDeltaTime();

        // Colisão das balas com os inimigos
        for (int j = (int)GAME.enemies.size() - 1; j >= 0; j--) {
            Enemy& enemy = GAME.enemies[j];

            // quem esta morrendo perdeu a hitbox: a bala passa direto
            // (zerar o collider nao basta - CheckCollisionRecs ainda
            //  acusa colisao para um retangulo degenerado por dentro de outro)
            if (enemy.enemyState == EnemyState::DYING)
                continue;

            Rectangle bulletBox = getHitbox(bullet.body.position, bullet.body.collider);
            Rectangle enemyBox  = getHitbox(enemy.body.position, enemy.body.collider);

            // Um acerto por inimigo, por bala. A bala que sobrevive ao
            // primeiro alvo segue sobreposta a ele por varios frames,
            // entao sem o alreadyHit ela consumiria a perfuracao toda
            // no mesmo inimigo e nunca chegaria no segundo.
            if (CheckCollisionRecs(bulletBox, enemyBox) &&
                !bullet.alreadyHit(enemy.id)) {
                bullet.markHit(enemy.id);
                bullet.life--;
                enemy.healthPoints -= bullet.damage;
                enemy.lastHitWasShrapnel = false;
                enemy.hitAnimTimer = enemyHitAnimTime;
                enemy.hitFlashTimer = enemyHitFlashTime;

                // A faisca nasce no CENTRO DA SOBREPOSICAO das duas
                // hitboxes, e nao no centro da bala: assim aparece
                // encostada no inimigo, e nao dentro dele.
                Rectangle overlap = GetCollisionRec(bulletBox, enemyBox);
                spawnImpact(
                    (Vector2){ overlap.x + overlap.width / 2.0f,
                               overlap.y + overlap.height / 2.0f },
                    bullet.direction);
            }

            if (bullet.life <= 0) break;
        }

        // Fim de linha: acabou o alcance, ou ja atravessou todos os
        // inimigos que aguentava. O tempo de tela continua como rede
        // de seguranca, para nenhuma bala ficar presa no vetor caso o
        // alcance seja ajustado para um valor absurdo.
        if (bullet.travelled >= bullet.maxRange ||
            bullet.screenTime > 10.0f || bullet.life <= 0) {
            GAME.projectiles.erase(GAME.projectiles.begin() + i);
            continue;
        }

        const float bulletStep = bullet.body.speed * GAME.worldTimeScale;

        Vector2 nextBulletPosition = Vector2Add(bullet.body.position,
            Vector2Scale(bullet.direction, bulletStep));

        // A bala para na arvore/pedra em vez de atravessar. A faisca
        // sai na posicao ANTERIOR, que e a ultima fora do obstaculo -
        // na nova ela ja estaria enfiada dentro do tronco.
        if (hitsWall(nextBulletPosition, bullet.body.collider)) {
            spawnImpact(bullet.body.position, bullet.direction);
            GAME.projectiles.erase(GAME.projectiles.begin() + i);
            continue;
        }

        bullet.body.position = nextBulletPosition;
        bullet.travelled += bulletStep;
    }
}
