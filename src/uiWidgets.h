// ---------------------------------------------------------------------------
// PECAS DE INTERFACE DESENHADAS POR CODIGO
// ---------------------------------------------------------------------------
// Os icones da arvore de habilidades, desenhados com formas em vez de imagem
// para nao depender de arquivo. drawStatusNode() e companhia desenham o no da
// arvore nos tres estados: comprado, disponivel e trancado.

#ifndef UI_WIDGETS_H
#define UI_WIDGETS_H

#include "raylib.h"


// ---- o que este modulo oferece ----
void drawShieldIcon(Vector2 center, Color color);
void drawSwordIcon(Vector2 center, Color color);
void drawWingIcon(Vector2 center, Color color);
void drawCoinIcon(Vector2 center, Color color);
void drawStatusNode(Vector2 center, float radius, bool purchased, bool available, int cost, int icon);
void drawDefenseStatusNode(Vector2 center, float radius, bool purchased, bool available, int cost, Texture2D defenseIcon);
void drawImageStatusNode(Vector2 center, float radius, bool purchased, bool available, int cost, Texture2D icon);

#endif   // UI_WIDGETS_H
