// Implementacao de uiWidgets.h - ver a documentacao dele.

#include "uiWidgets.h"

#include <cmath>


using namespace std;

// A tabela de melhorias, a curva de nivel e as funcoes de xp sairam daqui
// para runProgression.cpp.

void drawShieldIcon(Vector2 center, Color color) {
    DrawPoly(center, 6, 13.0f, 0.0f, color);
    DrawLineEx({center.x - 7.0f, center.y - 2.0f},
        {center.x + 7.0f, center.y - 2.0f}, 2.0f, DARKGRAY);
}

void drawSwordIcon(Vector2 center, Color color) {
    DrawLineEx({center.x - 10.0f, center.y + 10.0f},
        {center.x + 9.0f, center.y - 9.0f}, 4.0f, color);
    DrawLineEx({center.x - 7.0f, center.y + 1.0f},
        {center.x + 1.0f, center.y + 9.0f}, 3.0f, color);
    DrawLineEx({center.x - 11.0f, center.y + 11.0f},
        {center.x - 5.0f, center.y + 5.0f}, 3.0f, color);
}

void drawWingIcon(Vector2 center, Color color) {
    DrawLineEx(center, {center.x - 14.0f, center.y - 8.0f}, 3.0f, color);
    DrawLineEx(center, {center.x - 14.0f, center.y + 2.0f}, 3.0f, color);
    DrawLineEx(center, {center.x - 9.0f, center.y + 10.0f}, 3.0f, color);
    DrawLineEx(center, {center.x + 14.0f, center.y - 8.0f}, 3.0f, color);
    DrawLineEx(center, {center.x + 14.0f, center.y + 2.0f}, 3.0f, color);
    DrawLineEx(center, {center.x + 9.0f, center.y + 10.0f}, 3.0f, color);
}

void drawCoinIcon(Vector2 center, Color color) {
    DrawCircleLines((int)center.x, (int)center.y, 11.0f, color);
    DrawCircleLines((int)center.x, (int)center.y, 7.0f, color);
    DrawLineEx({center.x, center.y - 8.0f}, {center.x, center.y + 8.0f}, 2.0f, color);
}

void drawStatusNode(Vector2 center, float radius, bool purchased, bool available, int cost, int icon) {
    // comprado = verde cheio; da pra comprar = cinza claro; travado = preto
    Color nodeColor = purchased ? DARKGREEN : (available ? GRAY : BLACK);
    Color ringColor = purchased ? GREEN : WHITE;
    Color iconColor = purchased || available ? WHITE : GRAY;

    DrawCircleV(center, radius, nodeColor);
    DrawCircleLines((int)center.x, (int)center.y, radius, ringColor);

    if (purchased)   // anel um pouco mais grosso para destacar o que ja e seu
        DrawCircleLines((int)center.x, (int)center.y, radius - 1.0f, ringColor);

    if (icon == 0)
        drawSwordIcon(center, iconColor);
    else if (icon == 1)
        drawShieldIcon(center, iconColor);
    else if (icon == 2)
        drawWingIcon(center, iconColor);
    else if (icon == 3)
        drawCoinIcon(center, iconColor);

    if (!purchased)
        DrawText(TextFormat("%d", cost), (int)center.x - 5, (int)center.y + radius + 3, 12, WHITE);
}

void drawDefenseStatusNode(Vector2 center, float radius, bool purchased, bool available, int cost, Texture2D defenseIcon) {
    drawStatusNode(center, radius, purchased, available, cost, -1);

    float iconSize = radius * 1.55f;
    DrawTexturePro(
        defenseIcon,
        (Rectangle){ 0, 0, (float)defenseIcon.width, (float)defenseIcon.height },
        (Rectangle){ center.x - iconSize / 2.0f, center.y - iconSize / 2.0f, iconSize, iconSize },
        (Vector2){ 0, 0 },
        0.0f,
        purchased || available ? WHITE : GRAY
    );
}

void drawImageStatusNode(Vector2 center, float radius, bool purchased, bool available, int cost, Texture2D icon) {
    drawStatusNode(center, radius, purchased, available, cost, -1);

    float iconSize = radius * 1.55f;

    DrawTexturePro(
        icon,
        (Rectangle){ 0, 0, (float)icon.width, (float)icon.height },
        (Rectangle){ center.x - iconSize / 2.0f, center.y - iconSize / 2.0f, iconSize, iconSize },
        (Vector2){ 0, 0 },
        0.0f,
        purchased || available ? WHITE : GRAY
    );
}
