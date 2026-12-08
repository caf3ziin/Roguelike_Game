// Implementacao de powersRuntime.h - ver a documentacao dele.

#include "powersRuntime.h"
#include "gameState.h"
#include "combat.h"
#include "worldCollision.h"

using namespace std;

void updatePowers(Vector2 playerCenter, Vector2 aimWorld) {
    // No main() este bloco ficava dentro de um if (GAME.gameState == PLAYING)
    // que, por sua vez, ja estava dentro de outro identico - a trava era
    // redundante e nunca podia ser falsa. Ela vem para ca em vez de ser
    // jogada fora: aqui ela deixa de ser redundante e passa a ser o que faz
    // esta funcao poder ser chamada de qualquer ponto do laco sem susto.
    if (GAME.gameState != PLAYING)
        return;

    PowerRuntime& powers = GAME.powers;
    const float delta = getWorldDeltaTime();

    // Os relogios do que ja foi disparado correm sempre, mesmo
    // sem o poder: assim o ultimo efeito na tela termina de
    // desenhar em vez de ficar congelado.
    powers.auraFlash      = fmaxf(0.0f, powers.auraFlash - delta);
    powers.lightningFlash = fmaxf(0.0f, powers.lightningFlash - delta);
    powers.shrapnelFlash  = fmaxf(0.0f, powers.shrapnelFlash - delta);
    powers.shrapnelTimer  = fmaxf(0.0f, powers.shrapnelTimer - delta);
    powers.dragonFlash    = fmaxf(0.0f, powers.dragonFlash - delta);
    powers.whipFlash      = fmaxf(0.0f, powers.whipFlash - delta);

    for (Enemy& enemy : GAME.enemies)
        enemy.orbitHitTimer = fmaxf(0.0f, enemy.orbitHitTimer - delta);

    // ---- ORBITA ----
    const int orbitLevel = powers.level[POWER_ORBIT];

    if (orbitLevel > 0) {
        powers.orbitAngle += orbitSpeed[orbitLevel - 1] * delta;

        const int orbs = orbitOrbCount[orbitLevel - 1];
        const float radius = orbitRadius[orbitLevel - 1];
        const int damage = powerDamage(orbitDamageScale[orbitLevel - 1]);

        for (int orb = 0; orb < orbs; orb++) {
            const float angle =
                powers.orbitAngle + (2.0f * PI * orb) / orbs;

            const Vector2 orbPosition = {
                playerCenter.x + cosf(angle) * radius,
                playerCenter.y + sinf(angle) * radius
            };

            for (Enemy& enemy : GAME.enemies) {
                if (enemy.enemyState == EnemyState::DYING)
                    continue;

                if (enemy.orbitHitTimer > 0.0f)
                    continue;

                if (Vector2Distance(orbPosition, enemy.body.position) <=
                    orbitOrbSize + 16.0f) {
                    damageEnemyFromPower(enemy, damage);
                    enemy.orbitHitTimer = orbitHitCooldown;
                }
            }
        }
    }

    // ---- AURA ----
    const int auraLevel = powers.level[POWER_AURA];

    if (auraLevel > 0) {
        powers.auraTimer -= delta;

        if (powers.auraTimer <= 0.0f) {
            powers.auraTimer = auraTickTime[auraLevel - 1];
            powers.auraFlash = auraTickTime[auraLevel - 1] * 0.5f;

            const float radius = auraRadius[auraLevel - 1];
            const int damage = powerDamage(auraDamageScale[auraLevel - 1]);

            for (Enemy& enemy : GAME.enemies) {
                if (enemy.enemyState == EnemyState::DYING)
                    continue;

                if (Vector2Distance(playerCenter, enemy.body.position) <= radius)
                    damageEnemyFromPower(enemy, damage);
            }
        }
    }

    // ---- RELAMPAGO ----
    const int lightningLevel = powers.level[POWER_LIGHTNING];

    if (lightningLevel > 0) {
        powers.lightningTimer -= delta;

        if (powers.lightningTimer <= 0.0f) {
            powers.lightningTimer = lightningInterval[lightningLevel - 1];

            const int damage =
                powerDamage(lightningDamageScale[lightningLevel - 1]);
            const int strikes = lightningTargets[lightningLevel - 1];

            // Sorteia entre os que estao no alcance, em vez de
            // pegar sempre o mais perto: do contrario o raio
            // viraria um segundo tiro, mirando sempre o mesmo.
            int candidates[256];
            int candidateCount = 0;

            for (int e = 0; e < (int)GAME.enemies.size() &&
                            candidateCount < 256; e++) {
                const Enemy& enemy = GAME.enemies[e];

                if (enemy.enemyState == EnemyState::DYING)
                    continue;

                if (Vector2Distance(playerCenter, enemy.body.position) <=
                    lightningRange)
                    candidates[candidateCount++] = e;
            }

            for (int strike = 0; strike < strikes && candidateCount > 0; strike++) {
                uniform_int_distribution<int> ranTarget(0, candidateCount - 1);
                const int picked = ranTarget(gen);

                Enemy& target = GAME.enemies[candidates[picked]];
                damageEnemyFromPower(target, damage);

                powers.lightningTo = target.body.position;
                powers.lightningFlash = lightningFlashTime;

                candidates[picked] = candidates[--candidateCount];
            }
        }
    }

    // ---- SOPRO DE DRAGAO ----
    const int dragonLevel = powers.level[POWER_DRAGON_BREATH];

    if (dragonLevel > 0) {
        powers.dragonTimer -= delta;

        if (powers.dragonTimer <= 0.0f) {
            powers.dragonTimer = dragonInterval[dragonLevel - 1];
            powers.dragonFlash = dragonFlashTime;

            // Direcao do mouse no mundo: e o unico poder que o
            // player aponta.
            Vector2 direction = Vector2Subtract(aimWorld, playerCenter);

            if (Vector2Length(direction) < 0.001f)
                direction = { 1.0f, 0.0f };

            direction = Vector2Normalize(direction);
            powers.dragonDirection = direction;

            const float range = dragonRange[dragonLevel - 1];
            const int damage = powerDamage(dragonDamageScale[dragonLevel - 1]);
            const float cosLimit = cosf(dragonHalfAngle * DEG2RAD);

            for (Enemy& enemy : GAME.enemies) {
                if (enemy.enemyState == EnemyState::DYING)
                    continue;

                const Vector2 toEnemy =
                    Vector2Subtract(enemy.body.position, playerCenter);
                const float distance = Vector2Length(toEnemy);

                if (distance > range || distance < 0.001f)
                    continue;

                // Dentro do cone: o produto escalar entre a
                // direcao do sopro e a direcao do inimigo da o
                // cosseno do angulo entre os dois. Comparar
                // cossenos evita um acos por inimigo.
                const Vector2 toEnemyNormalized =
                    Vector2Scale(toEnemy, 1.0f / distance);

                if (Vector2DotProduct(direction, toEnemyNormalized) >= cosLimit)
                    damageEnemyFromPower(enemy, damage);
            }
        }
    }

    // ---- CHICOTE ----
    const int whipLevel = powers.level[POWER_WHIP];

    if (whipLevel > 0) {
        powers.whipTimer -= delta;

        if (powers.whipTimer <= 0.0f) {
            powers.whipTimer = whipInterval[whipLevel - 1];
            powers.whipFlash = whipFlashTime;

            const float length = whipLength[whipLevel - 1];
            const int damage = powerDamage(whipDamageScale[whipLevel - 1]);

            // Bate dos dois lados ao mesmo tempo: dois
            // retangulos deitados, um para cada lado.
            const Rectangle lashes[2] = {
                { playerCenter.x, playerCenter.y - whipHeight / 2.0f,
                  length, whipHeight },
                { playerCenter.x - length, playerCenter.y - whipHeight / 2.0f,
                  length, whipHeight }
            };

            for (Enemy& enemy : GAME.enemies) {
                if (enemy.enemyState == EnemyState::DYING)
                    continue;

                const Rectangle hitbox =
                    getHitbox(enemy.body.position, enemy.body.collider);

                if (CheckCollisionRecs(lashes[0], hitbox) ||
                    CheckCollisionRecs(lashes[1], hitbox))
                    damageEnemyFromPower(enemy, damage);
            }
        }
    }
}

void fireShrapnel(const Enemy& enemy) {
    const int shrapnelLevel = GAME.powers.level[POWER_SHRAPNEL];

    // Tres travas, e as tres fazem falta: a espera impede o
    // estouro continuo numa horda, o marcador corta a reacao em
    // cadeia, e a escala (agora magica) segurou o numero.
    if (shrapnelLevel > 0 &&
        GAME.powers.shrapnelTimer <= 0.0f &&
        !enemy.lastHitWasShrapnel) {
        GAME.powers.shrapnelTimer = shrapnelCooldown[shrapnelLevel - 1];
        const float radius = shrapnelRadius[shrapnelLevel - 1];
        const int damage =
            powerDamage(shrapnelDamageScale[shrapnelLevel - 1]);

        for (Enemy& neighbour : GAME.enemies) {
            if (neighbour.enemyState == EnemyState::DYING)
                continue;

            if (neighbour.id == enemy.id)
                continue;   // o proprio morto nao se fere

            if (Vector2Distance(neighbour.body.position,
                                enemy.body.position) <= radius)
                damageEnemyFromPower(neighbour, damage, true);
        }

        GAME.powers.shrapnelAt = enemy.body.position;
        GAME.powers.shrapnelRadiusDrawn = radius;
        GAME.powers.shrapnelFlash = shrapnelFlashTime;
    }
}