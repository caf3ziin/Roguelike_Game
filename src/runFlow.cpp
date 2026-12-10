// Implementacao de runFlow.h - ver a documentacao dele.

#include "runFlow.h"
#include "gameState.h"
#include "worldGeneration.h"
#include "worldCollision.h"
#include "enemies.h"
#include "sprites.h"
#include "skillTree.h"
#include "audio.h"
#include "runProgression.h"
#include "tuning.h"
#include "debug.h"
#include "uiState.h"
#include "economy.h"     // cashOutRun e bankRunGold: o fim da run credita ouro
#include "raymath.h"     // Clamp, na rampa da camera lenta

#include <ctime>

using namespace std;

void startGame() {
    unsigned int seed = (unsigned int)time(nullptr);
    SetRandomSeed(seed);
    gen.seed(seed);
    GAME.seed = seed;
    printSeedDebug(GAME.seed);

    GAME.projectiles.clear();
    GAME.goldDrops.clear();
    GAME.axeDrops.clear();
    GAME.impacts.clear();        // senao a run nova comeca com efeitos da anterior
    GAME.dashTrails.clear();
    GAME.afterimages.clear();
    GAME.axeOwned = false;
    GAME.axeDropped = false;
    GAME.axeCooldownTimer = 0.0f;
    GAME.axeSwingTimer = 0.0f;
    GAME.axeSwingDirection = { 1.0f, 0.0f };
    GAME.runGold = 0;
    GAME.normalEnemiesKilled = 0;
    GAME.bossesSpawned = 0;
    GAME.bossesKilled = 0;
    GAME.bossAlive = false;
    GAME.bossScreenPending = false;
    GAME.bankedGold = 0;
    GAME.killsSinceBank = 0;
    GAME.respawnCarry = 0.0f;
    GAME.revivesLeft = player.reviveLevel;   // recarrega a cada run
    GAME.victoryLaps = 0;
    GAME.victoryElapsed = 0.0f;
    GAME.powers.reset();   // nenhum poder atravessa de uma run para a outra

    // Primeira leva so depois do intervalo cheio: a run comeca com os
    // inimigos iniciais e da um respiro antes da horda engrossar.
    GAME.spawnTimer = enemySpawnInterval(0, 0.0f);

    // Primeiro orbe de vida sorteado como todos os outros. O reset do
    // RunProgress zera a lista; o relogio e sorteado aqui, que e onde mora
    // o gerador.
    {
        uniform_real_distribution<float> ranFirstOrb(
            healthOrbSpawnMin, healthOrbSpawnMax);
        GAME.run.healthOrbTimer = ranFirstOrb(gen);
    }

    // ---------------- RESET DA PROGRESSAO DA RUN ----------------
    // Toda run comeca no nivel 1, sem xp e sem nenhuma melhoria de nivel.
    GAME.run.reset();

    // Ataque, defesa e velocidade voltam a ser SO o que a loja comprou: o
    // applySkillLevels recalcula a partir dos niveis salvos, apagando
    // qualquer ganho de nivel da run anterior.
    applySkillLevels();

    // Os demais nao passam pela loja, entao voltam ao valor de fabrica do
    // struct - tirado de um Players novo em vez de numeros repetidos aqui,
    // para nao sair de sincronia se os padroes mudarem.
    const Players playerDefaults;

    // maxHealthPoints NAO entra nesta lista: ele passou a vir da arvore
    // (ramo VITALIDADE) e quem o calcula e o applySkillLevels, logo acima.
    // Zerar aqui apagaria o ramo inteiro em silencio - a vida voltaria a
    // 100 toda run e o player nunca entenderia por que pagou por ela.
    player.attackDelay      = playerDefaults.attackDelay;
    player.dashCooldown     = playerDefaults.dashCooldown;
    player.projectileCount  = playerDefaults.projectileCount;
    player.projectilePierce = playerDefaults.projectilePierce;
    player.dashDamage       = playerDefaults.dashDamage;
    player.lifeSteal        = playerDefaults.lifeSteal;
    player.magnetScale      = playerDefaults.magnetScale;
    player.damageScale      = playerDefaults.damageScale;
    player.healthRegen      = playerDefaults.healthRegen;
    player.regenCarry       = playerDefaults.regenCarry;
    player.projectileRange  = playerDefaults.projectileRange;

    // Depois do reset acima, senao a vida cheia seria a da run passada.
    player.healthPoints = player.maxHealthPoints;
    player.body.speed = (float)player.speed;
    player.body.position = GAME.world.Center;
    player.facingLeft = false;
    player.attackTimer = 0.0f;         // sem cooldown herdado da run passada
    player.dashTimer = 0.0f;
    player.dashCooldownTimer = 0.0f;
    player.invulnerableTimer = 0.0f;   // senao a run nova comeca imune
    player.hitFlashTimer = 0.0f;
    player.afterimageDistance = 0.0f;
    player.dashBarFade = 0.0f;
    player.deathTimer = 0.0f;
    player.deathHoldTimer = 0.0f;
    player.healEffectPlaying = false;   // senao a run nova comeca brilhando
    player.healEffectFrame = 0;
    player.healEffectTimer = 0.0f;
    setPlayerAnimation(PLAYER_IDLE);
    player.currentFrame = 0;
    player.frameTimer = 0.0f;
    GAME.worldTimeScale = 1.0f;
    UI.gameOverFadeTimer = 0.0f;

    WorldGenConfig worldConfig;
    worldConfig.tileSize         = GAME.TILE;
    worldConfig.mapWidthInTiles  = GAME.MAP_W;
    worldConfig.mapHeightInTiles = GAME.MAP_H;
    worldConfig.playerSpawn      = GAME.world.Center;

    generateWorld(worldProps, tiles, worldConfig, seed);

    GAME.enemies.clear();
    // Quantos ja estao no mapa quando a run comeca: sai da dificuldade.
    // Com o spawn em anel eles nascem TODOS em volta do player, entao este
    // numero e o peso dos primeiros segundos.
    createEnemies(GAME.enemies, DIFFICULTIES[GAME.difficulty].initialEnemies);

    audioPlayGameMusic();
    GAME.gameState = PLAYING;
}
// ---------------------------------------------------------------------------
// A MORTE DO PLAYER
// ---------------------------------------------------------------------------
// Ver o runFlow.h: a segunda chance vem antes da morte, e isto roda depois
// dos inimigos porque e la que o dano do frame foi aplicado.
void updatePlayerDeath() {
    // Dispara no frame em que a vida zera: tira o controle do player, comeca
    // a animacao de morte e liga a camera lenta.
    if (GAME.gameState == PLAYING && player.healthPoints <= 0) {
        // ---- SEGUNDA CHANCE ----
        // Gasta uma carga e levanta o player no lugar, em vez de ir para a
        // morte. A carga vem do ramo da arvore e e por RUN: recarrega no
        // startGame, nao aqui.
        if (GAME.revivesLeft > 0) {
            GAME.revivesLeft--;

            player.healthPoints =
                (player.maxHealthPoints * revivePercent) / 100;

            if (player.healthPoints < 1)
                player.healthPoints = 1;

            // Um respiro de invulnerabilidade, senao a mesma horda que
            // matou o player o mata de novo no frame seguinte e a carga
            // some sem ele perceber que existiu.
            player.invulnerableTimer = reviveInvulnerability;
            player.hitFlashTimer = reviveInvulnerability;

            player.healEffectPlaying = true;
            player.healEffectFrame = 0;
            player.healEffectTimer = 0.0f;
        } else {
            player.healthPoints = 0;           // evita vida negativa no HUD
            GAME.gameState = PLAYER_DYING;
            setPlayerAnimation(PLAYER_DEAD);   // zera currentFrame e frameTimer
            player.deathTimer = 0.0f;
            player.deathHoldTimer = 0.0f;
            UI.gameOverFadeTimer = 0.0f;
        }
    }

    if (GAME.gameState == PLAYER_DYING) {
        // A animacao do player roda em TEMPO REAL: se entrasse na camera lenta
        // ela congelaria no meio junto com o mundo.
        const float realDeltaTime = GetFrameTime();

        // mundo desacelerando de slowMotionStart ate parar de vez
        player.deathTimer += realDeltaTime;
        GAME.worldTimeScale = slowMotionStart *
            (1.0f - Clamp(player.deathTimer / slowMotionDuration, 0.0f, 1.0f));

        if (player.currentFrame < getPlayerFrameCount() - 1) {
            player.frameTimer += realDeltaTime;

            if (player.frameTimer >= playerDeathFrameDuration) {
                player.frameTimer = 0.0f;
                player.currentFrame++;
            }
        } else {
            // travado no ultimo frame: conta o tempo de leitura antes do menu
            player.deathHoldTimer += realDeltaTime;

            if (player.deathHoldTimer >= gameOverDelay) {
                GAME.gameState = GAME_OVER;
                cashOutRun();   // morreu: leva o depositado + a fatia da rampa
            }
        }
    }
}

// ---------------------------------------------------------------------------
// AS DUAS VITORIAS
// ---------------------------------------------------------------------------
// Ver o runFlow.h: os dois gatilhos depositam o ouro ao abrir a tela, e nao
// no clique, e isto roda depois do updateEnemyLifecycle().
void checkRunVictory() {
    // Os tres minotauros mortos fecham a run. So dispara uma vez por
    // volta: o victoryLaps sobe junto, e quem continuar nao cai aqui de
    // novo no frame seguinte.
    if (GAME.bossScreenPending && GAME.gameState == PLAYING) {
        GAME.bossScreenPending = false;

        // Matar chefe GUARDA o ouro: dali em diante aquele trecho esta
        // garantido, e continuar passa a arriscar so o que vier depois.
        // Sem isso, continuar seria arriscar ouro ja conquistado, e
        // ninguem apertaria CONTINUAR duas vezes.
        bankRunGold();
        GAME.gameState = BOSS_DEFEATED;
    }

    if (GAME.bossesKilled >= 3 && GAME.gameState == PLAYING &&
        GAME.victoryLaps == 0) {
        GAME.gameState = VICTORY;

        // Vencer deposita: o terceiro chefe caiu, e o que estava em
        // risco passa a estar garantido mesmo se o player continuar.
        bankRunGold();
    }
}

// ---------------------------------------------------------------------------
// OS RELOGIOS DA RUN
// ---------------------------------------------------------------------------
// Ver o runFlow.h: os dois so andam em PLAYING, e este vem antes das levas.
void updateRunClocks() {
    // Relogio da run: anda so jogando, entao pausar ou abrir a tela de
    // melhoria nao faz a dificuldade subir de graca.
    if (GAME.gameState == PLAYING)
        GAME.run.elapsed += GetFrameTime();

    // Relogio de depois da vitoria: so comeca a andar quando o player
    // escolhe continuar, e e ele que faz a escalada apertar.
    if (GAME.gameState == PLAYING && GAME.victoryLaps > 0)
        GAME.victoryElapsed += GetFrameTime();
}
