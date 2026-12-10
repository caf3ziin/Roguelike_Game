// Implementacao de userInterface.h - ver a documentacao dele.

#include "userInterface.h"
#include "gameState.h"
#include "uiState.h"
#include "uiLayout.h"
#include "uiWidgets.h"
#include "sprites.h"
#include "worldCollision.h"
#include "runProgression.h"
#include "economy.h"
#include "saveFile.h"
#include "skillTree.h"
#include "runFlow.h"
#include "audio.h"
#include "instructionsContent.h"
#include "tuning.h"

#include <cstring>

using namespace std;

// Cor de cada modo: verde calmo, azul neutro, vermelho de aviso. static porque
// so esta tela usa - nao e layout (nao e posicao nem tamanho), entao nao tem
// o que fazer no uiLayout.h.
static const Color difficultyColors[DIFFICULTY_COUNT] = {
    (Color){  60, 140,  70, 255 },
    (Color){  45,  90, 160, 255 },
    (Color){ 150,  55,  55, 255 }
};

void drawMenuScreen() {
    DrawTexturePro(
        uiTextures.menuBackground,
        (Rectangle){0, 0, (float)uiTextures.menuBackground.width, (float)uiTextures.menuBackground.height},
        (Rectangle){0, 0, (float)GAME.screen.Width, (float)GAME.screen.Height},
        (Vector2){0, 0},
        0.0f,
        WHITE
    );
    Vector2 mousePosition = GetMousePosition();
    // com a janela de configuracoes aberta por cima, os botoes do menu
    // nao respondem mais: nao devem acender com o cursor tambem
    bool menuButtonsActive = GAME.gameState == MENU;
    bool startButtonHovered = menuButtonsActive &&
        CheckCollisionPointRec(mousePosition, startButton);

    DrawText("DENUO", GAME.screen.Center.x - 100.0f, 150.0f, 60, WHITE);
    DrawText("A Roguelike Project", GAME.screen.Center.x - 150.0f, 200.0f, 30, WHITE);

    DrawRectangleRec(
        startButton,
        startButtonHovered ? DARKGREEN : GREEN
    );
    DrawRectangleLinesEx(startButton, 3.0f, WHITE);

    DrawText(
        "INICIAR",
        startButton.x + startButton.width / 2.0f - MeasureText("INICIAR", 30) / 2.0f,
        startButton.y + 15.0f,
        30,
        WHITE
    );
    bool statusTreeButtonHovered = menuButtonsActive &&
        CheckCollisionPointRec(mousePosition, statusTreeButton);
    DrawRectangleRec(
        statusTreeButton,
        statusTreeButtonHovered ? DARKBLUE : BLUE
    );
    DrawRectangleLinesEx(statusTreeButton, 3.0f, WHITE);
    DrawText(
        "ARVORE DE STATUS",
        statusTreeButton.x + statusTreeButton.width / 2.0f -
            MeasureText("ARVORE DE STATUS", 18) / 2.0f,
        statusTreeButton.y + 21.0f,
        18,
        WHITE
    );

    bool instructionsHovered = menuButtonsActive &&
        CheckCollisionPointRec(mousePosition, instructionsButton);
    DrawRectangleRec(
        instructionsButton,
        instructionsHovered ? DARKPURPLE : PURPLE
    );
    DrawRectangleLinesEx(instructionsButton, 3.0f, WHITE);
    DrawText(
        "INSTRUCOES",
        instructionsButton.x + instructionsButton.width / 2.0f -
            MeasureText("INSTRUCOES", 20) / 2.0f,
        instructionsButton.y + 20.0f,
        20,
        WHITE
    );

    bool menuSettingsHovered = menuButtonsActive &&
        CheckCollisionPointRec(mousePosition, menuSettingsButton);
    DrawRectangleRec(
        menuSettingsButton,
        menuSettingsHovered ? GRAY : DARKGRAY
    );
    DrawRectangleLinesEx(menuSettingsButton, 3.0f, WHITE);
    DrawText(
        "CONFIGURACOES",
        menuSettingsButton.x + menuSettingsButton.width / 2.0f -
            MeasureText("CONFIGURACOES", 20) / 2.0f,
        menuSettingsButton.y + 20.0f,
        20,
        WHITE
    );

    // Vermelho de proposito: e o unico botao destrutivo da tela,
    // entao nao deve parecer igual aos outros.
    bool quitHovered = menuButtonsActive &&
        CheckCollisionPointRec(mousePosition, quitButton);
    DrawRectangleRec(quitButton, quitHovered ? RED : MAROON);
    DrawRectangleLinesEx(quitButton, 3.0f, WHITE);
    DrawText(
        "SAIR",
        quitButton.x + quitButton.width / 2.0f -
            MeasureText("SAIR", 20) / 2.0f,
        quitButton.y + 20.0f,
        20,
        WHITE
    );

    // Aviso do reset e a confirmacao de que ele aconteceu. Sem isso
    // o CTRL+F10 apaga tudo sem dar nenhum sinal na tela.
    // Preso ao menuButtonsActive: com as configuracoes abertas por
    // cima, a tecla nao responde, entao a dica nao deve aparecer.
    if (menuButtonsActive)
        DrawText("CTRL+F10 - Resetar o save",
            10, GAME.screen.Height - 28, 18, Fade(WHITE, 0.6f));

    if (menuButtonsActive && UI.saveResetMessageTimer > 0.0f) {
        DrawRectangle(
            GAME.screen.Center.x - MeasureText("SAVE RESETADO", 24) / 2 - 10,
            GAME.screen.Center.y - 5,
            MeasureText("SAVE RESETADO", 24) + 20,
            30, BLACK
        );
        
        DrawText("SAVE RESETADO",
            (int)GAME.screen.Center.x - MeasureText("SAVE RESETADO", 24) / 2,
            (int)GAME.screen.Center.y, 24, GOLD);
    }
}

void drawDifficultyScreen() {
    // ---- TELA DE ESCOLHA DE DIFICULDADE ----
    DrawTexturePro(
        uiTextures.menuBackground,
        (Rectangle){0, 0, (float)uiTextures.menuBackground.width, (float)uiTextures.menuBackground.height},
        (Rectangle){0, 0, (float)GAME.screen.Width, (float)GAME.screen.Height},
        (Vector2){0, 0},
        0.0f,
        WHITE
    );
    DrawRectangle(0, 0, GAME.screen.Width, GAME.screen.Height, Fade(BLACK, 0.7f));

    DrawRectangleRec(difficultyPanel, Fade(BLACK, 0.85f));
    DrawRectangleLinesEx(difficultyPanel, 3.0f, WHITE);

    DrawText("DIFICULDADE",
        (int)GAME.screen.Center.x - MeasureText("DIFICULDADE", 36) / 2,
        150, 36, WHITE);

    const char* subtitle = "vale para esta run inteira";
    DrawText(subtitle,
        (int)GAME.screen.Center.x - MeasureText(subtitle, 16) / 2,
        196, 16, Fade(WHITE, 0.6f));

    const Vector2 difficultyCursor = GetMousePosition();

    for (int i = 0; i < DIFFICULTY_COUNT; i++) {
        const DifficultySettings& mode = DIFFICULTIES[i];
        const Rectangle card = difficultyCard(i);

        const bool hovered =
            CheckCollisionPointRec(difficultyCursor, card);

        // A que ja esta escolhida (a da ultima run) fica marcada,
        // para o player ver no que jogou da ultima vez.
        const bool current = (Difficulty)i == GAME.difficulty;

        DrawRectangleRec(card,
            hovered ? difficultyColors[i]
                    : Fade(difficultyColors[i], 0.45f));

        DrawRectangleLinesEx(card, current ? 4.0f : 2.0f,
            current ? GOLD : WHITE);

        DrawText(mode.name,
            (int)(card.x + card.width / 2.0f - MeasureText(mode.name, 28) / 2.0f),
            (int)card.y + 24, 28, WHITE);

        DrawText(mode.summary,
            (int)(card.x + card.width / 2.0f - MeasureText(mode.summary, 14) / 2.0f),
            (int)card.y + 60, 14, Fade(WHITE, 0.75f));

        DrawLineEx(
            (Vector2){ card.x + 24.0f, card.y + 88.0f },
            (Vector2){ card.x + card.width - 24.0f, card.y + 88.0f },
            1.0f, Fade(WHITE, 0.3f));

        // O detalhe nao cabe numa linha so na largura da carta:
        // quebra por palavra, medindo de verdade em vez de chutar
        // um numero de caracteres.
        const float textLimit = card.width - 32.0f;
        char line[96] = { 0 };
        int lineLength = 0;
        int lineY = (int)card.y + 104;

        for (int c = 0; ; c++) {
            const char letter = mode.detail[c];
            const bool endOfText = (letter == '\0');

            if (!endOfText && letter != ' ' &&
                lineLength < (int)sizeof(line) - 1) {
                line[lineLength++] = letter;
                line[lineLength] = '\0';
                continue;
            }

            // Chegou num espaco (ou no fim): testa se a palavra
            // seguinte ainda cabe nesta linha.
            //
            // A espiada so vale se AINDA HA texto: no fim da
            // string, olhar detail[c + 1] ja seria ler depois do
            // terminador.
            int wordLength = 0;

            if (!endOfText)
                while (mode.detail[c + 1 + wordLength] != '\0' &&
                       mode.detail[c + 1 + wordLength] != ' ')
                    wordLength++;

            char candidate[96];
            TextCopy(candidate, line);

            if (!endOfText && wordLength > 0) {
                const int used = TextLength(candidate);

                if (used + 1 + wordLength < (int)sizeof(candidate)) {
                    candidate[used] = ' ';
                    for (int k = 0; k < wordLength; k++)
                        candidate[used + 1 + k] = mode.detail[c + 1 + k];
                    candidate[used + 1 + wordLength] = '\0';
                }
            }

            const bool mustBreak =
                endOfText ||
                MeasureText(candidate, 14) > (int)textLimit;

            if (mustBreak) {
                DrawText(line, (int)card.x + 16, lineY, 14,
                    Fade(WHITE, 0.85f));
                lineY += 20;
                lineLength = 0;
                line[0] = '\0';

                if (endOfText)
                    break;
            } else if (lineLength > 0) {
                line[lineLength++] = ' ';
                line[lineLength] = '\0';
            }
        }
    }

    const bool backHovered =
        CheckCollisionPointRec(difficultyCursor, difficultyBackButton);

    DrawRectangleRec(difficultyBackButton, backHovered ? BLUE : DARKBLUE);
    DrawRectangleLinesEx(difficultyBackButton, 2.0f, WHITE);
    DrawText("VOLTAR",
        (int)(difficultyBackButton.x + difficultyBackButton.width / 2.0f -
            MeasureText("VOLTAR", 20) / 2.0f),
        (int)difficultyBackButton.y + 14, 20, WHITE);
}

void drawInstructionsScreen() {
    DrawTexturePro(
        uiTextures.menuBackground,
        (Rectangle){0, 0, (float)uiTextures.menuBackground.width, (float)uiTextures.menuBackground.height},
        (Rectangle){0, 0, (float)GAME.screen.Width, (float)GAME.screen.Height},
        (Vector2){0, 0},
        0.0f,
        WHITE
    );
    DrawRectangle(0, 0, GAME.screen.Width, GAME.screen.Height, Fade(BLACK, 0.7f));

    DrawRectangleRec(instructionsPanel, Fade(BLACK, 0.85f));
    DrawRectangleLinesEx(instructionsPanel, 3.0f, WHITE);

    DrawText("INSTRUCOES",
        (int)GAME.screen.Center.x - MeasureText("INSTRUCOES", 36) / 2,
        (int)instructionsPanel.y + 20, 36, WHITE);

    // ---- conteudo da pagina aberta ----
    const InstructionPage& page = instructionPages[UI.instructionPage];

    DrawText(page.title, (int)instructionsPanel.x + 60,
        (int)instructionsPanel.y + 80, 26, GOLD);

    for (int i = 0; i < page.lineCount; i++) {
        const int lineY = (int)instructionsPanel.y + 128 + i * 30;
        const InstructionLine& line = page.lines[i];

        if (line.key == nullptr) {
            // linha corrida: ocupa a largura toda do painel
            DrawText(line.text, (int)instructionsPanel.x + 70, lineY, 19, LIGHTGRAY);
        } else {
            // duas colunas: tecla a esquerda, o que ela faz a direita
            DrawText(line.key, (int)instructionsPanel.x + 70, lineY, 19, LIGHTGRAY);
            DrawText(line.text, (int)instructionsPanel.x + 290, lineY, 19, WHITE);
        }
    }

    // ---- paginacao ----
    const Vector2 pageCursor = GetMousePosition();
    const char* pageLabel =
        TextFormat("%d / %d", UI.instructionPage + 1, instructionPageCount);

    DrawText(pageLabel,
        (int)GAME.screen.Center.x - MeasureText(pageLabel, 20) / 2,
        (int)instructionsPanel.y + 480, 20, Fade(WHITE, 0.7f));

    const Rectangle pageArrows[2] =
        { instructionsPrevButton, instructionsNextButton };
    const char* arrowGlyphs[2] = { "<", ">" };

    for (int side = 0; side < 2; side++) {
        const bool arrowHovered =
            CheckCollisionPointRec(pageCursor, pageArrows[side]);

        DrawRectangleRec(pageArrows[side], arrowHovered ? BLUE : DARKBLUE);
        DrawRectangleLinesEx(pageArrows[side], 2.0f, WHITE);
        DrawText(arrowGlyphs[side],
            (int)(pageArrows[side].x + pageArrows[side].width / 2.0f) -
                MeasureText(arrowGlyphs[side], 24) / 2,
            (int)pageArrows[side].y + 13, 24, WHITE);
    }

    bool backHovered =
        CheckCollisionPointRec(pageCursor, instructionsBackButton);
    DrawRectangleRec(instructionsBackButton, backHovered ? BLUE : DARKBLUE);
    DrawRectangleLinesEx(instructionsBackButton, 2.0f, WHITE);
    DrawText("VOLTAR",
        (int)(instructionsBackButton.x + instructionsBackButton.width / 2.0f) -
            MeasureText("VOLTAR", 20) / 2,
        (int)instructionsBackButton.y + 15, 20, WHITE);
}

void drawMapScreen() {
    // ---------------- MAPA ----------------
    // O mundo inteiro (5024x5024) espremido num quadrado na tela.
    // O jogo fica parado enquanto isto esta aberto: a atualizacao
    // toda e travada por PLAYING/PLAYER_DYING, e MAP nao e nenhum
    // dos dois - entao nada anda, nada nasce e nada ataca.
    DrawRectangle(0, 0, GAME.screen.Width, GAME.screen.Height,
        (Color){ 18, 20, 26, 255 });

    DrawText("MAPA",
        (int)GAME.screen.Center.x - MeasureText("MAPA", 32) / 2,
        42, 32, GOLD);

    // Area quadrada porque o mundo e quadrado: esticar para a tela
    // inteira deformaria as distancias e o mapa mentiria.
    const Rectangle mapArea = { 380.0f, 96.0f, 520.0f, 520.0f };
    const float mapScale = mapArea.width / (float)GAME.world.Width;

    // Converte uma posicao do mundo para o ponto dela no mapa.
    auto toMap = [&](Vector2 worldPosition) {
        return (Vector2){
            mapArea.x + worldPosition.x * mapScale,
            mapArea.y + worldPosition.y * mapScale
        };
    };

    DrawRectangleRec(mapArea, (Color){ 34, 48, 34, 255 });   // chao

    // ---- TERRENO ----
    // Só os tiles SOLIDOS sao desenhados: o chao ja e o fundo, e
    // varrer 24 mil tiles desenhando todos seria desenhar 24 mil
    // retangulos por frame para pintar de verde o que ja e verde.
    const float tileOnMap = GAME.TILE * mapScale;
    const float tileDrawSize = tileOnMap + 1.0f;   // +1 fecha a fresta entre eles

    for (int tileY = 0; tileY < GAME.MAP_H; tileY++) {
        for (int tileX = 0; tileX < GAME.MAP_W; tileX++) {
            const TileType tile = tileAt(tileX, tileY);

            if (tile == FLOOR)
                continue;

            DrawRectangle(
                (int)(mapArea.x + tileX * tileOnMap),
                (int)(mapArea.y + tileY * tileOnMap),
                (int)tileDrawSize, (int)tileDrawSize,
                tile == WATER ? (Color){ 40, 70, 110, 255 }
                              : (Color){ 52, 58, 50, 255 });
        }
    }

    DrawRectangleLinesEx(mapArea, 2.0f, Fade(WHITE, 0.45f));

    // ---- INIMIGOS: pontinhos vermelhos ----
    // Quem esta morrendo fica de fora: um ponto vermelho em cima de
    // um corpo mandaria o player atacar um lugar onde nao ha mais
    // ninguem. O chefe sai maior, que e a informacao que muda o que
    // se faz com ela.
    for (const Enemy& enemy : GAME.enemies) {
        if (enemy.enemyState == EnemyState::DYING)
            continue;

        const bool boss =
            enemy.type == MINOTAUR_1 ||
            enemy.type == MINOTAUR_2 ||
            enemy.type == MINOTAUR_3;

        const Vector2 spot = toMap(enemy.body.position);

        if (boss)
            DrawRectangle((int)spot.x - 3, (int)spot.y - 3, 7, 7,
                (Color){ 255, 90, 60, 255 });
        else
            DrawRectangle((int)spot.x - 1, (int)spot.y - 1, 3, 3,
                (Color){ 220, 60, 60, 255 });
    }

    // ---- ORBES DE VIDA: cruzes verdes ----
    for (const HealthOrb& orb : GAME.run.healthOrbs) {
        const Vector2 spot = toMap(orb.position);
        const Color healGreen = { 90, 230, 110, 255 };

        DrawRectangle((int)spot.x - 5, (int)spot.y - 1, 11, 3, healGreen);
        DrawRectangle((int)spot.x - 1, (int)spot.y - 5, 3, 11, healGreen);
    }

    // ---- PLAYER: quadrado azul ----
    // Desenhado por ULTIMO, para nunca sumir embaixo de um ponto de
    // inimigo colado nele - que e justamente quando olhar o mapa
    // mais importa.
    {
        const Vector2 spot = toMap(player.body.position);

        DrawRectangle((int)spot.x - 5, (int)spot.y - 5, 10, 10,
            (Color){ 70, 150, 255, 255 });
        DrawRectangleLines((int)spot.x - 5, (int)spot.y - 5, 10, 10, WHITE);
    }

    // ---- LEGENDA ----
    struct MapLegend { Color color; const char* label; };

    const MapLegend legend[] = {
        { (Color){  70, 150, 255, 255 }, "voce" },
        { (Color){ 220,  60,  60, 255 }, "inimigos" },
        { (Color){ 255,  90,  60, 255 }, "chefe" },
        { (Color){  90, 230, 110, 255 }, "orbe de vida" }
    };
    const int legendCount = 4;

    // Centralizada: mede tudo antes de desenhar, senao a fileira
    // ficaria torta a cada palavra nova na legenda.
    const int legendGap = 34;
    int legendWidth = 0;

    for (int i = 0; i < legendCount; i++)
        legendWidth += 18 + MeasureText(legend[i].label, 18) +
                       (i + 1 < legendCount ? legendGap : 0);

    int legendX = (int)GAME.screen.Center.x - legendWidth / 2;
    const int legendY = 640;

    for (int i = 0; i < legendCount; i++) {
        DrawRectangle(legendX, legendY + 3, 12, 12, legend[i].color);
        DrawText(legend[i].label, legendX + 18, legendY, 18,
            Fade(WHITE, 0.85f));

        legendX += 18 + MeasureText(legend[i].label, 18) + legendGap;
    }

    DrawText("M ou ESC para voltar",
        (int)GAME.screen.Center.x -
            MeasureText("M ou ESC para voltar", 16) / 2,
        682, 16, Fade(WHITE, 0.5f));
}

void drawGameOverScreen() {
    // escurecimento e menu entram juntos, em fade, sobre o mundo congelado
    float fade = Clamp(UI.gameOverFadeTimer / gameOverFadeDuration, 0.0f, 1.0f);

    DrawRectangle(0, 0, GAME.screen.Width, GAME.screen.Height, Fade(BLACK, 0.7f * fade));

    DrawRectangleRec(gameOverWindow, Fade(DARKGRAY, fade));
    DrawRectangleLinesEx(gameOverWindow, 3.0f, Fade(WHITE, fade));

    DrawText("GAME OVER",
        (int)GAME.screen.Center.x - MeasureText("GAME OVER", 50) / 2,
        285, 50, Fade(RED, fade));

    // A conta do ouro, aqui e nao so no HUD: este e o instante em
    // que o player precisa entender a regra, porque e o instante em
    // que ela custou alguma coisa.
    const char* payoutText = (GAME.lastRunEarned > 0)
        ? TextFormat("%d de %d de ouro levados",
                     GAME.lastRunPayout, GAME.lastRunEarned)
        : "nenhum ouro juntado nesta run";

    DrawText(payoutText,
        (int)GAME.screen.Center.x - MeasureText(payoutText, 20) / 2,
        348, 20, Fade(GOLD, fade));

    bool gameOverHovered = CheckCollisionPointRec(GetMousePosition(), gameOverMenuButton);
    DrawRectangleRec(gameOverMenuButton, Fade(gameOverHovered ? BLUE : DARKBLUE, fade));
    DrawRectangleLinesEx(gameOverMenuButton, 2.0f, Fade(WHITE, fade));
    DrawText("VOLTAR AO MENU",
        (int)(gameOverMenuButton.x + gameOverMenuButton.width / 2.0f) -
            MeasureText("VOLTAR AO MENU", 20) / 2,
        (int)gameOverMenuButton.y + 17, 20, Fade(WHITE, fade));
}

void drawBossDefeatedScreen() {
    DrawRectangle(0, 0, GAME.screen.Width, GAME.screen.Height,
        Fade(BLACK, 0.7f));

    DrawRectangleRec(bossWindow, Fade((Color){ 26, 22, 30, 255 }, 0.96f));
    DrawRectangleLinesEx(bossWindow, 3.0f, (Color){ 230, 120, 80, 255 });

    const char* bossTitle = "CHEFE DERROTADO";
    DrawText(bossTitle,
        (int)GAME.screen.Center.x - MeasureText(bossTitle, 40) / 2,
        225, 40, (Color){ 255, 150, 100, 255 });

    const char* bossCount = TextFormat("minotauro %d de 3",
        GAME.bossesKilled);
    DrawText(bossCount,
        (int)GAME.screen.Center.x - MeasureText(bossCount, 18) / 2,
        276, 18, Fade(WHITE, 0.65f));

    // A informacao que decide o clique: o ouro saiu do risco.
    const char* bankedText = TextFormat("%d de ouro garantido",
        GAME.bankedGold);
    DrawText(bankedText,
        (int)GAME.screen.Center.x - MeasureText(bankedText, 28) / 2,
        324, 28, GOLD);

    const char* bankedHint =
        "nem morrendo voce perde esse ouro agora";
    DrawText(bankedHint,
        (int)GAME.screen.Center.x - MeasureText(bankedHint, 15) / 2,
        362, 15, Fade(WHITE, 0.55f));

    const Vector2 bossCursor = GetMousePosition();

    const bool bossContinueHovered =
        CheckCollisionPointRec(bossCursor, bossContinueButton);
    DrawRectangleRec(bossContinueButton,
        bossContinueHovered ? (Color){ 30, 120, 60, 255 }
                            : (Color){ 20, 80, 45, 255 });
    DrawRectangleLinesEx(bossContinueButton, 2.0f, WHITE);
    DrawText("CONTINUAR",
        (int)(bossContinueButton.x + bossContinueButton.width / 2.0f) -
            MeasureText("CONTINUAR", 20) / 2,
        (int)bossContinueButton.y + 12, 20, WHITE);
    DrawText("so o ouro novo volta ao risco",
        (int)(bossContinueButton.x + bossContinueButton.width / 2.0f) -
            MeasureText("so o ouro novo volta ao risco", 11) / 2,
        (int)bossContinueButton.y + 36, 11, Fade(WHITE, 0.65f));

    const bool bossMenuHovered =
        CheckCollisionPointRec(bossCursor, bossMenuButton);
    DrawRectangleRec(bossMenuButton, bossMenuHovered ? BLUE : DARKBLUE);
    DrawRectangleLinesEx(bossMenuButton, 2.0f, WHITE);
    DrawText("VOLTAR AO MENU",
        (int)(bossMenuButton.x + bossMenuButton.width / 2.0f) -
            MeasureText("VOLTAR AO MENU", 20) / 2,
        (int)bossMenuButton.y + 12, 20, WHITE);
    DrawText("encerra a run e gasta na arvore",
        (int)(bossMenuButton.x + bossMenuButton.width / 2.0f) -
            MeasureText("encerra a run e gasta na arvore", 11) / 2,
        (int)bossMenuButton.y + 36, 11, Fade(WHITE, 0.65f));
}

void drawVictoryScreen() {
    DrawRectangle(0, 0, GAME.screen.Width, GAME.screen.Height,
        Fade(BLACK, 0.75f));

    DrawRectangleRec(victoryWindow, Fade((Color){ 24, 28, 38, 255 }, 0.95f));
    DrawRectangleLinesEx(victoryWindow, 3.0f, GOLD);

    DrawText("VITORIA",
        (int)GAME.screen.Center.x - MeasureText("VITORIA", 54) / 2,
        185, 54, GOLD);

    const char* victorySubtitle = "os tres minotauros cairam";
    DrawText(victorySubtitle,
        (int)GAME.screen.Center.x - MeasureText(victorySubtitle, 18) / 2,
        250, 18, Fade(WHITE, 0.7f));

    // Resumo da run. Linha a linha, com o rotulo a esquerda e o
    // numero a direita, para a coluna de numeros ficar alinhada.
    const int minutes = (int)(GAME.run.elapsed / 60.0f);
    const int seconds = (int)GAME.run.elapsed % 60;

    // Uma linha por vez, e NAO um array montado antes do desenho:
    // o TextFormat do raylib so tem quatro buffers rotativos, e as
    // cinco linhas daqui guardadas de uma vez faziam a primeira
    // ("tempo") mostrar o valor da ultima ("poderes"). Era o mesmo
    // defeito do quadro de status.
    int summaryY = 296;

    auto victoryLine = [&](const char* label, const char* value) {
        DrawText(label, 380, summaryY, 20, Fade(WHITE, 0.75f));
        DrawText(value, 900 - MeasureText(value, 20), summaryY, 20, WHITE);
        summaryY += 30;
    };

    victoryLine("tempo", TextFormat("%d:%02d", minutes, seconds));
    victoryLine("nivel alcancado", TextFormat("%d", GAME.run.level));
    victoryLine("inimigos mortos",
                TextFormat("%d", GAME.normalEnemiesKilled));
    victoryLine("ouro da run",
                TextFormat("%d", GAME.bankedGold + GAME.runGold));
    victoryLine("poderes", TextFormat("%d / %d",
                GAME.powers.usedSlots(), powerSlotCount));

    const Vector2 victoryCursor = GetMousePosition();

    const bool continueHovered =
        CheckCollisionPointRec(victoryCursor, victoryContinueButton);
    DrawRectangleRec(victoryContinueButton,
        continueHovered ? (Color){ 30, 120, 60, 255 }
                        : (Color){ 20, 80, 45, 255 });
    DrawRectangleLinesEx(victoryContinueButton, 2.0f, WHITE);
    DrawText("CONTINUAR",
        (int)(victoryContinueButton.x + victoryContinueButton.width / 2.0f) -
            MeasureText("CONTINUAR", 20) / 2,
        (int)victoryContinueButton.y + 12, 20, WHITE);
    DrawText("os inimigos nao param de piorar",
        (int)(victoryContinueButton.x + victoryContinueButton.width / 2.0f) -
            MeasureText("os inimigos nao param de piorar", 12) / 2,
        (int)victoryContinueButton.y + 36, 12, Fade(WHITE, 0.65f));

    const bool victoryMenuHovered =
        CheckCollisionPointRec(victoryCursor, victoryMenuButton);
    DrawRectangleRec(victoryMenuButton,
        victoryMenuHovered ? BLUE : DARKBLUE);
    DrawRectangleLinesEx(victoryMenuButton, 2.0f, WHITE);
    DrawText("VOLTAR AO MENU",
        (int)(victoryMenuButton.x + victoryMenuButton.width / 2.0f) -
            MeasureText("VOLTAR AO MENU", 20) / 2,
        (int)victoryMenuButton.y + 12, 20, WHITE);
    DrawText("o ouro ja esta salvo",
        (int)(victoryMenuButton.x + victoryMenuButton.width / 2.0f) -
            MeasureText("o ouro ja esta salvo", 12) / 2,
        (int)victoryMenuButton.y + 36, 12, Fade(WHITE, 0.65f));
}

// ---------------- QUADRO DE STATUS DA RUN ----------------
// Um desenho so, usado na pausa E na tela de melhoria. Com dois stats de
// dano e seis poderes, o player precisa de um lugar onde conferir o que ele
// de fato tem - antes disso a unica forma era contar as cartas de cabeca.
// ---- CUIDADO AO MEXER AQUI: NAO GUARDE TextFormat() PARA DEPOIS ----
// O TextFormat do raylib devolve ponteiro para um de apenas QUATRO buffers
// estaticos rotativos (MAX_TEXTFORMAT_BUFFERS, no rtext.c). A primeira
// versao deste quadro montava as 14 linhas num array e so dai desenhava:
// na hora do desenho, 10 dos 14 ponteiros ja tinham sido reescritos por
// chamadas posteriores, e o quadro mostrava o numero de OUTRA linha em cada
// uma delas (o "ataque fisico" mostrava o vampirismo, a "vida" mostrava o
// cooldown do dash). Nao dava erro de compilacao nem crash: so numero
// errado na tela.
//
// Por isso cada linha aqui e formatada e desenhada na mesma chamada, uma
// por vez, e nenhum const char* de TextFormat sobrevive a linha dele.
//
// A outra mudanca e de linguagem: o quadro agora fala como as CARTAS
// falam. A carta diz "+40% no raio de coleta" e o quadro dizia "raio de
// coleta 100%" - com o valor de fabrica aparecendo como 100%, que se le
// como "ja esta no maximo". Mesma coisa no alcance (a carta em %, o quadro
// em pixels) e na perfuracao (a carta "atravessa 2", o quadro
// "perfuracao 2"). Agora os dois dizem a mesma coisa do mesmo jeito, e
// zero virou palavra ("nao fere", "nenhuma") - um 0 numa coluna de numeros
// se le como defeito, nao como "ainda nao peguei".
void drawRunStatsPanel(Rectangle area) {
    DrawRectangleRec(area, Fade((Color){ 18, 20, 28, 255 }, 0.96f));
    DrawRectangleLinesEx(area, 2.0f, Fade(WHITE, 0.55f));

    DrawText("STATUS DA RUN", (int)area.x + 18, (int)area.y + 14, 20, GOLD);

    const int padding    = 18;
    const int statFont   = 16;
    const int statStep   = 19;
    const int headerFont = 15;
    const int headerAbove = 12;   // respiro antes de um titulo de secao
    const int headerBelow = 7;

    const int labelX     = (int)area.x + padding;
    const int valueRight = (int)(area.x + area.width) - padding;

    // Os valores de fabrica, para medir o quanto se andou a partir deles em
    // vez de repetir os numeros aqui. Mesmo recurso do upgradeStatusLine.
    const PlayerRunStats base;

    int lineY = (int)area.y + 46;

    // Titulo de secao com uma regrinha fina do lado. Quatorze linhas
    // soltas eram uma parede: agrupadas, o olho acha o que procura.
    auto section = [&](const char* name, bool first) {
        if (!first)
            lineY += headerAbove;

        DrawText(name, labelX, lineY, headerFont, Fade(GOLD, 0.8f));

        const float ruleY = (float)lineY + headerFont * 0.5f;
        const float ruleX = (float)labelX + MeasureText(name, headerFont) + 10.0f;

        DrawLineEx((Vector2){ ruleX, ruleY },
                   (Vector2){ (float)valueRight, ruleY },
                   1.0f, Fade(GOLD, 0.2f));

        lineY += headerFont + headerBelow;
    };

    // Uma linha: rotulo na esquerda, valor encostado na direita para a
    // coluna de numeros ficar alinhada.
    auto stat = [&](const char* label, const char* value, Color color) {
        DrawText(label, labelX, lineY, statFont, Fade(WHITE, 0.55f));
        DrawText(value, valueRight - MeasureText(value, statFont), lineY,
                 statFont, color);

        lineY += statStep;
    };

    // Cinza para o que o player ainda nao tem: distingue de relance "nao
    // peguei" de "peguei e e isso".
    const Color vazio   = Fade(WHITE, 0.3f);
    const Color fisico  = { 255, 170, 90, 255 };
    const Color magico  = { 170, 140, 255, 255 };

    // ---------------- DANO ----------------
    // Primeiro e colorido: e a pergunta que faz o player abrir o quadro.
    section("DANO", true);

    // A MESMA conta do disparo (attackPower x damageScale), e nao o
    // attackPower cru: se algum dia o damageScale voltar a ser mexido, o
    // quadro acompanha sozinho em vez de mentir.
    stat("dano por bala",
         TextFormat("%d", (int)(player.attackPower * player.damageScale)),
         fisico);

    stat("ataque magico", TextFormat("%d", player.magicPower), magico);

    // Machado e investida agora escalam com o ataque fisico. Antes eram
    // numeros fixos (30 e 25/50/75) contra inimigo que multiplica a vida
    // por 3 na run, e o quadro dizia "ataque fisico" para um stat que so
    // mexia na bala.
    if (GAME.axeOwned)
        stat("machado", TextFormat("%d por golpe", axeDamage(player)), fisico);
    else
        stat("machado", "nao tem", vazio);

    const int dashHit = dashHitDamage(player);

    if (dashHit > 0)
        stat("investida (dash)", TextFormat("%d por inimigo", dashHit), fisico);
    else
        stat("investida (dash)", "nao fere", vazio);

    if (player.lifeSteal > 0)
        stat("vida por morte", TextFormat("+%d", player.lifeSteal), WHITE);
    else
        stat("vida por morte", "nenhuma", vazio);

    // ---------------- DEFENSIVO ----------------
    section("DEFENSIVO", false);

    stat("vida", TextFormat("%d / %d", player.healthPoints,
                            player.maxHealthPoints), WHITE);

    // A defesa corta uma porcentagem do dano recebido, entao e assim que
    // ela aparece: "defesa 12" nao dizia de que 12 se tratava.
    if (player.defense > 0)
        stat("dano recebido", TextFormat("-%d%%", player.defense), WHITE);
    else
        stat("dano recebido", "cheio", vazio);

    if (player.healthRegen > 0.0f)
        stat("regeneracao", TextFormat("+%.1f por seg", player.healthRegen), WHITE);
    else
        stat("regeneracao", "nenhuma", vazio);

    // ---------------- TIRO ----------------
    section("TIRO", false);

    // "disparo", e nao "tiro": com o leque da ESCOPETA um disparo solta
    // varias balas, e "tiros por seg" nao dizia qual dos dois era.
    stat("cadencia",
         TextFormat("%.2f disparo/s", player.attackDelay > 0.0f
                    ? 1.0f / player.attackDelay : 0.0f), WHITE);

    stat("balas por disparo", TextFormat("%d", player.projectileCount), WHITE);

    // Perfuracao conta inimigos A MAIS, igual a carta: "perfuracao 0" se
    // lia como "a bala nao acerta ninguem".
    if (player.projectilePierce > 0)
        stat("atravessa", TextFormat("+%d inimigos", player.projectilePierce), WHITE);
    else
        stat("atravessa", "nao atravessa", vazio);

    // Em % do padrao, como a carta diz. Pixel percorrido nao e unidade que
    // o player tenha como julgar.
    const int rangeBonus = base.projectileRange > 0.0f
        ? (int)roundf((player.projectileRange / base.projectileRange - 1.0f) * 100.0f)
        : 0;

    if (rangeBonus != 0)
        stat("alcance", TextFormat("+%d%%", rangeBonus), WHITE);
    else
        stat("alcance", "padrao", vazio);

    // ---------------- MOVIMENTO ----------------
    section("MOVIMENTO", false);

    // Absoluto E o quanto subiu: o absoluto e o que compara com a
    // velocidade do inimigo (zumbi 2,0, lobo 3,5), e o ganho e o que
    // conversa com a carta.
    const float speedBonus = player.speed - base.speed;

    if (speedBonus > 0.05f)
        stat("velocidade", TextFormat("%.1f  (+%.1f)", player.speed, speedBonus), WHITE);
    else
        stat("velocidade", TextFormat("%.1f", player.speed), WHITE);

    stat("dash a cada", TextFormat("%.1fs", player.dashCooldown), WHITE);

    const int magnetBonus =
        (int)roundf((player.magnetScale - base.magnetScale) * 100.0f);

    if (magnetBonus != 0)
        stat("raio de coleta", TextFormat("+%d%%", magnetBonus), WHITE);
    else
        stat("raio de coleta", "padrao", vazio);

    // ---------------- PODERES ----------------
    // Buffer proprio em vez de TextFormat: o titulo e lido duas vezes
    // dentro do section (MeasureText e DrawText), e aqui o ponteiro
    // atravessa uma chamada de funcao. Funciona com TextFormat hoje, mas e
    // justo o tipo de ponteiro emprestado que criou o bug aqui em cima.
    char powersTitle[48];
    snprintf(powersTitle, sizeof(powersTitle), "PODERES  %d / %d",
             GAME.powers.usedSlots(), powerSlotCount);

    section(powersTitle, false);

    bool anyPower = false;

    for (int i = 0; i < POWER_COUNT; i++) {
        if (GAME.powers.level[i] <= 0)
            continue;

        anyPower = true;

        // O dano por acerto e o que torna o "ataque magico" legivel: ele
        // sozinho e multiplicador, e poder nenhum causa exatamente aquele
        // numero (o CHICOTE bate 0,70x e o RELAMPAGO 1,40x no nivel 1).
        const int hit = powerHitDamage(i, GAME.powers.level[i], player.magicPower);

        stat(POWERS[i].name,
             TextFormat("nivel %d, %d por acerto", GAME.powers.level[i], hit),
             magico);
    }

    if (!anyPower)
        stat("nenhum ainda", "", vazio);
}

void drawLevelUpScreen() {
    DrawRectangle(0, 0, GAME.screen.Width, GAME.screen.Height, Fade(BLACK, 0.75f));

    const char* levelText = TextFormat("NIVEL %d", GAME.run.level);
    DrawText(levelText,
        (int)GAME.screen.Center.x - MeasureText(levelText, 54) / 2,
        90, 54, SKYBLUE);

    // A tela de poder se anuncia: ela e rara (de cinco em cinco
    // niveis) e as cartas nela valem um slot, entao nao pode
    // parecer com a de status.
    const char* subtitle = UI.levelUpIsPower ? "ESCOLHA UM PODER"
                                          : "ESCOLHA UMA MELHORIA";
    DrawText(subtitle,
        (int)GAME.screen.Center.x - MeasureText(subtitle, 24) / 2,
        160, 24, UI.levelUpIsPower ? (Color){ 190, 130, 255, 255 } : WHITE);

    if (UI.levelUpIsPower) {
        const char* slotsText = TextFormat("SLOTS DE PODER: %d / %d",
            GAME.powers.usedSlots(), powerSlotCount);

        DrawText(slotsText,
            (int)GAME.screen.Center.x - MeasureText(slotsText, 16) / 2,
            190, 16, Fade(WHITE, 0.65f));
    }

    const Vector2 cardCursor = GetMousePosition();

    for (int slot = 0; slot < GAME.run.choiceCount; slot++) {
        const int choice = GAME.run.choices[slot];

        if (choice < 0)
            continue;

        const Rectangle card = UI.levelUpCards[slot];
        const bool cardHovered = CheckCollisionPointRec(cardCursor, card);
        const bool cardSelected = GAME.run.selected == slot;

        // A marcada ganha borda dourada e grossa; o hover e so um
        // realce mais fraco, para os dois estados nao se confundirem.
        DrawRectangleRec(card,
            cardSelected ? Fade(GOLD, 0.18f)
                         : (cardHovered ? DARKGRAY : Fade(DARKGRAY, 0.75f)));
        DrawRectangleLinesEx(card,
            cardSelected ? 5.0f : (cardHovered ? 3.0f : 2.0f),
            cardSelected ? GOLD : (cardHovered ? SKYBLUE : WHITE));

        // Nome e descricao vem de tabelas diferentes conforme o
        // tipo da tela, mas tudo abaixo daqui desenha igual.
        const char* name = UI.levelUpIsPower ? POWERS[choice].name
                                          : UPGRADES[choice].name;
        DrawText(name,
            (int)(card.x + card.width / 2.0f) - MeasureText(name, 26) / 2,
            (int)card.y + 40, 26,
            UI.levelUpIsPower ? (Color){ 200, 150, 255, 255 } : GOLD);

        // A descricao e quebrada em duas linhas no espaco: carta de
        // 300px nao cabe as frases maiores numa linha so.
        const char* description = UI.levelUpIsPower
            ? POWERS[choice].description
            : UPGRADES[choice].description;
        int breakAt = -1;

        if (MeasureText(description, 18) > (int)card.width - 30) {
            const int middle = (int)strlen(description) / 2;

            for (int offset = 0; offset < middle; offset++) {
                if (description[middle + offset] == ' ') { breakAt = middle + offset; break; }
                if (description[middle - offset] == ' ') { breakAt = middle - offset; break; }
            }
        }

        if (breakAt < 0) {
            DrawText(description,
                (int)(card.x + card.width / 2.0f) - MeasureText(description, 18) / 2,
                (int)card.y + 110, 18, LIGHTGRAY);
        } else {
            char firstLine[128] = { 0 };
            const int firstLength =
                breakAt < (int)sizeof(firstLine) - 1 ? breakAt : (int)sizeof(firstLine) - 1;

            memcpy(firstLine, description, firstLength);

            DrawText(firstLine,
                (int)(card.x + card.width / 2.0f) - MeasureText(firstLine, 18) / 2,
                (int)card.y + 110, 18, LIGHTGRAY);
            DrawText(description + breakAt + 1,
                (int)(card.x + card.width / 2.0f) -
                    MeasureText(description + breakAt + 1, 18) / 2,
                (int)card.y + 136, 18, LIGHTGRAY);
        }

        // O que esta melhoria ja rendeu, no rodape da carta. Quem
        // monta o texto e o runProgression, porque o numero de cada
        // uma sai da mesma tabela que define o efeito dela.
        char status[64] = { 0 };

        const bool hasStatus = UI.levelUpIsPower
            ? powerStatusLine(choice, GAME.powers,
                              status, (int)sizeof(status))
            : upgradeStatusLine(choice, player, GAME.run,
                                status, (int)sizeof(status));

        if (hasStatus) {
            // Cai para 14 se nao couber: os textos foram escritos
            // para caber em 16, mas um numero grande (+144% de
            // alcance) pode estourar, e cortar seria pior.
            int statusSize = 16;

            if (MeasureText(status, statusSize) > (int)card.width - 24)
                statusSize = 14;

            DrawText(status,
                (int)(card.x + card.width / 2.0f) -
                    MeasureText(status, statusSize) / 2,
                (int)(card.y + card.height) - 40, statusSize,
                Fade(WHITE, 0.6f));
        }
    }

    // ---- botao do quadro de status ----
    // No canto, longe das cartas: quem nao quiser nem repara. O
    // rotulo diz o que o clique FAZ, nao o que esta acontecendo.
    {
        const bool statsHovered =
            CheckCollisionPointRec(cardCursor, levelUpStatsButton);

        DrawRectangleRec(levelUpStatsButton,
            statsHovered ? (Color){ 60, 60, 80, 255 }
                         : (Color){ 38, 38, 52, 255 });
        DrawRectangleLinesEx(levelUpStatsButton, 2.0f, Fade(WHITE, 0.6f));

        const char* statsLabel =
            UI.levelUpStatsOpen ? "FECHAR STATUS" : "VER STATUS";

        DrawText(statsLabel,
            (int)(levelUpStatsButton.x + levelUpStatsButton.width / 2.0f) -
                MeasureText(statsLabel, 18) / 2,
            (int)levelUpStatsButton.y + 13, 18, WHITE);
    }

    // ---- botao de confirmar ----
    // Cinza e inerte enquanto nada esta marcado; verde e clicavel
    // assim que uma carta e escolhida.
    {
        const bool confirmReady = GAME.run.selected >= 0;
        const bool confirmHovered = confirmReady &&
            CheckCollisionPointRec(cardCursor, levelUpConfirmButton);

        DrawRectangleRec(levelUpConfirmButton,
            confirmReady ? (confirmHovered ? LIME : DARKGREEN)
                         : Fade(DARKGRAY, 0.6f));
        DrawRectangleLinesEx(levelUpConfirmButton, 2.0f,
            confirmReady ? WHITE : Fade(WHITE, 0.3f));

        const char* confirmText =
            confirmReady ? "CONFIRMAR" : "ESCOLHA UMA CARTA";
        const int confirmSize = 22;

        DrawText(confirmText,
            (int)(levelUpConfirmButton.x + levelUpConfirmButton.width / 2.0f) -
                MeasureText(confirmText, confirmSize) / 2,
            (int)levelUpConfirmButton.y + 16, confirmSize,
            confirmReady ? WHITE : Fade(WHITE, 0.45f));
    }

    // O quadro aberto fica POR CIMA das cartas, com um veu atras:
    // enquanto ele esta aberto a tela inteira e sobre ele.
    if (UI.levelUpStatsOpen) {
        DrawRectangle(0, 0, GAME.screen.Width, GAME.screen.Height,
            Fade(BLACK, 0.65f));
        drawRunStatsPanel(levelUpStatsPanel);

        const char* closeHint = "clique em FECHAR STATUS para voltar";
        DrawText(closeHint,
            (int)GAME.screen.Center.x - MeasureText(closeHint, 14) / 2,
            (int)(levelUpStatsPanel.y + levelUpStatsPanel.height) + 10,
            14, Fade(WHITE, 0.5f));

        // O botao e redesenhado por cima do veu: ele e a unica
        // coisa clicavel enquanto o quadro esta aberto.
        DrawRectangleRec(levelUpStatsButton, (Color){ 60, 60, 80, 255 });
        DrawRectangleLinesEx(levelUpStatsButton, 2.0f, WHITE);
        DrawText("FECHAR STATUS",
            (int)(levelUpStatsButton.x + levelUpStatsButton.width / 2.0f) -
                MeasureText("FECHAR STATUS", 18) / 2,
            (int)levelUpStatsButton.y + 13, 18, WHITE);
    }

    // Avisa que ainda vem mais escolha, senao o player estranha a
    // tela reabrir sozinha depois de confirmar.
    if (GAME.run.pendingLevelUps > 1) {
        const char* queued =
            TextFormat("+%d nivel(is) na fila", GAME.run.pendingLevelUps - 1);
        DrawText(queued,
            (int)GAME.screen.Center.x - MeasureText(queued, 20) / 2,
            610, 20, Fade(SKYBLUE, 0.8f));
    }
}

void drawHud() {
    const int healthBarX = 10;
    const int healthBarY = 10;
    const int healthBarWidth = 220;
    const int healthBarHeight = 28;
    const float healthRatio = player.maxHealthPoints > 0
        ? Clamp((float)player.healthPoints / player.maxHealthPoints, 0.0f, 1.0f)
        : 0.0f;
    const int filledHealthWidth =
        (int)((healthBarWidth - 4) * healthRatio);

    DrawRectangle(healthBarX - 2, healthBarY - 2,
        healthBarWidth + 4, healthBarHeight + 4, Fade(BLACK, 0.7f));
    DrawRectangle(healthBarX, healthBarY,
        healthBarWidth, healthBarHeight, Fade(MAROON, 0.65f));
    if (filledHealthWidth > 0) {
        DrawRectangle(healthBarX + 2, healthBarY + 2,
            filledHealthWidth, healthBarHeight - 4, RED);
        DrawRectangle(healthBarX + 2, healthBarY + 2,
            filledHealthWidth, 5, Fade(WHITE, 0.25f));
    }
    const Rectangle healthBarArea = {
        (float)healthBarX, (float)healthBarY,
        (float)healthBarWidth, (float)healthBarHeight
    };

    const bool healthBarHovered =
        GAME.gameState == PLAYING &&
        CheckCollisionPointRec(GetMousePosition(), healthBarArea);

    // A borda acende no hover, para o quadrinho nao parecer que saiu
    // do nada: da para ver que e a barra respondendo ao mouse.
    DrawRectangleLinesEx(
        healthBarArea,
        healthBarHovered ? 3.0f : 2.0f,
        healthBarHovered ? GOLD : WHITE
    );

    DrawTexturePro(
        uiTextures.skullIcon,
        (Rectangle){ 0.0f, 0.0f, (float)uiTextures.skullIcon.width, (float)uiTextures.skullIcon.height },
        (Rectangle){ (float)GAME.screen.Width -38.0f, 14.0f, 28.0f, 28.0f },
        (Vector2){ 0, 0 },
        0.0f,
        WHITE
    );
    DrawText(TextFormat("%d", GAME.normalEnemiesKilled), GAME.screen.Width - 65, 20, 24, WHITE);

    DrawTexturePro(
        effectsSprites.coin,
        (Rectangle){ 2.0f, 0.0f, 13.0f, 13.0f },
        (Rectangle){ 12.0f, 49.0f, 28.0f, 28.0f },
        (Vector2){ 0, 0 },
        0.0f,
        WHITE
    );
    // Ouro: o total da run e, logo abaixo, o que sobraria se ela
    // acabasse agora. Sem esse segundo numero a rampa nao cria
    // tensao nenhuma - cria a impressao de bug na primeira vez que
    // o player perde metade sem entender por que.
    DrawText(TextFormat("%d", GAME.bankedGold + GAME.runGold),
        48, 53, 22, GOLD);

    const float keepRatio = currentGoldKeepRatio();
    const int wouldKeep =
        GAME.bankedGold + (int)(GAME.runGold * keepRatio);

    // Tres estados, e o do meio e o importante: quando a rampa bate
    // no teto ela PARA de subir, e sem uma palavra explicando isso
    // o player ve o numero travar e acha que e bug. A linha diz de
    // onde vem o resto.
    //
    // A margem no comparativo e porque o passo da rampa nao fecha
    // exato em binario: 0,50 + 0,004*100 pode cair um fio abaixo
    // de 0,90.
    const char* keepText;

    if (keepRatio >= 1.0f)
        keepText = TextFormat("%d garantido", wouldKeep);
    else if (keepRatio >= runGoldBossKeep - 0.0005f)
        keepText = TextFormat("%d se morrer agora (%d%%) - matar o chefe garante o resto",
                              wouldKeep, (int)(keepRatio * 100.0f));
    else
        keepText = TextFormat("%d se morrer agora (%d%%)",
                              wouldKeep, (int)(keepRatio * 100.0f));

    DrawText(keepText, 14, 80, 14,
        keepRatio >= 1.0f ? Fade(GOLD, 0.8f) : Fade(WHITE, 0.55f));

    // ---- QUADRINHO DA BARRA DE VIDA ----
    // Mesmo desenho dos nos da arvore de status: caixa preta, borda
    // branca, saindo de baixo do cursor. A barra mostra a PROPORCAO
    // de vida; o numero exato so da para saber aqui.
    //
    // Desenhado depois do resto do HUD para ficar por cima dele, e
    // so em PLAYING: na pausa ele apareceria por baixo do menu.
    if (healthBarHovered) {
        const Vector2 cursor = GetMousePosition();

        const char* healthTitle = "VIDA";
        const char* healthValue = TextFormat("%d / %d",
            player.healthPoints, player.maxHealthPoints);

        const int titleSize = 16;
        const int valueSize = 22;
        const int padding = 10;
        const int lineGap = 6;

        int boxWidth = MeasureText(healthTitle, titleSize);
        if (MeasureText(healthValue, valueSize) > boxWidth)
            boxWidth = MeasureText(healthValue, valueSize);
        boxWidth += padding * 2;

        const int boxHeight =
            padding * 2 + titleSize + valueSize + lineGap;

        // Sai de baixo do cursor e vira para dentro da tela quando
        // nao cabe - a barra fica no canto, entao sem isto o
        // quadrinho sairia pela borda.
        float boxX = cursor.x + 18.0f;
        float boxY = cursor.y + 18.0f;

        if (boxX + boxWidth > GAME.screen.Width)
            boxX = cursor.x - 18.0f - boxWidth;
        if (boxY + boxHeight > GAME.screen.Height)
            boxY = cursor.y - 18.0f - boxHeight;

        DrawRectangle((int)boxX, (int)boxY, boxWidth, boxHeight,
            Fade(BLACK, 0.9f));
        DrawRectangleLines((int)boxX, (int)boxY, boxWidth, boxHeight,
            WHITE);

        DrawText(healthTitle, (int)boxX + padding,
            (int)boxY + padding, titleSize, Fade(WHITE, 0.6f));
        DrawText(healthValue, (int)boxX + padding,
            (int)boxY + padding + titleSize + lineGap, valueSize, WHITE);
    }

    // ---- NIVEL E BARRA DE XP ----
    // Atravessa a base da tela de ponta a ponta. O nivel fica na
    // ponta esquerda e o quanto falta na direita, com a barra
    // ocupando o vao entre os dois.
    {
        const int xpNeeded = xpToNextLevel(GAME.run.level);
        const float xpProgress = xpNeeded > 0
            ? Clamp((float)GAME.run.xp / (float)xpNeeded, 0.0f, 1.0f)
            : 0.0f;

        const char* levelLabel = TextFormat("NV %d", GAME.run.level);
        const char* xpLabel = TextFormat("%d/%d", GAME.run.xp, xpNeeded);
        const int xpLabelSize = 16;

        const float xpBarHeight = 8.0f;
        const float xpBarMargin = 16.0f;   // respiro das bordas da tela
        const float xpBarBottom = 14.0f;   // altura da barra acima da borda

        // O vao da barra comeca depois do texto da esquerda e
        // termina antes do da direita, entao nenhum dos dois e
        // coberto por mais largo que o numero fique.
        const float xpBarLeft = xpBarMargin +
            MeasureText(levelLabel, xpLabelSize) + 12.0f;
        const float xpBarRight = GAME.screen.Width - xpBarMargin -
            MeasureText(xpLabel, xpLabelSize) - 12.0f;

        const Rectangle xpBar = {
            xpBarLeft,
            GAME.screen.Height - xpBarBottom - xpBarHeight,
            xpBarRight - xpBarLeft,
            xpBarHeight
        };

        const int xpTextY = (int)(xpBar.y + xpBar.height / 2.0f) - xpLabelSize / 2;

        DrawText(levelLabel, (int)xpBarMargin, xpTextY, xpLabelSize, SKYBLUE);
        DrawText(xpLabel,
            GAME.screen.Width - (int)xpBarMargin - MeasureText(xpLabel, xpLabelSize),
            xpTextY, xpLabelSize, Fade(WHITE, 0.7f));

        DrawRectangleRec(xpBar, Fade(BLACK, 0.55f));
        DrawRectangle((int)xpBar.x, (int)xpBar.y,
            (int)(xpBar.width * xpProgress), (int)xpBar.height, SKYBLUE);
        DrawRectangleLinesEx(xpBar, 1.0f, Fade(WHITE, 0.35f));
    }

    if (GAME.debugModeON) {
        if (GAME.gameState == PLAYING)
            DrawLineV(Vector2Add(GAME.screen.Center, player.projectileOffset),
                      GetMousePosition(), RED);
        // A seed vai no canto INFERIOR direito. Em cima ela caia
        // por cima do ouro e da contagem de mortes, que ja moram
        // no canto superior direito.
        //
        // Alinhada pela largura MEDIDA e nao por um recuo fixo: a
        // seed e %u e pode chegar a dez digitos, e com recuo fixo
        // a maior delas sairia pela borda da tela.
        //
        // Um TextFormat so, guardado e usado em seguida - isso
        // cabe nos quatro buffers rotativos sem risco nenhum.
        const char* seedText = TextFormat("seed: %u", GAME.seed);
        DrawText(seedText,
                 GAME.screen.Width - MeasureText(seedText, 20) - 10,
                 GAME.screen.Height - 60, 20, WHITE);
    }
}

void drawPauseAndSettings(XpOrbMode xpOrbMode) {
    DrawRectangle(0, 0, GAME.screen.Width, GAME.screen.Height, Fade(BLACK, 0.6f));

    if (GAME.gameState == PAUSED) {
        DrawRectangleRec(pauseWindow, DARKGRAY);
        DrawRectangleLinesEx(pauseWindow, 3.0f, WHITE);
        DrawText("PAUSADO", 555, 185, 36, WHITE);

        // Quadro de status ao LADO da janela da pausa, nao dentro:
        // os botoes continuam exatamente onde o player ja sabe que
        // eles estao.
        drawRunStatsPanel(pauseStatsPanel);

        const Rectangle pauseButtons[] = {
            resumeButton, restartButton, menuButton, settingsButton
        };
        const char* pauseLabels[] = {
            "VOLTAR AO JOGO", "REINICIAR", "VOLTAR AO MENU", "CONFIGURACOES"
        };
        const Vector2 mousePosition = GetMousePosition();

        for (int i = 0; i < 4; i++) {
            bool hovered = CheckCollisionPointRec(mousePosition, pauseButtons[i]);
            DrawRectangleRec(pauseButtons[i], hovered ? BLUE : DARKBLUE);
            DrawRectangleLinesEx(pauseButtons[i], 2.0f, WHITE);
            DrawText(pauseLabels[i],
                (int)(pauseButtons[i].x + pauseButtons[i].width / 2.0f) -
                    MeasureText(pauseLabels[i], 20) / 2,
                (int)pauseButtons[i].y + 17, 20, WHITE);
        }
    } else {
        DrawRectangleRec(pauseWindow, DARKGRAY);
        DrawRectangleLinesEx(pauseWindow, 3.0f, WHITE);
        DrawText("CONFIGURACOES", 500, 205, 32, WHITE);
        DrawText("VOLUME DA MUSICA", 515, 275, 22, WHITE);
        const char* volumeText = TextFormat("%d%%", UI.musicVolume);
        DrawText(volumeText,
            (int)(musicSlider.x + musicSlider.width / 2.0f) -
                MeasureText(volumeText, 22) / 2,
            365, 22, WHITE);

        DrawRectangleRec(musicSlider, LIGHTGRAY);
        float sliderProgress = UI.musicVolume / 100.0f;
        float sliderPosition = musicSlider.x + musicSlider.width * sliderProgress;
        DrawCircle((int)sliderPosition, (int)(musicSlider.y + musicSlider.height / 2.0f),
            14, GOLD);
        DrawCircleLines((int)sliderPosition, (int)(musicSlider.y + musicSlider.height / 2.0f),
            14, WHITE);
        // ---- caixa de tela cheia ----
        const Vector2 settingsCursor = GetMousePosition();
        bool fullscreenHovered =
            CheckCollisionPointRec(settingsCursor, fullscreenHitArea);

        DrawRectangleRec(fullscreenBox, fullscreenHovered ? GRAY : DARKGRAY);
        DrawRectangleLinesEx(fullscreenBox, 2.0f, WHITE);

        // o "tique" e um V desenhado com duas linhas
        if (UI.fullscreenEnabled) {
            DrawLineEx(
                (Vector2){ fullscreenBox.x + 5.0f, fullscreenBox.y + 13.0f },
                (Vector2){ fullscreenBox.x + 11.0f, fullscreenBox.y + 19.0f },
                3.0f, GREEN);
            DrawLineEx(
                (Vector2){ fullscreenBox.x + 11.0f, fullscreenBox.y + 19.0f },
                (Vector2){ fullscreenBox.x + 21.0f, fullscreenBox.y + 7.0f },
                3.0f, GREEN);
        }

        DrawText("TELA CHEIA",
            (int)fullscreenBox.x + 40, (int)fullscreenBox.y + 4, 22, WHITE);

        // ---- caixa de orbes de xp ----
        bool xpOrbModeHovered =
            CheckCollisionPointRec(settingsCursor, xpOrbModeHitArea);

        DrawRectangleRec(xpOrbModeBox, xpOrbModeHovered ? GRAY : DARKGRAY);
        DrawRectangleLinesEx(xpOrbModeBox, 2.0f, WHITE);

        if (xpOrbMode == XP_ORBS_MANY) {
            DrawLineEx(
                (Vector2){ xpOrbModeBox.x + 5.0f, xpOrbModeBox.y + 13.0f },
                (Vector2){ xpOrbModeBox.x + 11.0f, xpOrbModeBox.y + 19.0f },
                3.0f, GREEN);
            DrawLineEx(
                (Vector2){ xpOrbModeBox.x + 11.0f, xpOrbModeBox.y + 19.0f },
                (Vector2){ xpOrbModeBox.x + 21.0f, xpOrbModeBox.y + 7.0f },
                3.0f, GREEN);
        }

        DrawText("ORBES DE XP DIVIDIDOS",
            (int)xpOrbModeBox.x + 40, (int)xpOrbModeBox.y + 4, 22, WHITE);
        DrawText("desmarque se o fps cair com muito inimigo",
            (int)xpOrbModeBox.x, (int)xpOrbModeBox.y + 32, 14, Fade(WHITE, 0.55f));

        const Vector2 mousePosition = GetMousePosition();
        bool hovered = CheckCollisionPointRec(mousePosition, settingsBackButton);
        DrawRectangleRec(settingsBackButton, hovered ? BLUE : DARKBLUE);
        DrawRectangleLinesEx(settingsBackButton, 2.0f, WHITE);
        DrawText("VOLTAR", 600, 517, 20, WHITE);
        DrawText(
            UI.settingsReturnState == MENU ? "ESC: voltar para o menu"
                                        : "ESC: voltar para a pausa",
            520, 590, 18, LIGHTGRAY);
    }
}

void handleInstructionsInput() {
    if (IsMouseButtonPressed(MOUSE_BUTTON_LEFT) &&
        CheckCollisionPointRec(GetMousePosition(), instructionsBackButton)) {
        GAME.gameState = MENU;
    }

    // Troca de pagina pelo mouse ou pelas setas do teclado. O modulo
    // com + instructionPageCount cobre o lado negativo: em C, -1 % 3
    // da -1, e a pagina viraria indice invalido.
    int pageStep = 0;

    if (IsMouseButtonPressed(MOUSE_BUTTON_LEFT)) {
        if (CheckCollisionPointRec(GetMousePosition(), instructionsPrevButton))
            pageStep = -1;
        else if (CheckCollisionPointRec(GetMousePosition(), instructionsNextButton))
            pageStep = 1;
    }

    if (IsKeyPressed(KEY_LEFT) || IsKeyPressed(KEY_A)) pageStep = -1;
    if (IsKeyPressed(KEY_RIGHT) || IsKeyPressed(KEY_D)) pageStep = 1;

    if (pageStep != 0) {
        UI.instructionPage =
            (UI.instructionPage + pageStep + instructionPageCount) % instructionPageCount;
    }
}

bool handleMenuInput() {
    // O pedido de sair volta como valor em vez de mexer num global: ver o
    // header.
    bool quitRequested = false;

    if (IsMouseButtonPressed(MOUSE_BUTTON_LEFT) &&
         CheckCollisionPointRec(GetMousePosition(), startButton)) {
        // JOGAR nao comeca a run: abre a escolha de dificuldade, e e
        // ela que chama o startGame.
        GAME.gameState = DIFFICULTY;
    }

    if (IsMouseButtonPressed(MOUSE_BUTTON_LEFT) &&
        CheckCollisionPointRec(GetMousePosition(), statusTreeButton)) {
        GAME.gameState = STATUS_TREE;
    }

    if (IsMouseButtonPressed(MOUSE_BUTTON_LEFT) &&
        CheckCollisionPointRec(GetMousePosition(), instructionsButton)) {
        UI.instructionPage = 0;   // sempre abre na primeira pagina
        GAME.gameState = INSTRUCTIONS;
    }

    if (IsMouseButtonPressed(MOUSE_BUTTON_LEFT) &&
        CheckCollisionPointRec(GetMousePosition(), menuSettingsButton)) {
        UI.settingsReturnState = MENU;
        GAME.gameState = SETTINGS;
    }

    // Nao fecha a janela aqui no meio do frame: levanta a bandeira e
    // deixa o loop terminar, para a limpeza no fim da main (UnloadTexture,
    // saveGame, audioShutdown) rodar como deve.
    if (IsMouseButtonPressed(MOUSE_BUTTON_LEFT) &&
        CheckCollisionPointRec(GetMousePosition(), quitButton)) {
        quitRequested = true;
    }

    // CTRL+F10 apaga o save. So no menu principal: no meio de uma run
    // isso tiraria os upgrades que a partida esta usando. O CTRL junto
    // evita perder tudo num F10 sem querer.
    // F10 e nao F12: a raylib usa F12 para tirar screenshot por conta
    // propria, e nao da para desligar isso sem recompilar a biblioteca.
    // Quem fosse apagar o save enchia a pasta do jogo de png.
    if (IsKeyPressed(KEY_F10) &&
        (IsKeyDown(KEY_LEFT_CONTROL) || IsKeyDown(KEY_RIGHT_CONTROL))) {
        resetSaveState();
    }

    return quitRequested;
}

void handleDifficultyInput(XpOrbMode& xpOrbMode) {
    const Vector2 difficultyCursor = GetMousePosition();

    if (IsMouseButtonPressed(MOUSE_BUTTON_LEFT) &&
        CheckCollisionPointRec(difficultyCursor, difficultyBackButton)) {
        GAME.gameState = MENU;
    } else if (IsMouseButtonPressed(MOUSE_BUTTON_LEFT)) {
        for (int i = 0; i < DIFFICULTY_COUNT; i++) {
            if (!CheckCollisionPointRec(difficultyCursor, difficultyCard(i)))
                continue;

            GAME.difficulty = (Difficulty)i;

            // Gravada agora para vir ja marcada na proxima vez que
            // abrir o jogo.
            saveSettings(UI.musicVolume, UI.fullscreenEnabled, xpOrbMode);
            startGame();
            break;
        }
    }
}

void handlePauseAndSettingsInput(GameState frameState, XpOrbMode& xpOrbMode) {
    if (frameState == PAUSED &&
        IsMouseButtonPressed(MOUSE_BUTTON_LEFT)) {
        Vector2 mousePosition = GetMousePosition();

        if (CheckCollisionPointRec(mousePosition, resumeButton)) {
            GAME.gameState = PLAYING;
        } else if (CheckCollisionPointRec(mousePosition, restartButton)) {
            // Reiniciar abandona a run: fecha a conta pela rampa, igual
            // a morrer. Se valesse menos, bastava andar ate um zumbi para
            // converter um no outro.
            cashOutRun();
            startGame();
        } else if (CheckCollisionPointRec(mousePosition, menuButton)) {
            audioPlayMenuMusic();
            GAME.gameState = MENU;
            cashOutRun();   // idem: sair para o menu encerra a run
        } else if (CheckCollisionPointRec(mousePosition, settingsButton)) {
            UI.settingsReturnState = PAUSED;
            GAME.gameState = SETTINGS;
        }
    }

    if (frameState == SETTINGS &&
        IsMouseButtonPressed(MOUSE_BUTTON_LEFT) &&
        CheckCollisionPointRec(GetMousePosition(), settingsBackButton)) {
        saveSettings(UI.musicVolume, UI.fullscreenEnabled, xpOrbMode);
        GAME.gameState = UI.settingsReturnState;
    }

    // ---- CAIXA DE TELA CHEIA ----
    // O SetWindowSize antes do toggle e o que deixa o resultado igual em
    // qualquer maquina: sem ele o raylib tenta levar o monitor para um modo
    // de 1280x720, e o que sai disso depende da placa. Com o tamanho do
    // monitor setado antes, o GetScreenWidth() devolve a resolucao real e
    // o letterbox se ajusta sozinho.
    if (frameState == SETTINGS &&
        IsMouseButtonPressed(MOUSE_BUTTON_LEFT) &&
        CheckCollisionPointRec(GetMousePosition(), fullscreenHitArea)) {
        UI.fullscreenEnabled = !UI.fullscreenEnabled;

        if (UI.fullscreenEnabled && !IsWindowFullscreen()) {
            const int monitor = GetCurrentMonitor();
            SetWindowSize(GetMonitorWidth(monitor), GetMonitorHeight(monitor));
            ToggleFullscreen();
        } else if (!UI.fullscreenEnabled && IsWindowFullscreen()) {
            ToggleFullscreen();
            SetWindowSize(GAME.screen.Width, GAME.screen.Height);
        }

        // grava na hora: se o jogo fechar pelo X, a escolha nao se perde
        saveSettings(UI.musicVolume, UI.fullscreenEnabled, xpOrbMode);
    }

    // ---- CAIXA DE ORBES DE XP ----
    // Muda so como o xp CAI; o total sorteado e o mesmo nos dois modos,
    // entao trocar no meio da run nao altera o balanceamento.
    if (frameState == SETTINGS &&
        IsMouseButtonPressed(MOUSE_BUTTON_LEFT) &&
        CheckCollisionPointRec(GetMousePosition(), xpOrbModeHitArea)) {
        xpOrbMode = (xpOrbMode == XP_ORBS_MANY) ? XP_ORBS_SINGLE : XP_ORBS_MANY;
        saveSettings(UI.musicVolume, UI.fullscreenEnabled, xpOrbMode);
    }

    if (frameState == SETTINGS &&
        IsMouseButtonDown(MOUSE_BUTTON_LEFT) &&
        CheckCollisionPointRec(GetMousePosition(), musicSliderHitArea)) {
        float sliderPosition = Clamp(
            (GetMousePosition().x - musicSlider.x) / musicSlider.width,
            0.0f,
            1.0f
        );
        UI.musicVolume = (int)(roundf(sliderPosition * 20.0f) * 5.0f);
        audioSetMusicVolume(UI.musicVolume);
    }
}


// ---- O CLIQUE DAS TRES TELAS DE FIM DE RUN ----
// Ver o userInterface.h: por que esta funcao nao recebe o frameState, e por
// que o CONTINUAR nao mexe em ouro.
void handleEndOfRunInput() {
    if (GAME.gameState == GAME_OVER) {
        GAME.worldTimeScale = 0.0f;        // mundo parado por baixo do menu
        UI.gameOverFadeTimer += GetFrameTime();

        if (IsMouseButtonPressed(MOUSE_BUTTON_LEFT) &&
            CheckCollisionPointRec(GetMousePosition(), gameOverMenuButton)) {
            audioPlayMenuMusic();
            GAME.worldTimeScale = 1.0f;
            GAME.gameState = MENU;
        }
    }

    if (GAME.gameState == BOSS_DEFEATED) {
        GAME.worldTimeScale = 0.0f;   // mundo parado por baixo da tela

        if (IsMouseButtonPressed(MOUSE_BUTTON_LEFT)) {
            const Vector2 bossClick = GetMousePosition();

            if (CheckCollisionPointRec(bossClick, bossContinueButton)) {
                GAME.worldTimeScale = 1.0f;
                GAME.gameState = PLAYING;
            } else if (CheckCollisionPointRec(bossClick, bossMenuButton)) {
                audioPlayMenuMusic();
                GAME.worldTimeScale = 1.0f;
                GAME.gameState = MENU;
                cashOutRun();
            }
        }
    }

    if (GAME.gameState == VICTORY) {
        GAME.worldTimeScale = 0.0f;   // mundo parado por baixo da tela

        if (IsMouseButtonPressed(MOUSE_BUTTON_LEFT)) {
            const Vector2 victoryClick = GetMousePosition();

            if (CheckCollisionPointRec(victoryClick, victoryContinueButton)) {
                // Segue a mesma run. O victoryLaps ligado e o que impede a
                // tela de abrir de novo no proximo frame, e tambem e o que
                // liga a escalada de depois da vitoria.
                GAME.victoryLaps++;
                GAME.victoryElapsed = 0.0f;
                GAME.worldTimeScale = 1.0f;
                GAME.gameState = PLAYING;
            } else if (CheckCollisionPointRec(victoryClick, victoryMenuButton)) {
                audioPlayMenuMusic();
                GAME.worldTimeScale = 1.0f;
                GAME.gameState = MENU;
                cashOutRun();
            }
        }
    }
}


// ---- AS TECLAS DE TELA: M E ESC ----
// Ver o userInterface.h: por que o LEVEL_UP nao esta na cadeia do ESC, e por
// que esta funcao le o estado atual em vez de um instantaneo.
void handleScreenKeys(XpOrbMode xpOrbMode) {
    // As chaves nao mudam o comportamento: o else sempre casou com o if de
    // dentro. Elas estao aqui porque sem elas da para ler como se casasse
    // com o IsKeyPressed, e e esse o aviso do compilador.
    if (IsKeyPressed(KEY_M)) {
        if (GAME.gameState == GameState::PLAYING)
            GAME.gameState = GameState::MAP;
        else if (GAME.gameState == MAP)
            GAME.gameState = GameState::PLAYING;
    }
    if (IsKeyPressed(KEY_ESCAPE)) {
        if (GAME.gameState == STATUS_TREE)
            GAME.gameState = MENU;
        else if (GAME.gameState == INSTRUCTIONS)
            GAME.gameState = MENU;
        else if (GAME.gameState == DIFFICULTY)
            GAME.gameState = MENU;
        else if (GAME.gameState == MAP)
            GAME.gameState = PLAYING;   // ESC fecha o mapa, como o M
        else if (GAME.gameState == PLAYING)
            GAME.gameState = PAUSED;
        else if (GAME.gameState == PAUSED)
            GAME.gameState = PLAYING;
        else if (GAME.gameState == SETTINGS) {
            saveSettings(UI.musicVolume, UI.fullscreenEnabled, xpOrbMode);
            GAME.gameState = UI.settingsReturnState;
        }
        // LEVEL_UP nao aparece nesta cadeia de proposito: com a tela de
        // melhoria aberta o ESC nao faz nada, e o player e obrigado a
        // escolher antes de poder pausar de novo.
    }
}


// ---- O ENCAIXE DA JANELA ----
// Ver o userInterface.h: as duas sao chamadas no topo e no fim do frame, e o
// par existe para os dois lados concordarem.
ViewportFit fitViewportToWindow() {
    ViewportFit fit;

    // Fator que leva os 1280x720 do jogo ao tamanho atual da janela. O
    // fminf mantem a proporcao: o que sobra vira barra preta, em vez de
    // esticar a imagem ou revelar mundo que nao deveria aparecer.
    fit.scale = fminf(
        (float)GetScreenWidth()  / (float)GAME.screen.Width,
        (float)GetScreenHeight() / (float)GAME.screen.Height);
    fit.offsetX =
        (GetScreenWidth()  - GAME.screen.Width  * fit.scale) * 0.5f;
    fit.offsetY =
        (GetScreenHeight() - GAME.screen.Height * fit.scale) * 0.5f;

    // Desfaz essa escala no mouse. E o que faz o GetMousePosition() do
    // resto do frame continuar devolvendo coordenada de 1280x720, e por
    // isso nenhum dos botoes precisou ser mexido.
    // "Logo abaixo" era verdade quando isto morava no main(); hoje o
    // primeiro GetMousePosition() do frame acontece no primeiro tratador de
    // clique que o main() chama, e esta funcao tem que vir antes dele.
    SetMouseOffset((int)-fit.offsetX, (int)-fit.offsetY);
    SetMouseScale(1.0f / fit.scale, 1.0f / fit.scale);

    return fit;
}

void drawGameTexture(RenderTexture2D target, ViewportFit fit) {
    DrawTexturePro(
        target.texture,
        // Altura NEGATIVA de proposito: render texture vem espelhada no
        // eixo Y pelo OpenGL. Sem o sinal, o jogo aparece de cabeca para baixo.
        (Rectangle){
            0.0f,
            0.0f,
            (float)target.texture.width,
            -(float)target.texture.height
        },
        (Rectangle){
            fit.offsetX,
            fit.offsetY,
            GAME.screen.Width * fit.scale,
            GAME.screen.Height * fit.scale
        },
        (Vector2){ 0.0f, 0.0f },
        0.0f,
        WHITE
    );
}
