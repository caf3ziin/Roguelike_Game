// Implementacao de userInterface.h - ver a documentacao dele.

#include "userInterface.h"
#include "gameState.h"
#include "uiState.h"
#include "uiLayout.h"
#include "uiWidgets.h"
#include "sprites.h"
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
