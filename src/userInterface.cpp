// Implementacao de userInterface.h - ver a documentacao dele.

#include "userInterface.h"
#include "gameState.h"
#include "uiState.h"
#include "uiLayout.h"
#include "uiWidgets.h"
#include "sprites.h"
#include "worldCollision.h"
#include "runProgression.h"
#include "instructionsContent.h"
#include "tuning.h"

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
