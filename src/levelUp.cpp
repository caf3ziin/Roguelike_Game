// Implementacao de levelUp.h - ver a documentacao dele.

#include "levelUp.h"
#include "gameState.h"
#include "uiState.h"
#include "uiLayout.h"
#include "runProgression.h"
#include "powers.h"
#include "sprites.h"   // effectsSprites.levelUpFrames, no brilho do level up

using namespace std;

void layoutLevelUpCards(int count) {
    if (count < 1) count = 1;
    if (count > levelUpMaxCards) count = levelUpMaxCards;

    const float gap = 30.0f;
    const float usable = GAME.screen.Width - 80.0f;   // margem dos dois lados

    float width = (usable - gap * (count - 1)) / count;
    if (width > 300.0f)
        width = 300.0f;   // nao estica alem do tamanho de sempre

    const float total = width * count + gap * (count - 1);
    const float startX = GAME.screen.Center.x - total / 2.0f;

    for (int i = 0; i < count; i++)
        UI.levelUpCards[i] = { startX + (width + gap) * i, 200.0f, width, 300.0f };
}

void openLevelUpScreen() {
    // Qual nivel esta tela esta pagando. Com dois niveis na fila, a
    // primeira tela e do nivel mais baixo - usar o run.level direto faria
    // as duas telas acharem que sao do nivel final.
    const int screenLevel = GAME.run.level - GAME.run.pendingLevelUps + 1;

    // Quantas cartas esta tela mostra: tres, mais uma por no do ramo
    // ESCOLHA ja comprado.
    const int cardCount = levelUpBaseCards + player.choiceLevel;

    GAME.run.choiceCount = cardCount < levelUpMaxCards ? cardCount : levelUpMaxCards;
    layoutLevelUpCards(GAME.run.choiceCount);

    UI.levelUpIsPower = (powerLevelInterval > 0) &&
                     (screenLevel % powerLevelInterval == 0);

    if (UI.levelUpIsPower) {
        // A semente vem do estado da run, entao duas telas seguidas nao
        // sorteiam a mesma coisa.
        unsigned int seed = (unsigned int)(
            GAME.run.level * 7919u + GAME.normalEnemiesKilled * 104729u +
            (unsigned int)(GAME.run.elapsed * 1000.0f) + 1u);

        if (rollPowerChoices(GAME.powers, GAME.run.choices, cardCount, seed) == 0) {
            // Slots cheios e tudo no maximo: nao ha poder a oferecer, e a
            // tela volta a ser de status em vez de abrir vazia.
            UI.levelUpIsPower = false;
        }
    }

    if (!UI.levelUpIsPower)
        rollUpgradeChoices(GAME.run, player, gen, GAME.run.choiceCount);

    GAME.run.selected = -1;
    GAME.gameState = LEVEL_UP;
}

void handleLevelUpChoice(GameState frameState) {
    // ---------------- ESCOLHA DA MELHORIA ----------------
    // Dois passos: a carta so MARCA, e o botao de confirmar e quem aplica.
    // Da para trocar de ideia quantas vezes quiser antes de confirmar.
    if (frameState == LEVEL_UP && IsMouseButtonPressed(MOUSE_BUTTON_LEFT)) {
        const Vector2 cardCursor = GetMousePosition();

        // O quadro de status e desenhado POR CIMA das cartas, entao o
        // clique nele tem de ser consumido antes - senao escolheria a carta
        // que estiver embaixo.
        bool clickUsedByStats = false;

        if (IsMouseButtonPressed(MOUSE_BUTTON_LEFT)) {
            const Vector2 statsClick = GetMousePosition();

            if (CheckCollisionPointRec(statsClick, levelUpStatsButton)) {
                UI.levelUpStatsOpen = !UI.levelUpStatsOpen;
                clickUsedByStats = true;
            } else if (UI.levelUpStatsOpen &&
                       CheckCollisionPointRec(statsClick, levelUpStatsPanel)) {
                clickUsedByStats = true;
            }
        }

        for (int slot = 0; slot < GAME.run.choiceCount && !clickUsedByStats; slot++) {
            if (GAME.run.choices[slot] < 0)
                continue;

            if (CheckCollisionPointRec(cardCursor, UI.levelUpCards[slot])) {
                GAME.run.selected = slot;
                break;
            }
        }

        // O botao so vale com uma carta marcada: sem isso, clicar nele
        // antes de escolher leria levelUpChoices[-1].
        if (GAME.run.selected >= 0 &&
            CheckCollisionPointRec(cardCursor, levelUpConfirmButton)) {
            const int chosenCard = GAME.run.choices[GAME.run.selected];

            UI.levelUpStatsOpen = false;   // nao carrega aberto para a proxima tela

            if (UI.levelUpIsPower) {
                applyPower(chosenCard, GAME.powers);
            } else {
                applyUpgrade(chosenCard, player, GAME.run);

                // CURATIVO e cura pontual, entao acende o brilho igual ao
                // orbe. O applyUpgrade e quem soma a vida (ele respeita o
                // teto), e aqui so liga o efeito - chamar o healPlayer
                // curaria de novo.
                if (chosenCard == UP_HEAL) {
                    player.healEffectPlaying = true;
                    player.healEffectFrame = 0;
                    player.healEffectTimer = 0.0f;
                }
            }

            // O applyUpgrade mexe no stats.speed; quem anda e o corpo,
            // que e do Players e nao da progressao. Sincroniza aqui.
            player.body.speed = (float)player.speed;

            GAME.run.pendingLevelUps--;

            // Dois niveis de uma vez: sorteia a proxima tela em vez de
            // devolver o player ao jogo com uma escolha ainda na fila.
            if (GAME.run.pendingLevelUps > 0) {
                openLevelUpScreen();
            } else {
                GAME.run.selected = -1;
                GAME.gameState = PLAYING;
            }
        }
    }
}

// ---- O BRILHO DO LEVEL UP ----
// Ver o levelUp.h: por que o contador nao mora onde o efeito nasce.
void updateLevelUpGlow() {
    // Roda em TEMPO REAL e com o jogo seguindo normalmente: o player ainda
    // anda, atira e pode levar dano enquanto o brilho toca. So quando a
    // animacao acaba e que a tela de melhoria abre.
    if (GAME.run.effectPlaying) {
        GAME.run.effectTimer += GetFrameTime();

        if (GAME.run.effectTimer >= levelUpFrameDuration) {
            GAME.run.effectTimer -= levelUpFrameDuration;
            GAME.run.effectFrame++;

            if (GAME.run.effectFrame >= effectsSprites.levelUpFrames) {
                GAME.run.effectPlaying = false;
                GAME.run.effectFrame = 0;

                // So abre se a run ainda estiver de pe. Morrer durante o
                // brilho encerra a partida, e a tela de melhoria nao pode
                // subir por cima do game over.
                if (GAME.gameState == PLAYING && GAME.run.pendingLevelUps > 0)
                    openLevelUpScreen();
            }
        }
    }
}
