// Implementacao de worldDraw.h - ver a documentacao dele.

#include "worldDraw.h"
#include "gameState.h"
#include "worldCollision.h"
#include "sprites.h"
#include "tuning.h"
#include "runProgression.h"
#include "enemies.h"

using namespace std;

void drawEnemySprite(int index) {
    Enemy& enemy = GAME.enemies[index];
    EnemySprites& sprites = getEnemySprites(enemy.type);
    Texture2D enemyTexture = sprites.walk;

    // walkFrame agora e de cada inimigo: cada planilha anda na sua propria
    // contagem, e eles deixam de andar todos em sincronia.
    int currentFrame = enemy.walkFrame % sprites.walkFrames;
    SpriteFrame geometry = sprites.walkGeometry;

    // ---- REACAO AO DANO, PARA QUEM NAO TEM PLANILHA DE DANO ----
    // O esqueleto tem uma planilha propria e ela e usada mais abaixo. O
    // resto ganha a reacao por codigo: o sprite vai a vermelho na hora do
    // golpe e volta ao normal em fade.
    //
    // O fade sai da propria contagem do timer: cheio = vermelho, zerado =
    // normal. Verde e azul caem juntos e o vermelho fica, que e o que
    // escurece a figura puxando para o vermelho em vez de so clarear.
    Color tint = WHITE;

    if (sprites.hitFrames <= 0 && enemy.hitFlashTimer > 0.0f) {
        const float flash =
            Clamp(enemy.hitFlashTimer / enemyHitFlashTime, 0.0f, 1.0f);

        tint.g = (unsigned char)(255.0f * (1.0f - flash));
        tint.b = (unsigned char)(255.0f * (1.0f - flash));
    }

    if (enemy.enemyState == EnemyState::DYING) {
        enemyTexture = sprites.dead;
        geometry = sprites.deadGeometry;
        currentFrame = enemy.deathFrame;

        // Quem nao tem planilha de morte propria (o lobo, por enquanto)
        // congela num frame parado e some em fade.
        if (sprites.deadFrames <= 1)
            tint = Fade(tint,
                1.0f - Clamp(enemy.deathHoldTimer / getEnemyDeathHoldTime(enemy.type),
                    0.0f, 1.0f));
    } else if (enemy.enemyState == EnemyState::ATTACKING) {
        enemyTexture = sprites.attack;
        geometry = sprites.attackGeometry;
        currentFrame = enemy.attackFrame;
    } else if (sprites.hitFrames > 0 && enemy.hitAnimTimer > 0.0f) {
        // Tomou dano ha pouco E tem planilha de dano: mostra o tranco.
        // Vem DEPOIS do ataque de proposito: trocar a planilha no meio do
        // golpe esconderia um ataque que ainda vai machucar o player.
        //
        // A duracao e fixa e nao sai do frameDuration geral - os 8 quadros
        // do esqueleto a 0,1s levariam quase um segundo, e o tranco viraria
        // uma parada no meio da caminhada.
        enemyTexture = sprites.hit;
        geometry = sprites.hitGeometry;

        const float played =
            1.0f - Clamp(enemy.hitAnimTimer / enemyHitAnimTime, 0.0f, 1.0f);

        currentFrame = (int)(played * sprites.hitFrames);

        if (currentFrame >= sprites.hitFrames)
            currentFrame = sprites.hitFrames - 1;
    } else if (enemy.enemyState == EnemyState::IDLE || !enemy.movedThisFrame) {
        // Tambem cai aqui quem ESTA em ROAMING/SEARCHING mas nao saiu do
        // lugar neste frame (espremido contra uma arvore, por exemplo).
        // Sem isso ele corre parado.
        enemyTexture = sprites.idle;
        geometry = sprites.idleGeometry;
        currentFrame = enemy.walkFrame % sprites.idleFrames;
    }

    Rectangle enemySource = {
        currentFrame * geometry.width, 0.0f,
        geometry.width, geometry.height
    };

    // ---------------- ANCORAGEM ----------------
    // O ponto (anchorX, anchorY) da planilha cai SEMPRE no mesmo lugar do
    // mundo: a coluna do corpo em cima da posicao do inimigo, e a base do
    // quadro no chao em que ele pisa. E isto, e nao o tamanho do quadro,
    // que segura o boneco no lugar quando a animacao troca para uma
    // planilha de outro tamanho.
    const float scale = sprites.drawScale;
    const float groundY = enemy.body.position.y + sprites.groundOffset;

    // Espelhado, a ancora espelha junto: o que estava a anchorX da borda
    // esquerda passa a estar a essa distancia da DIREITA. Sem esta conta o
    // esqueleto saltaria de lado toda vez que trocasse de direcao.
    float anchorX = geometry.anchorX;

    if (enemy.facingLeft) {
        enemySource.width = -enemySource.width;
        anchorX = geometry.width - geometry.anchorX;
    }

    Rectangle enemyDestination = {
        enemy.body.position.x - anchorX * scale,
        groundY - geometry.anchorY * scale,
        geometry.width * scale,
        geometry.height * scale
    };

    DrawTexturePro(enemyTexture, enemySource, enemyDestination,
        (Vector2){ 0.0f, 0.0f }, 0.0f, tint);

    if (GAME.debugModeON && enemy.enemyState != EnemyState::DYING)
        DrawRectangleLinesEx(getHitbox(enemy.body.position, enemy.body.collider),
            1.0f, ORANGE);
}

void drawPlayerSprite() {
    Rectangle playerSource = {
        player.currentFrame * 128.0f,
        0.0f,
        128.0f,
        128.0f
    };

    if (player.facingLeft)
        playerSource.width = -playerSource.width;

    const float SPRITE_SIZE = 96.0f;
    Vector2 off = getPlayerSprites().offset;
    float dir = player.facingLeft ? -1.0f : 1.0f;

    Rectangle playerDestination = {
        player.body.position.x + off.x * dir,
        player.body.position.y + off.y,
        SPRITE_SIZE,
        SPRITE_SIZE
    };

    // Pisca enquanto esta imune. Usa GetTime() (relogio real) e nao um
    // timer do mundo: na camera lenta da morte o pisca continua no mesmo
    // ritmo, em vez de congelar meio transparente.
    //
    // A COR diz de onde veio a imunidade: vermelho = tomou dano, branco
    // translucido = dash. O vermelho tem prioridade, porque levar dano e
    // a informacao mais urgente das duas.
    Color playerTint = WHITE;
    bool blinkOn = sinf((float)GetTime() * 30.0f) > 0.0f;

    if (player.hitFlashTimer > 0.0f)
        playerTint = blinkOn ? (Color){ 255, 70, 70, 255 } : WHITE;
    else if (player.invulnerableTimer > 0.0f)
        playerTint = Fade(WHITE, blinkOn ? 1.0f : 0.35f);

    DrawTexturePro(
        getPlayerTexture(),
        playerSource,
        playerDestination,
        (Vector2){ SPRITE_SIZE / 2.0f, SPRITE_SIZE / 2.0f },
        0.0f,
        playerTint
    );

    // ---------------- DESENHO DOS PODERES ----------------
    // Tudo aqui e desenhado com formas, nao com sprite: ainda nao ha arte
    // para os poderes, e um circulo bem colocado comunica o alcance melhor
    // que um placeholder quadrado. Trocar por planilha depois e mexer so
    // neste bloco.
    {
        const PowerRuntime& powers = GAME.powers;
        const Vector2 center = {
            player.body.position.x,
            player.body.position.y + 12.0f   // na altura do corpo, nao da cabeca
        };

        // ---- AURA ----
        if (powers.level[POWER_AURA] > 0) {
            const float radius = auraRadius[powers.level[POWER_AURA] - 1];

            // O circulo fica sempre visivel (e o alcance, e o player precisa
            // saber onde ele termina) e pulsa no tique.
            const float pulse = powers.auraFlash > 0.0f ? 0.30f : 0.12f;

            DrawCircleV(center, radius, Fade((Color){ 120, 90, 255, 255 }, pulse * 0.35f));
            DrawCircleLinesV(center, radius, Fade((Color){ 170, 140, 255, 255 }, 0.5f + pulse));
        }

        // ---- ORBITA ----
        if (powers.level[POWER_ORBIT] > 0) {
            const int level = powers.level[POWER_ORBIT];
            const int orbs = orbitOrbCount[level - 1];
            const float radius = orbitRadius[level - 1];

            for (int orb = 0; orb < orbs; orb++) {
                const float angle = powers.orbitAngle + (2.0f * PI * orb) / orbs;
                const Vector2 spot = {
                    center.x + cosf(angle) * radius,
                    center.y + sinf(angle) * radius
                };

                DrawCircleV(spot, orbitOrbSize, (Color){ 255, 200, 90, 255 });
                DrawCircleV(spot, orbitOrbSize * 0.5f, WHITE);
            }
        }

        // ---- CHICOTE ----
        if (powers.whipFlash > 0.0f && powers.level[POWER_WHIP] > 0) {
            const float length = whipLength[powers.level[POWER_WHIP] - 1];
            const float fade = powers.whipFlash / whipFlashTime;

            for (int side = 0; side < 2; side++) {
                const float startX = side == 0 ? center.x : center.x - length;

                DrawRectangleRec(
                    (Rectangle){ startX, center.y - whipHeight / 2.0f,
                                 length, whipHeight },
                    Fade((Color){ 255, 240, 180, 255 }, 0.45f * fade));
            }
        }

        // ---- SOPRO DE DRAGAO ----
        if (powers.dragonFlash > 0.0f && powers.level[POWER_DRAGON_BREATH] > 0) {
            const float range = dragonRange[powers.level[POWER_DRAGON_BREATH] - 1];
            const float fade = powers.dragonFlash / dragonFlashTime;

            // DrawCircleSector mede o angulo em graus a partir do eixo x,
            // que e a mesma referencia do atan2 usado para mirar.
            const float middle =
                atan2f(powers.dragonDirection.y, powers.dragonDirection.x) * RAD2DEG;

            DrawCircleSector(center, range,
                middle - dragonHalfAngle, middle + dragonHalfAngle, 24,
                Fade((Color){ 255, 140, 40, 255 }, 0.45f * fade));
        }

        // ---- ESTILHACO ----
        if (powers.shrapnelFlash > 0.0f) {
            const float fade = powers.shrapnelFlash / shrapnelFlashTime;

            // Cresce enquanto some: um estouro que se abre le melhor que um
            // circulo fixo piscando.
            const float radius = powers.shrapnelRadiusDrawn * (1.3f - 0.3f * fade);

            DrawCircleV(powers.shrapnelAt, radius,
                Fade((Color){ 255, 120, 60, 255 }, 0.35f * fade));
            DrawCircleLinesV(powers.shrapnelAt, radius,
                Fade((Color){ 255, 200, 120, 255 }, fade));
        }

        // ---- RELAMPAGO ----
        if (powers.lightningFlash > 0.0f) {
            // O quadro sai do quanto do tempo de tela ja passou, e nao de
            // um contador proprio: a animacao termina exatamente junto com
            // o brilho, sem sobrar quadro nem faltar.
            const float played =
                1.0f - Clamp(powers.lightningFlash / lightningFlashTime, 0.0f, 1.0f);

            int frame = (int)(played * lightningFrames);
            if (frame >= lightningFrames)
                frame = lightningFrames - 1;

            const float frameSize = (float)effectsSprites.lightning.height;
            const float drawSize = frameSize * lightningDrawScale;

            // Base do quadro no chao do alvo: o raio DESCE, entao e o pe
            // dele que tem de marcar onde bateu. Centralizar deixaria o
            // impacto pairando acima do inimigo.
            DrawTexturePro(
                effectsSprites.lightning,
                (Rectangle){ frame * frameSize, 0.0f, frameSize, frameSize },
                (Rectangle){ powers.lightningTo.x, powers.lightningTo.y + 26.0f,
                             drawSize, drawSize },
                (Vector2){ drawSize / 2.0f, drawSize },
                0.0f,
                WHITE);
        }
    }

    // Brilho de level up, por cima do player. Os 32px da planilha sao
    // ampliados ao tamanho do sprite do player, senao o efeito ficaria
    // perdido no meio dele.
    if (GAME.run.effectPlaying) {
        DrawTexturePro(
            effectsSprites.levelUp,
            (Rectangle){ GAME.run.effectFrame * 32.0f, 0.0f, 32.0f, 32.0f },
            (Rectangle){ player.body.position.x, player.body.position.y,
                         levelUpEffectSize, levelUpEffectSize },
            (Vector2){ levelUpEffectSize / 2.0f, levelUpEffectSize / 2.0f },
            0.0f,
            WHITE
        );
    }

    // Brilho de cura, por cima do player. Menor que o de level up: e um
    // aviso, nao uma comemoracao.
    if (player.healEffectPlaying) {
        const float sparkleFrameSize =
            (float)effectsSprites.healSparkle.height;

        DrawTexturePro(
            effectsSprites.healSparkle,
            (Rectangle){ player.healEffectFrame * sparkleFrameSize, 0.0f,
                         sparkleFrameSize, sparkleFrameSize },
            (Rectangle){ player.body.position.x, player.body.position.y,
                         healEffectSize, healEffectSize },
            (Vector2){ healEffectSize / 2.0f, healEffectSize / 2.0f },
            0.0f,
            WHITE
        );
    }

    if (GAME.debugModeON) {
        DrawRectangleLinesEx(getHitbox(player.body.position, player.body.collider), 2.0f, ORANGE);
        DrawLine(player.body.position.x, player.body.position.y - 60,
                player.body.position.x, player.body.position.y + 60, GREEN);
    }
}
