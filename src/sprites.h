// ---------------------------------------------------------------------------
// SPRITES: INSTANCIAS E ACESSO
// ---------------------------------------------------------------------------
// As folhas de animacao carregadas, mais as funcoes que escolhem qual folha e
// qual quadro usar.
//
// O detalhe que mais custou aqui: cada animacao tem o seu PROPRIO tamanho de
// quadro e a sua propria ancora (ver SpriteFrame em gameTypes.h). Desenhar
// qualquer folha com um tamanho fixo faz o boneco saltar de lugar na troca de
// animacao. Quem for mexer no desenho de inimigo le o comentario do SpriteFrame
// antes.

#ifndef SPRITES_H
#define SPRITES_H

#include "gameTypes.h"


// Texturas que so a interface usa: fundos e os icones da arvore.
struct UiTextures {
    Texture2D background;           // chao do mundo, repetido em mosaico
    Texture2D menuBackground;
    Texture2D skillTreeBackground;
    Texture2D defenseStatsIcon;
    Texture2D skullIcon;
    Texture2D attackStatsIcon;
    Texture2D speedStatsIcon;
    Texture2D luckStatsIcon;
};

// ---- o que este modulo oferece ----
extern UiTextures uiTextures;

// Carrega TODAS as texturas do jogo. Chamar uma vez, depois do InitWindow.
void loadGameSprites();

// O par do loadGameSprites(): devolve ao driver tudo o que ele carregou, na
// saida do jogo. Os dois tem que andar juntos - textura nova no load sem a
// linha correspondente aqui vaza, e nao da erro nenhum, porque o sistema
// operacional recolhe tudo quando o processo morre de todo jeito. So aparece
// se alguem um dia reiniciar o jogo sem fechar o processo.
//
// NAO descarrega a render texture dos 1280x720: aquela e criada no main(), e
// morre la, no UnloadRenderTexture().
void unloadGameSprites();

extern PlayerSprites kitsuneSprites;
extern PlayerSprites gangsterSprites;
extern PlayerSprites soldierSprites;
extern EnemySprites zombieSprites;
extern EnemySprites wolfSprites;
extern EnemySprites skeletonSprites;
extern EnemySprites minotaur1Sprites;
extern EnemySprites minotaur2Sprites;
extern EnemySprites minotaur3Sprites;
extern EffectsSprites effectsSprites;
extern PropSprites propSprites;
PlayerSprites& getPlayerSprites();
Texture2D getPlayerTexture();
Texture2D loadSprite(const char* path, Color backgroundColor);
int getPlayerFrameCount();
void setPlayerAnimation(PlayerAnimation animation);
EnemySprites& getEnemySprites(EnemyType type);

#endif   // SPRITES_H
