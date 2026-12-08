// Implementacao de drops.h - ver a documentacao dele.

#include "drops.h"
#include "gameState.h"
#include "combat.h"
#include "economy.h"
#include "sprites.h"
#include "runProgression.h"
#include "tuning.h"

using namespace std;

void updateGoldDrops(Vector2 playerCenter) {
    for (int i = (int)GAME.goldDrops.size() - 1; i >= 0; i--) {
        GoldDrop& drop = GAME.goldDrops[i];

        drop.bobTimer += getWorldDeltaTime();

        float distance = Vector2Distance(drop.position, playerCenter);
        bool collected = distance <= goldPickupRadius;

        if (!collected && distance <= goldMagnetRadius * player.magnetScale) {
            if (drop.pullSpeed < goldPullSpeedStart)
                drop.pullSpeed = goldPullSpeedStart;

            drop.pullSpeed += goldPullAcceleration * getWorldDeltaTime();

            float step = drop.pullSpeed * getWorldDeltaTime();

            if (step >= distance) {
                // o passo passaria do player: coleta em vez de atravessar
                // (protege contra o ouro furar o raio de coleta com FPS baixo)
                collected = true;
            } else {
                Vector2 toPlayer = Vector2Normalize(
                    Vector2Subtract(playerCenter, drop.position));
                drop.position = Vector2Add(drop.position, Vector2Scale(toPlayer, step));
            }
        } else if (!collected) {
            drop.pullSpeed = 0.0f;   // saiu do alcance: para e volta a esperar
        }

        if (collected) {
            // Entra so no ouro EM RISCO. O GAME.gold (que a arvore
            // gasta) so e creditado quando a run fecha, pelo
            // cashOutRun - senao a rampa nao teria o que cortar.
            GAME.runGold += drop.value;
            GAME.goldDrops.erase(GAME.goldDrops.begin() + i);
        }
    }
}

void updateHealthOrbs(Vector2 playerCenter) {
    // ---------------- ORBES DE VIDA NO CHAO ----------------
    // Mesma mecanica do ouro. A diferenca e o relogio: cada um tem
    // um tempo de vida, senao um orbe largado no meio do mato
    // travaria uma das duas vagas pelo resto da run.
    for (int i = (int)GAME.run.healthOrbs.size() - 1; i >= 0; i--) {
        HealthOrb& orb = GAME.run.healthOrbs[i];

        orb.bobTimer += getWorldDeltaTime();
        orb.timeLeft -= getWorldDeltaTime();

        orb.frameTimer += getWorldDeltaTime();
        if (orb.frameTimer >= healthOrbFrameDuration) {
            orb.frameTimer = 0.0f;
            orb.frame = (orb.frame + 1) % effectsSprites.healOrbFrames;
        }

        float distance = Vector2Distance(orb.position, playerCenter);
        bool collected = distance <= healthOrbPickupRadius;

        if (!collected &&
            distance <= healthOrbMagnetRadius * player.magnetScale) {
            if (orb.pullSpeed < healthOrbPullSpeedStart)
                orb.pullSpeed = healthOrbPullSpeedStart;

            orb.pullSpeed += healthOrbPullAcceleration * getWorldDeltaTime();

            float step = orb.pullSpeed * getWorldDeltaTime();

            if (step >= distance) {
                collected = true;
            } else {
                Vector2 toPlayer = Vector2Normalize(
                    Vector2Subtract(playerCenter, orb.position));
                orb.position =
                    Vector2Add(orb.position, Vector2Scale(toPlayer, step));
            }
        } else if (!collected) {
            orb.pullSpeed = 0.0f;
        }

        if (collected) {
            // Cura uma FATIA da vida maxima: com VITALIDADE a vida
            // cresce, e um numero fixo iria perdendo importancia.
            // Minimo 1 para nunca virar um orbe que nao cura nada.
            int healed =
                (int)(player.maxHealthPoints * healthOrbHealFraction);
            if (healed < 1)
                healed = 1;

            healPlayer(healed);
            GAME.run.healthOrbs.erase(GAME.run.healthOrbs.begin() + i);
            continue;
        }

        if (orb.timeLeft <= 0.0f)
            GAME.run.healthOrbs.erase(GAME.run.healthOrbs.begin() + i);
    }

    // Relogio do proximo orbe. So conta quando ha vaga: com os dois
    // no chao o relogio congela, e o proximo so comeca a ser contado
    // depois que um deles sair.
    if ((int)GAME.run.healthOrbs.size() < healthOrbMaxActive) {
        GAME.run.healthOrbTimer -= getWorldDeltaTime();

        if (GAME.run.healthOrbTimer <= 0.0f) {
            spawnHealthOrb(GAME.run);

            uniform_real_distribution<float> ranDelay(
                healthOrbSpawnMin, healthOrbSpawnMax);
            GAME.run.healthOrbTimer = ranDelay(gen);
        }
    }
}

void updateXpAndAxeDrops(Vector2 playerCenter, int xpPercentPerLevel) {
    // ---------------- XP NO CHAO ----------------
    // Mesma mecanica do ouro, com ima um pouco maior e puxada mais
    // forte, porque orbe de xp aparece muito mais.
    for (int i = (int)GAME.run.orbs.size() - 1; i >= 0; i--) {
        XpOrb& orb = GAME.run.orbs[i];

        orb.bobTimer += getWorldDeltaTime();

        float distance = Vector2Distance(orb.position, playerCenter);
        bool collected = distance <= xpPickupRadius;

        if (!collected && distance <= xpMagnetRadius * player.magnetScale) {
            if (orb.pullSpeed < xpPullSpeedStart)
                orb.pullSpeed = xpPullSpeedStart;

            orb.pullSpeed += xpPullAcceleration * getWorldDeltaTime();

            float step = orb.pullSpeed * getWorldDeltaTime();

            if (step >= distance) {
                // o passo passaria do player: coleta em vez de atravessar
                collected = true;
            } else {
                Vector2 toPlayer = Vector2Normalize(
                    Vector2Subtract(playerCenter, orb.position));
                orb.position = Vector2Add(orb.position, Vector2Scale(toPlayer, step));
            }
        } else if (!collected) {
            orb.pullSpeed = 0.0f;   // saiu do alcance: para e volta a esperar
        }

        if (collected) {
            // O ramo EXPERIENCIA da arvore multiplica o xp antes
            // de entrar. Piso de 1 para que nenhum orbe chegue a
            // valer zero por causa do arredondamento.
            int xpGained = (int)(orb.value *
                (1.0f + player.experienceLevel * xpPercentPerLevel / 100.0f));

            if (xpGained < 1)
                xpGained = 1;

            grantXp(GAME.run, xpGained);   // sobe de nivel sozinho se encheu
            GAME.run.orbs.erase(GAME.run.orbs.begin() + i);
        }
    }

    for (int i = (int)GAME.axeDrops.size() - 1; i >= 0; i--) {
        AxeDrop& drop = GAME.axeDrops[i];
        drop.bobTimer += getWorldDeltaTime();

        if (Vector2Distance(drop.position, playerCenter) <= axePickupRadius) {
            GAME.axeDrops.erase(GAME.axeDrops.begin() + i);
            GAME.axeOwned = true;
        }
    }
}
