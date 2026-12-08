// Implementacao de playerUpdate.h - ver a documentacao dele.

#include "playerUpdate.h"
#include "gameState.h"
#include "worldCollision.h"
#include "sprites.h"
#include "combat.h"
#include "enemies.h"
#include "tuning.h"
#include "runProgression.h"

using namespace std;

void updatePlayer() {
    // ---------------- REGENERACAO PASSIVA ----------------
    // So em PLAYING, pelo mesmo motivo do relogio: ficar na pausa ou na
    // tela de melhoria nao pode ser uma forma de se curar de graca.
    //
    // healthPoints e inteiro, entao a cura do frame (0,5/s da ~0,008 por
    // frame) e guardada em regenCarry e so entra na vida quando fecha um
    // ponto inteiro - somar direto truncaria para zero todo frame.
    //
    // O teste de vida > 0 e o que impede a regeneracao de ressuscitar quem
    // acabou de morrer: entre zerar a vida e o estado virar PLAYER_DYING
    // ainda passa um frame em PLAYING.
    if (GAME.gameState == PLAYING &&
        player.healthRegen > 0.0f &&
        player.healthPoints > 0 &&
        player.healthPoints < player.maxHealthPoints) {

        player.regenCarry += player.healthRegen * getWorldDeltaTime();

        const int healed = (int)player.regenCarry;

        if (healed > 0) {
            player.regenCarry -= (float)healed;
            player.healthPoints += healed;

            if (player.healthPoints > player.maxHealthPoints)
                player.healthPoints = player.maxHealthPoints;
        }
    }

    if (GAME.gameState == PLAYING) {
        player.frameTimer += GetFrameTime();

        if (player.frameTimer >= frameDuration) {
            player.frameTimer = 0.0f;
            player.currentFrame = (player.currentFrame + 1) % getPlayerFrameCount();
        }
    }

    if (GAME.gameState == PLAYING) {
        const float playerDeltaTime = getWorldDeltaTime();

        // timers do dash e da invulnerabilidade correm sempre
        if (player.dashCooldownTimer > 0.0f)
            player.dashCooldownTimer -= playerDeltaTime;

        if (player.invulnerableTimer > 0.0f)
            player.invulnerableTimer -= playerDeltaTime;

        if (player.hitFlashTimer > 0.0f)
            player.hitFlashTimer -= playerDeltaTime;

        // A barrinha fica opaca enquanto recarrega e desaparece sozinha
        // depois de encher. Para deixa-la sempre visivel, troque este
        // bloco por player.dashBarFade = 1.0f;
        if (player.dashCooldownTimer > 0.0f)
            player.dashBarFade = 1.0f;
        else if (player.dashBarFade > 0.0f)
            player.dashBarFade -= GetFrameTime() * 2.0f;   // ~0,5s de fade

        Vector2 movement = {0.0f, 0.0f};

        if (IsKeyDown(KEY_D)) {
            movement.x += 1.0f;
            player.facingLeft = false;
        }

        if (IsKeyDown(KEY_A)) {
            movement.x -= 1.0f;
            player.facingLeft = true;
        }

        if (IsKeyDown(KEY_S))
            movement.y += 1.0f;

        if (IsKeyDown(KEY_W))
            movement.y -= 1.0f;

        if (Vector2Length(movement) > 0.0f)
            movement = Vector2Normalize(movement);

        // ---------------- DISPARO DO DASH ----------------
        // Duas teclas para o mesmo dash: quem joga com a mao esquerda no
        // WASD costuma achar o shift mais natural que o espaco.
        if ((IsKeyPressed(KEY_SPACE) || IsKeyPressed(KEY_LEFT_SHIFT)) &&
            player.dashTimer <= 0.0f && player.dashCooldownTimer <= 0.0f) {

            // Com WASD, vai no rumo do WASD. Parado, vai para o lado em
            // que esta virado - nunca falha silenciosamente.
            player.dashDirection = (Vector2Length(movement) > 0.0f)
                ? movement
                : Vector2{ player.facingLeft ? -1.0f : 1.0f, 0.0f };

            player.dashTimer = player.dashDuration;
            player.dashCooldownTimer = player.dashCooldown + player.dashDuration;

            // Comeca um dash novo: todo mundo volta a poder ser ferido por
            // ele. Sem isto, quem ja foi atravessado uma vez ficaria imune
            // a investida pelo resto da run.
            for (Enemy& enemy : GAME.enemies)
                enemy.hitByCurrentDash = false;

            // Imune do inicio ao fim do deslize, com uma folga curta
            // depois: sem ela voce sai do dash colado no inimigo e toma
            // dano no frame seguinte, o que parece roubo.
            player.invulnerableTimer = player.dashDuration + 0.10f;

            DashTrail trail;
            trail.position = player.body.position;
            trail.rotation =
                atan2f(player.dashDirection.y, player.dashDirection.x) * RAD2DEG;

            // Dasheando para a esquerda, o sprite e espelhado e o angulo
            // desfeito: senao o rastro aparece de cabeca para baixo.
            if (player.dashDirection.x < 0.0f) {
                trail.flipped = true;
                trail.rotation += 180.0f;
            }

            GAME.dashTrails.push_back(trail);
        }

        // ---------------- MOVIMENTO ----------------
        Vector2 playerDelta;

        if (player.dashTimer > 0.0f) {
            // Dashando: o WASD nao manda em nada ate o deslize acabar.
            // A distancia dividida pela duracao deixa o percurso igual
            // independente do FPS.
            float dashSpeed = player.dashDistance / player.dashDuration;
            float step = dashSpeed * playerDeltaTime;

            // nao passa do que falta: sem isso, um frame longo jogaria o
            // player longe demais
            float remaining = dashSpeed * player.dashTimer;
            if (step > remaining)
                step = remaining;

            playerDelta = Vector2Scale(player.dashDirection, step);
            player.dashTimer -= playerDeltaTime;

            // Investida: fere quem for atravessado durante o deslize. O
            // hitByCurrentDash garante um golpe por inimigo por dash, em
            // vez de um por frame de travessia.
            if (player.dashDamage > 0) {
                const Rectangle dashBox =
                    getHitbox(player.body.position, player.body.collider);

                // Escala com o ataque fisico: no attackPower de fabrica da
                // os mesmos 25/50/75 de antes. Fora do laco porque nao
                // muda de inimigo para inimigo.
                const int dashDamageNow = dashHitDamage(player);

                for (Enemy& enemy : GAME.enemies) {
                    if (enemy.enemyState == EnemyState::DYING || enemy.hitByCurrentDash)
                        continue;

                    const Rectangle enemyBox =
                        getHitbox(enemy.body.position, enemy.body.collider);

                    if (CheckCollisionRecs(dashBox, enemyBox)) {
                        enemy.healthPoints -= dashDamageNow;
                        enemy.lastHitWasShrapnel = false;
                        enemy.hitFlashTimer = enemyHitFlashTime;
                        enemy.hitAnimTimer = enemyHitAnimTime;
                        enemy.hitByCurrentDash = true;
                    }
                }
            }

            setPlayerAnimation(PLAYER_RUN);   // sem sprite proprio de dash
        } else {
            playerDelta = Vector2Scale(movement, player.body.speed);

            if (Vector2Length(movement) > 0.0f)
                setPlayerAnimation(PLAYER_RUN);
            else
                setPlayerAnimation(PLAYER_IDLE);
        }

        Vector2 positionBefore = player.body.position;

        // O dash percorre bem mais que um passo normal, entao vai em
        // FATIAS de no maximo 8px. Num salto unico de 160px o teste de
        // colisao so olharia o destino - e voce atravessaria a arvore
        // inteira sem encostar nela (tunelamento).
        float distance = Vector2Length(playerDelta);
        int steps = (distance > 8.0f) ? (int)ceilf(distance / 8.0f) : 1;
        Vector2 sliceDelta = Vector2Scale(playerDelta, 1.0f / steps);

        for (int s = 0; s < steps; s++) {
            Vector2 moved = moveWithCollision(
                player.body.position, sliceDelta, player.body.collider);

            // bateu em algo: para aqui em vez de insistir nas fatias restantes
            if (moved.x == player.body.position.x &&
                moved.y == player.body.position.y) {
                player.dashTimer = 0.0f;
                break;
            }

            player.body.position = moved;
        }

        player.body.position.x = Clamp(player.body.position.x, 0.0f, (float)GAME.world.Width);
        player.body.position.y = Clamp(player.body.position.y, 0.0f, (float)GAME.world.Height);

        // ---- silhuetas: uma a cada 28px percorridos dashando ----
        // Medidas por DISTANCIA e nao por tempo, entao o espacamento na
        // tela fica igual mesmo se o dash parar na metade numa arvore.
        if (player.dashTimer > 0.0f) {
            player.afterimageDistance +=
                Vector2Distance(positionBefore, player.body.position);

            if (player.afterimageDistance >= 28.0f) {
                player.afterimageDistance = 0.0f;

                Afterimage ghost;
                ghost.position = player.body.position;
                ghost.texture = getPlayerTexture();   // fotografia do estado atual
                ghost.frame = player.currentFrame;
                ghost.facingLeft = player.facingLeft;
                ghost.spriteOffset = getPlayerSprites().offset;
                ghost.life = ghost.maxLife;
                GAME.afterimages.push_back(ghost);
            }
        } else {
            player.afterimageDistance = 0.0f;
        }
    }
}
