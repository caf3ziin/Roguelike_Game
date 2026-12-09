// Implementacao de worldDraw.h - ver a documentacao dele.

#include "worldDraw.h"
#include "gameState.h"
#include "worldCollision.h"
#include "sprites.h"
#include "tuning.h"
#include "runProgression.h"

#include <algorithm>
#include "enemies.h"

using namespace std;

// Fila de desenho ordenada por Y, remontada todo frame. static de arquivo, e
// nao local da funcao, pelo mesmo motivo que a fazia ser local do main():
// reaproveitar a memoria em vez de alocar 60 vezes por segundo. O clear() no
// comeco de cada frame esvazia sem devolver a capacidade.
static vector<DrawItem> drawOrder;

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

void drawWorld(Camera2D camera, Rectangle visibleWorld) {
    BeginMode2D(camera);

    DrawTexturePro(
        uiTextures.background,
        (Rectangle){ 0, 0, (float)GAME.world.Width, (float)GAME.world.Height },  // pedaço da textura
        (Rectangle){ 0, 0, (float)GAME.world.Width, (float)GAME.world.Height },  // onde vai no mundo
        (Vector2){ 0, 0 },
        0.0f,
        WHITE
    );

    // ---- PROPS RASTEIROS (lago, arbusto) ----
    // Sao chao: ficam sempre embaixo de todo mundo.
    drawGroundProps(worldProps, visibleWorld, GAME.debugModeON);

    // Grid de colisao (F1): e a peneira rapida, nao a colisao em si.
    if (GAME.debugModeON) {
        Vector2 beg = GetScreenToWorld2D({0, 0}, camera);
        Vector2 end = GetScreenToWorld2D({(float)GAME.screen.Width, (float)GAME.screen.Height}, camera);

        int x0 = (int)(beg.x / GAME.TILE) - 1,  x1 = (int)(end.x / GAME.TILE) + 1;
        int y0 = (int)(beg.y / GAME.TILE) - 1,  y1 = (int)(end.y / GAME.TILE) + 1;

        // Um if por linha: os quatro sao independentes, e
        // dois por linha faziam parecer que o segundo estava
        // dentro do primeiro.
        if (x0 < 0) x0 = 0;
        if (y0 < 0) y0 = 0;
        if (x1 >= GAME.MAP_W) x1 = GAME.MAP_W - 1;
        if (y1 >= GAME.MAP_H) y1 = GAME.MAP_H - 1;

        for (int y = y0; y <= y1; y++) {
            for (int x = x0; x <= x1; x++) {
                if (tileAt(x, y) != FLOOR)
                    DrawRectangleLines(x * GAME.TILE, y * GAME.TILE,
                        GAME.TILE, GAME.TILE, Fade(WHITE, 0.25f));
            }
        }
    }

    const bool drawEntities =
        GAME.gameState == PLAYING || GAME.gameState == PAUSED ||
        GAME.gameState == SETTINGS || GAME.gameState == LEVEL_UP ||
        GAME.gameState == PLAYER_DYING || GAME.gameState == GAME_OVER;

    // ---- ORBES DE VIDA NO CHAO ----
    // Desenhados junto com o chao, embaixo das entidades, para
    // nao aparecerem por cima de quem passa na frente deles.
    if (drawEntities) {
        const float healOrbFrameSize =
            (float)effectsSprites.healOrb.height;

        for (const HealthOrb& orb : GAME.run.healthOrbs) {
            // Balancinho vertical, igual ao do ouro.
            const float bob = sinf(orb.bobTimer * 3.0f) * 3.0f;

            // Pisca nos ultimos segundos, avisando que vai
            // sumir - senao o orbe evapora sem explicacao.
            float alpha = 1.0f;

            if (orb.timeLeft < 5.0f) {
                const bool visibleBlink =
                    fmodf(orb.timeLeft, 0.5f) > 0.25f;
                alpha = visibleBlink ? 1.0f : 0.35f;
            }

            // Halo amarelo por tras do orbe. O sprite e verde
            // e pequeno, e no meio do mato verde ele some: o
            // halo e o que faz ele saltar aos olhos de longe.
            // Pulsa devagar, no mesmo relogio do balancinho,
            // entao tambem chama atencao parado.
            const float halo =
                healthOrbHaloRadius +
                sinf(orb.bobTimer * 3.0f) * healthOrbHaloPulse;

            DrawCircleV((Vector2){ orb.position.x, orb.position.y + bob },
                halo, Fade(GOLD, 0.16f * alpha));
            DrawCircleV((Vector2){ orb.position.x, orb.position.y + bob },
                halo * 0.68f, Fade(GOLD, 0.22f * alpha));
            DrawCircleLinesV((Vector2){ orb.position.x, orb.position.y + bob },
                halo, Fade(GOLD, 0.75f * alpha));

            DrawTexturePro(
                effectsSprites.healOrb,
                (Rectangle){ orb.frame * healOrbFrameSize, 0.0f,
                             healOrbFrameSize, healOrbFrameSize },
                (Rectangle){ orb.position.x, orb.position.y + bob,
                             healthOrbDrawSize, healthOrbDrawSize },
                (Vector2){ healthOrbDrawSize / 2.0f,
                           healthOrbDrawSize / 2.0f },
                0.0f,
                Fade(WHITE, alpha));
        }
    }

    // ---- OURO NO CHAO (PLACEHOLDER: quadrado amarelo) ----
    // Tambem e chao: fica embaixo das entidades.
    // Trocar este bloco por um DrawTexturePro quando o sprite existir.
    if (drawEntities) {
        for (const GoldDrop& drop : GAME.goldDrops) {
            float bob = sinf(drop.bobTimer * 4.0f) * 2.0f;
            int goldX = (int)(drop.position.x - goldSize / 2.0f);
            int goldY = (int)(drop.position.y - goldSize / 2.0f + bob);

            DrawTexturePro(
                effectsSprites.coin,
                (Rectangle){ drop.currentFrame * 16.0f + 2.0f, 0.0f, 13.0f, 13.0f, },
                (Rectangle){ (float)goldX, (float)goldY, goldSize, goldSize },
                (Vector2){ 0, 0 },
                0.0f,
                WHITE
            );

            /*
            DrawRectangle(goldX, goldY, (int)goldSize, (int)goldSize, GOLD);
            DrawRectangleLines(goldX, goldY, (int)goldSize, (int)goldSize, ORANGE);
            */

            if (GAME.debugModeON)
                DrawCircleLines((int)drop.position.x, (int)drop.position.y,
                    goldMagnetRadius * player.magnetScale, YELLOW);
        }
    }

    // ---- XP NO CHAO (PLACEHOLDER: quadradinho ciano) ----
    // Trocar este bloco por um DrawTexturePro quando o sprite
    // do orbe existir, igual ao que foi feito com a moeda.
    if (drawEntities) {
        for (const XpOrb& orb : GAME.run.orbs) {
            float bob = sinf(orb.bobTimer * 5.0f) * 1.5f;
            int orbX = (int)(orb.position.x - xpOrbSize / 2.0f);
            int orbY = (int)(orb.position.y - xpOrbSize / 2.0f + bob);

            DrawRectangle(orbX, orbY, (int)xpOrbSize, (int)xpOrbSize, SKYBLUE);
            DrawRectangleLines(orbX, orbY, (int)xpOrbSize, (int)xpOrbSize, DARKBLUE);
        }
    }

    // ---- AREA DE COLETA DO XP (SO NO DEBUG) ----
    // Dois circulos, os mesmos dois raios que o update usa, e
    // nao uma aproximacao: o de fora e onde o orbe COMECA a
    // ser puxado (xpMagnetRadius, que o ramo do ima multiplica
    // por player.magnetScale, entao ele cresce na run), e o de
    // dentro e onde o orbe e coletado na hora (xpPickupRadius,
    // fixo). Os dois saem do playerCenter, o mesmo ponto que o
    // laco de coleta mede - por isso o circulo nao mente.
    //
    // Fica aqui, dentro do BeginMode2D, porque e desenho no
    // MUNDO: no HUD o circulo nao acompanharia a camera.
    if (GAME.debugModeON) {
        const Vector2 xpCenter = Vector2Add(player.body.position,
                                            player.body.collider.offset);

        DrawCircleLinesV(xpCenter, xpMagnetRadius * player.magnetScale, SKYBLUE);
        DrawCircleLinesV(xpCenter, xpPickupRadius, DARKBLUE);
    }

    if (drawEntities) {
        for (const AxeDrop& drop : GAME.axeDrops) {
            float bob = sinf(drop.bobTimer * 5.0f) * 3.0f;
            DrawTexturePro(
                effectsSprites.axe,
                (Rectangle){
                    0.0f,
                    0.0f,
                    (float)effectsSprites.axe.width,
                    (float)effectsSprites.axe.height
                },
                (Rectangle){
                    drop.position.x - 20.0f,
                    drop.position.y - 20.0f + bob,
                    40.0f,
                    40.0f
                },
                (Vector2){ 0.0f, 0.0f },
                0.0f,
                WHITE
            );

            if (GAME.debugModeON)
                DrawCircleLines(
                    (int)drop.position.x,
                    (int)drop.position.y,
                    axePickupRadius,
                    YELLOW
                );
        }
    }

    // ---- EFEITOS DO DASH ----
    // Desenhados ANTES da ordenacao por Y, entao ficam atras do
    // player e dos inimigos: sao o que voce deixou para tras.
    if (drawEntities) {
        // silhuetas: quanto mais velhas, mais transparentes
        for (const Afterimage& ghost : GAME.afterimages) {
            float fade = Clamp(ghost.life / ghost.maxLife, 0.0f, 1.0f);
            const float SPRITE_SIZE = 96.0f;
            float dir = ghost.facingLeft ? -1.0f : 1.0f;

            Rectangle ghostSource = { ghost.frame * 128.0f, 0.0f, 128.0f, 128.0f };
            if (ghost.facingLeft)
                ghostSource.width = -ghostSource.width;

            DrawTexturePro(
                ghost.texture,
                ghostSource,
                (Rectangle){ ghost.position.x + ghost.spriteOffset.x * dir,
                             ghost.position.y + ghost.spriteOffset.y,
                             SPRITE_SIZE, SPRITE_SIZE },
                (Vector2){ SPRITE_SIZE / 2.0f, SPRITE_SIZE / 2.0f },
                0.0f,
                // azulado: separa a silhueta do player de verdade
                Fade((Color){ 140, 190, 255, 255 }, fade * 0.55f)
            );
        }

        // rastro de vento no ponto de saida
        float trailFrameWidth =
            (float)effectsSprites.dashTrail.width / effectsSprites.dashTrailFrames;
        float trailFrameHeight = (float)effectsSprites.dashTrail.height;

        for (const DashTrail& trail : GAME.dashTrails) {
            Rectangle trailSource = {
                trail.currentFrame * trailFrameWidth, 0.0f,
                trailFrameWidth, trailFrameHeight
            };

            if (trail.flipped)
                trailSource.width = -trailSource.width;

            DrawTexturePro(
                effectsSprites.dashTrail,
                trailSource,
                (Rectangle){ trail.position.x, trail.position.y,
                             dashTrailSize, dashTrailSize },
                (Vector2){ dashTrailSize / 2.0f, dashTrailSize / 2.0f },
                trail.rotation,
                WHITE
            );
        }
    }

    // ---------------- ORDENACAO POR Y ----------------
    // Quem esta mais embaixo na tela esta mais perto da camera, e
    // por isso e desenhado por ultimo. E isto que faz o player
    // sumir atras da copa da arvore quando passa por tras dela, e
    // aparecer na frente quando passa na frente - sem isso, ou os
    // props cobrem sempre, ou nunca.
    //
    // A chave de ordenacao e o PE de cada objeto (a base), nunca o
    // topo: e o pe que diz quem esta mais perto da camera.
    drawOrder.clear();

    for (int i = 0; i < (int)worldProps.size(); i++) {
        const Prop& prop = worldProps[i];

        if (isGroundProp(prop.type))
            continue;   // ja saiu no chao

        Rectangle rect = {
            prop.position.x, prop.position.y, prop.size.x, prop.size.y
        };

        if (!CheckCollisionRecs(rect, visibleWorld))
            continue;   // fora da tela

        drawOrder.push_back({ prop.position.y + prop.size.y, DRAW_PROP, i });
    }

    if (drawEntities) {
        for (int i = 0; i < (int)GAME.enemies.size(); i++) {
            // +50 fixo, e nao o collider: o do inimigo e zerado
            // quando ele morre, e o corpo caido ainda precisa de
            // uma chave de ordenacao coerente.
            drawOrder.push_back({
                GAME.enemies[i].body.position.y + 50.0f, DRAW_ENEMY, i });
        }

        drawOrder.push_back({
            player.body.position.y + player.body.collider.offset.y +
                player.body.collider.size.y / 2.0f,
            DRAW_PLAYER, 0 });
    }

    sort(drawOrder.begin(), drawOrder.end(),
        [](const DrawItem& a, const DrawItem& b) { return a.sortY < b.sortY; });

    for (const DrawItem& item : drawOrder) {
        if (item.kind == DRAW_PROP)
            drawProp(worldProps[item.index], GAME.debugModeON);
        else if (item.kind == DRAW_ENEMY)
            drawEnemySprite(item.index);
        else
            drawPlayerSprite();
    }

    // ---- BALAS ----
    // Estao no ar: passam por cima de tudo, sem ordenacao.
    if (drawEntities) {
        // O risco do sprite nao esta no meio do quadro: ele
        // ocupa as colunas 12 a 27 e as linhas 14 a 17, entao o
        // centro dele cai em (20, 16). E esse ponto, e nao o
        // canto do quadro, que tem de ficar em cima da posicao
        // da bala - e tambem e por ele que o quadro gira.
        const float tracerFrameSize =
            (float)effectsSprites.projectile.height;

        // O destino e a ancora crescem JUNTOS pelo mesmo fator.
        // Ampliar so o destino faria o risco inchar e sair de
        // cima da bala, porque a ancora continuaria medida nos
        // pixels da planilha.
        const float tracerDrawSize =
            tracerFrameSize * projectileDrawScale;
        const Vector2 tracerAnchor = {
            20.0f * projectileDrawScale,
            16.0f * projectileDrawScale
        };

        for (const auto& bullet : GAME.projectiles) {
            // O quadro sai do proprio tempo de voo: a bala ja
            // conta isso, entao a animacao nao precisa de mais
            // nenhum contador dentro dela.
            const int tracerFrame =
                (int)(bullet.screenTime / projectileFrameDuration) %
                effectsSprites.projectileFrames;

            DrawTexturePro(
                effectsSprites.projectile,
                (Rectangle){ tracerFrame * tracerFrameSize, 0.0f,
                             tracerFrameSize, tracerFrameSize },
                (Rectangle){ bullet.body.position.x,
                             bullet.body.position.y,
                             tracerDrawSize, tracerDrawSize },
                tracerAnchor,
                atan2f(bullet.direction.y, bullet.direction.x) * RAD2DEG,
                WHITE);

            if (GAME.debugModeON)
                DrawRectangleLinesEx(getHitbox(bullet.body.position, bullet.body.collider), 1.0f, ORANGE);
        }
    }

    // ---- FAISCAS DE IMPACTO ----
    // Por ultimo, em cima de tudo: e um flash, nao um objeto
    // do mundo, entao nao entra na ordenacao por Y.
    if (drawEntities) {
        float sparkFrameWidth =
            (float)effectsSprites.hitSpark.width / effectsSprites.hitSparkFrames;
        float sparkFrameHeight = (float)effectsSprites.hitSpark.height;

        for (const Impact& impact : GAME.impacts) {
            DrawTexturePro(
                effectsSprites.hitSpark,
                (Rectangle){ impact.currentFrame * sparkFrameWidth, 0.0f,
                             sparkFrameWidth, sparkFrameHeight },
                (Rectangle){ impact.position.x, impact.position.y,
                             impactSize, impactSize },
                (Vector2){ impactSize / 2.0f, impactSize / 2.0f },
                impact.rotation,
                WHITE
            );
        }
    }

    // ---- BARRA DE DASH ----
    // Desenhada no MUNDO (dentro do BeginMode2D) e nao no HUD,
    // para acompanhar o player. Fica acima da cabeca dele.
    if (drawEntities && player.dashBarFade > 0.0f) {
        float cooldownTotal = player.dashCooldown + player.dashDuration;
        float charge = 1.0f -
            Clamp(player.dashCooldownTimer / cooldownTotal, 0.0f, 1.0f);

        float barX = player.body.position.x - dashBarWidth / 2.0f;
        float barY = player.body.position.y - dashBarOffsetY;
        float fade = Clamp(player.dashBarFade, 0.0f, 1.0f);

        // trilho escuro por baixo, para a barra branca aparecer
        // tambem sobre o chao claro
        DrawRectangle((int)barX - 1, (int)barY - 1,
            (int)dashBarWidth + 2, (int)dashBarHeight + 2,
            Fade(BLACK, 0.55f * fade));

        DrawRectangle((int)barX, (int)barY,
            (int)(dashBarWidth * charge), (int)dashBarHeight,
            Fade(WHITE, fade));
    }

    if (GAME.axeOwned && GAME.axeSwingTimer > 0.0f) {
        float baseAngle =
            atan2f(GAME.axeSwingDirection.y, GAME.axeSwingDirection.x);
        float swingProgress =
            1.0f - Clamp(GAME.axeSwingTimer / axeSwingDuration, 0.0f, 1.0f);

        Vector2 previousPoint = player.body.position;
        for (int step = -6; step <= 6; step++) {
            float angleOffset = (float)step / 6.0f * axeAttackAngle * DEG2RAD;
            float angle =
                baseAngle - axeAttackAngle * DEG2RAD +
                swingProgress * 2.0f * axeAttackAngle * DEG2RAD +
                angleOffset * 0.45f;
            Vector2 point = {
                player.body.position.x + cosf(angle) * axeAttackRange,
                player.body.position.y + sinf(angle) * axeAttackRange
            };

            if (step > -6)
                DrawLineEx(previousPoint, point, 5.0f,
                    step == 0 ? RAYWHITE : ORANGE);

            previousPoint = point;
        }

        float centralAngle =
            baseAngle - axeAttackAngle * DEG2RAD +
            swingProgress * 2.0f * axeAttackAngle * DEG2RAD;
        Vector2 slashEnd = {
            player.body.position.x + cosf(centralAngle) * (axeAttackRange + 12.0f),
            player.body.position.y + sinf(centralAngle) * (axeAttackRange + 12.0f)
        };
        DrawLineEx(player.body.position, slashEnd, 8.0f,
            Fade(RAYWHITE, 0.95f));
        DrawCircleLines(
            (int)player.body.position.x,
            (int)player.body.position.y,
            axeAttackRange,
            Fade(YELLOW, 0.75f)
        );
    }

    EndMode2D();
}