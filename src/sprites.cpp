// Implementacao de sprites.h - ver a documentacao dele.

#include "sprites.h"
#include "gameState.h"
#include "worldGeneration.h"   // setPropSprites

using namespace std;

PlayerSprites kitsuneSprites;
PlayerSprites gangsterSprites;
PlayerSprites soldierSprites;

EnemySprites zombieSprites;
EnemySprites wolfSprites;
EnemySprites skeletonSprites;

EnemySprites minotaur1Sprites;
EnemySprites minotaur2Sprites;
EnemySprites minotaur3Sprites;

EffectsSprites effectsSprites;


// Sem o 'static' que ela tinha no main.cpp: ali era usada em um arquivo so, e
// agora o carregamento mora aqui enquanto o desenho do cenario mora no main.
PropSprites propSprites;

PlayerSprites& getPlayerSprites() {
    switch (player.skin) {
        case GANGSTER:
            return gangsterSprites;

        case SOLDIER:
            return soldierSprites;

        case KITSUNE:
        default:
            return kitsuneSprites;
    }
}

Texture2D getPlayerTexture() {
    PlayerSprites& sprites = getPlayerSprites();

    switch (player.animation) {
        case PLAYER_IDLE:
            return sprites.idle;

        case PLAYER_ATTACK:
            return sprites.attack;

        case PLAYER_DEAD:
            return sprites.dead;

        case PLAYER_RUN:
        default:
            return sprites.run;
    }
}

Texture2D loadSprite(const char* path, Color backgroundColor) {
    Image image = LoadImage(path);
    ImageColorReplace(&image, backgroundColor, BLANK);

    Texture2D texture = LoadTextureFromImage(image);
    UnloadImage(image);

    return texture;
}

int getPlayerFrameCount() {
    switch (player.skin) {
        case KITSUNE:
            switch (player.animation) {
                case PLAYER_DEAD: return 10;
                case PLAYER_IDLE: case PLAYER_ATTACK: case PLAYER_RUN: return 8;
            }

        case GANGSTER:
            switch (player.animation) {
                case PLAYER_RUN: return 10;
                case PLAYER_IDLE: return 6;
                case PLAYER_ATTACK: return 4;
                case PLAYER_DEAD: return 5;
            }

        case SOLDIER:
            switch (player.animation) {
                case PLAYER_RUN:
                case PLAYER_IDLE:
                    return 8;

                case PLAYER_ATTACK:
                case PLAYER_DEAD:
                    return 4;
            }
    }

    return 1;
}

void setPlayerAnimation(PlayerAnimation animation) {
    if (player.animation != animation) {
        player.animation = animation;
        player.currentFrame = 0;
        player.frameTimer = 0.0f;
    }
}

EnemySprites& getEnemySprites(EnemyType type) {
    switch (type) {
        case WOLF:
            return wolfSprites;

        case SKELETON:
            return skeletonSprites;

        case MINOTAUR_1:
            return minotaur1Sprites;

        case MINOTAUR_2:
            return minotaur2Sprites;

        case MINOTAUR_3:
            return minotaur3Sprites;

        case ZOMBIE:
        default:
            return zombieSprites;
    }
}


// As oito texturas de interface. Eram variaveis locais do main(); viraram
// campos daqui para que TODO carregamento de textura do jogo fique num
// arquivo so, em vez de metade aqui e metade no meio do main().
UiTextures uiTextures;

// Carrega tudo de uma vez, na abertura do jogo. Chamada uma unica vez pelo
// main(), depois do InitWindow - LoadTexture precisa da janela aberta, e
// chamar isto antes devolve textura invalida sem dar erro.
void loadGameSprites() {
    kitsuneSprites.idle =
        loadSprite("resources/sprites/player/kitsune/Idle.png", WHITE);
    kitsuneSprites.run =
        loadSprite("resources/sprites/player/kitsune/Run.png", WHITE);
    kitsuneSprites.attack =
        loadSprite("resources/sprites/player/kitsune/Attack.png", WHITE);
    kitsuneSprites.dead =
        loadSprite("resources/sprites/player/kitsune/Dead.png", WHITE);

    gangsterSprites.idle =
        loadSprite("resources/sprites/player/gangster/Idle.png", BLACK);
    gangsterSprites.run =
        loadSprite("resources/sprites/player/gangster/Run.png", BLACK);
    gangsterSprites.attack =
        loadSprite("resources/sprites/player/gangster/Attack.png", BLACK);
    gangsterSprites.dead =
        loadSprite("resources/sprites/player/gangster/Dead.png", BLACK);

    soldierSprites.idle =
        loadSprite("resources/sprites/player/soldier/Idle.png", BLACK);
    soldierSprites.run =
        loadSprite("resources/sprites/player/soldier/Run.png", BLACK);
    soldierSprites.attack =
        loadSprite("resources/sprites/player/soldier/Attack.png", BLACK);
    soldierSprites.dead =
        loadSprite("resources/sprites/player/soldier/Dead.png", BLACK);

    zombieSprites.walk =
        loadSprite("resources/sprites/enemy/zombie/Walk.png", WHITE);
    zombieSprites.idle =
        loadSprite("resources/sprites/enemy/zombie/Idle.png", WHITE);

    zombieSprites.attack =
        loadSprite("resources/sprites/enemy/zombie/Attack.png", WHITE);
    zombieSprites.dead =
        loadSprite("resources/sprites/enemy/zombie/Dead.png", WHITE);
    zombieSprites.walkFrames = 10;
    zombieSprites.idleFrames = zombieSprites.idle.width / 128;
    zombieSprites.attackFrames = 4;
    zombieSprites.deadFrames = 5;

    // ---- LOBO ----
    // LoadTexture direto (e nao loadSprite): as planilhas do lobo ja vem com
    // fundo transparente. Passar por ImageColorReplace(WHITE, BLANK) abriria
    // buracos nos DENTES, que sao quase brancos.
    wolfSprites.idle   = LoadTexture("resources/sprites/enemy/wolf/Idle.png");
    wolfSprites.walk   = LoadTexture("resources/sprites/enemy/wolf/Run.png");
    wolfSprites.attack = LoadTexture("resources/sprites/enemy/wolf/Attack.png");
    wolfSprites.dead   = wolfSprites.idle;   // sem Dead.png ainda: sai em fade

    wolfSprites.idleFrames = 8;
    wolfSprites.walkFrames = 8;
    wolfSprites.attackFrames = 10;
    wolfSprites.deadFrames = 1;

    // ---- ESQUELETO ----
    // LoadTexture direto pelo mesmo motivo do lobo: as planilhas ja vem com
    // alfa, e os OSSOS sao quase brancos - passar por ImageColorReplace seria
    // pedir para abrir buraco no esqueleto inteiro.
    //
    // O nome do arquivo carrega o tamanho do quadro, e e de proposito: cada
    // animacao tem um quadro diferente, entao o numero fica a vista de quem
    // for trocar o sprite depois.
    skeletonSprites.idle =
        LoadTexture("resources/sprites/enemy/skeleton/Skeleton_Idle_24x32.png");
    skeletonSprites.walk =
        LoadTexture("resources/sprites/enemy/skeleton/Skeleton_Walk_22x33.png");
    skeletonSprites.attack =
        LoadTexture("resources/sprites/enemy/skeleton/Skeleton_Attack_43x37.png");
    skeletonSprites.dead =
        LoadTexture("resources/sprites/enemy/skeleton/Skeleton_Dead_33x32.png");
    skeletonSprites.hit =
        LoadTexture("resources/sprites/enemy/skeleton/Skeleton_Hit_30x32.png");

    skeletonSprites.idleFrames   = 11;
    skeletonSprites.walkFrames   = 13;
    skeletonSprites.attackFrames = 18;
    skeletonSprites.deadFrames   = 15;
    skeletonSprites.hitFrames    = 8;

    // Ancoras medidas na propria planilha, nao no olho: em todas as cinco o
    // conteudo encosta na ULTIMA linha do quadro (o pe fica na base), e o X e a
    // coluna do corpo no primeiro quadro de cada uma, achada sobrepondo as
    // mascaras de transparencia. O desvio do ataque (13,5 num quadro de 43) e o
    // que faria o esqueleto pular de lado toda vez que atacasse.
    skeletonSprites.idleGeometry   = { 24.0f, 32.0f, 10.5f, 32.0f };
    skeletonSprites.walkGeometry   = { 22.0f, 33.0f, 10.5f, 33.0f };
    skeletonSprites.attackGeometry = { 43.0f, 37.0f, 13.5f, 37.0f };
    skeletonSprites.deadGeometry   = { 33.0f, 32.0f, 21.5f, 32.0f };
    skeletonSprites.hitGeometry    = { 30.0f, 32.0f, 16.5f, 32.0f };

    // A planilha e pequena (32px de altura util). Em 1,4x ele fica com uns 45px
    // na tela, contra os ~50px do zumbi: da para bater o olho e ver que e o
    // inimigo mais fraco, sem virar um pontinho.
    skeletonSprites.drawScale    = 1.4f;
    skeletonSprites.groundOffset = 48.0f;   // mesmo chao do zumbi

    // Quadros curtos porque as planilhas dele sao longas: a caminhada de 13
    // quadros fecha em 0,78s (passada natural para quem anda a 2,9) e o golpe
    // de 18 sai em ~1,1s, com o impacto no quadro 7, perto de 0,4s depois de
    // comecar. No 0,1s de todo mundo, a mesma caminhada levaria 1,3s e pareceria
    // que o esqueleto esta deslizando no chao.
    skeletonSprites.animDuration = 0.06f;

    minotaur1Sprites.walk =
        loadSprite("resources/sprites/enemy/Minotaur_1/Walk.png", WHITE);
    minotaur1Sprites.idle =
        loadSprite("resources/sprites/enemy/Minotaur_1/Idle.png", WHITE);
    minotaur1Sprites.attack =
        loadSprite("resources/sprites/enemy/Minotaur_1/Attack.png", WHITE);
    minotaur1Sprites.dead =
        loadSprite("resources/sprites/enemy/Minotaur_1/Dead.png", WHITE);
    minotaur1Sprites.walkFrames = 12;
    minotaur1Sprites.idleFrames = minotaur1Sprites.idle.width / 128;
    minotaur1Sprites.attackFrames = 5;
    minotaur1Sprites.deadFrames = 5;

    minotaur2Sprites.walk =
        loadSprite("resources/sprites/enemy/Minotaur_2/Walk.png", WHITE);
    minotaur2Sprites.idle =
        loadSprite("resources/sprites/enemy/Minotaur_2/Idle.png", WHITE);
    minotaur2Sprites.attack =
        loadSprite("resources/sprites/enemy/Minotaur_2/Attack.png", WHITE);
    minotaur2Sprites.dead =
        loadSprite("resources/sprites/enemy/Minotaur_2/Dead.png", WHITE);
    minotaur2Sprites.walkFrames = 12;
    minotaur2Sprites.idleFrames = minotaur2Sprites.idle.width / 128;
    minotaur2Sprites.attackFrames = 5;
    minotaur2Sprites.deadFrames = 5;

    minotaur3Sprites.walk =
        loadSprite("resources/sprites/enemy/Minotaur_3/Walk.png", WHITE);
    minotaur3Sprites.idle =
        loadSprite("resources/sprites/enemy/Minotaur_3/Idle.png", WHITE);
    minotaur3Sprites.attack =
        loadSprite("resources/sprites/enemy/Minotaur_3/Attack.png", WHITE);
    minotaur3Sprites.dead =
        loadSprite("resources/sprites/enemy/Minotaur_3/Dead.png", WHITE);
    minotaur3Sprites.walkFrames = 12;
    minotaur3Sprites.idleFrames = minotaur3Sprites.idle.width / 128;
    minotaur3Sprites.attackFrames = 4;
    minotaur3Sprites.deadFrames = 5;

    // Chefe aparece no tamanho cheio da planilha. Era o ternario que vivia
    // dentro do desenho ("96 para zumbi e lobo, 128 para o resto"); agora e um
    // dado do sprite, e o desenho nao precisa mais conhecer tipo nenhum.
    for (EnemySprites* boss : { &minotaur1Sprites, &minotaur2Sprites, &minotaur3Sprites }) {
        boss->drawScale    = 1.0f;
        boss->groundOffset = 64.0f;
    }

    //
    //--------------------------------------------------------------------------------------

    //-------------------------------------------------------------------------------------

    // ---- CENARIO, EFEITOS E INTERFACE ----
    uiTextures.background = LoadTexture("resources/backgrounds/grassBackground.png");
    uiTextures.menuBackground = LoadTexture("resources/backgrounds/menuBackground.png");
    uiTextures.skillTreeBackground = LoadTexture("resources/backgrounds/skillTreeBackground.png");
    uiTextures.defenseStatsIcon = LoadTexture("resources/statusImages/defenseStats.png");
    uiTextures.skullIcon = LoadTexture("resources/statusImages/skull.png");
    uiTextures.attackStatsIcon = LoadTexture("resources/statusImages/attackStats.png");
    uiTextures.speedStatsIcon = LoadTexture("resources/statusImages/speedStats.png");
    uiTextures.luckStatsIcon = LoadTexture("resources/statusImages/luckStats.png");
    propSprites.bush = LoadTexture("resources/sprites/props/bush.png");
    propSprites.rock = LoadTexture("resources/sprites/props/rock.png");
    propSprites.tree1 = LoadTexture("resources/sprites/props/tree1.png");
    propSprites.tree2 = LoadTexture("resources/sprites/props/tree2.png");
    effectsSprites.coin = LoadTexture("resources/sprites/effects/coin_shine.png");
    effectsSprites.axe = LoadTexture("resources/sprites/effects/axeItem.png");

    // LoadTexture direto: os dois PNGs ja vem com transparencia, e o
    // loadSprite comeria o miolo branco da faisca.
    effectsSprites.hitSpark = LoadTexture("resources/sprites/effects/hit_spark_burst.png");
    SetTextureFilter(effectsSprites.hitSpark, TEXTURE_FILTER_POINT);   // 16px esticado: sem borrar
    effectsSprites.dashTrail = LoadTexture("resources/sprites/effects/player_dash.png");
    effectsSprites.levelUp = LoadTexture("resources/sprites/effects/level_up_burst.png");
    effectsSprites.projectile =
        LoadTexture("resources/sprites/effects/projectile_tracer.png");
    effectsSprites.healOrb =
        LoadTexture("resources/sprites/effects/heal_orb.png");
    effectsSprites.healSparkle =
        LoadTexture("resources/sprites/effects/heal_sparkle.png");
    effectsSprites.lightning =
        LoadTexture("resources/sprites/effects/lightning_strike.png");

    // Entrega as texturas ao worldGeneration. Precisa vir antes de gerar o
    // mundo: o tamanho de cada prop sai da proporcao do sprite.
    setPropSprites(propSprites);
    // Saiu daqui o carregamento de duas imagens que nao serviam para nada: a
    // playerImage era lida, processada e descartada sem gerar textura, e a
    // enemyZombie era gerada e nunca usada (quem desenha o zumbi e o
    // zombieSprites). Eram dois PNGs lidos do disco a cada abertura do jogo.
    SetTextureWrap(uiTextures.background, TEXTURE_WRAP_REPEAT);
}

// ---- DESCARREGAR ----
// O par do loadGameSprites(); ver o sprites.h. A ordem e a mesma em que o
// load carrega, para dar para conferir os dois lado a lado.
void unloadGameSprites() {
    UnloadTexture(uiTextures.background);
    UnloadTexture(uiTextures.menuBackground);
    UnloadTexture(uiTextures.skillTreeBackground);
    UnloadTexture(uiTextures.defenseStatsIcon);
    UnloadTexture(uiTextures.attackStatsIcon);
    UnloadTexture(uiTextures.speedStatsIcon);
    UnloadTexture(uiTextures.luckStatsIcon);
    UnloadTexture(uiTextures.skullIcon);

    UnloadTexture(kitsuneSprites.idle);
    UnloadTexture(kitsuneSprites.run);
    UnloadTexture(kitsuneSprites.attack);
    UnloadTexture(kitsuneSprites.dead);

    UnloadTexture(gangsterSprites.idle);
    UnloadTexture(gangsterSprites.run);
    UnloadTexture(gangsterSprites.attack);
    UnloadTexture(gangsterSprites.dead);

    UnloadTexture(soldierSprites.idle);
    UnloadTexture(soldierSprites.run);
    UnloadTexture(soldierSprites.attack);
    UnloadTexture(soldierSprites.dead);

    UnloadTexture(propSprites.tree1);
    UnloadTexture(propSprites.tree2);
    UnloadTexture(propSprites.bush);
    UnloadTexture(propSprites.rock);

    UnloadTexture(zombieSprites.walk);
    UnloadTexture(zombieSprites.idle);
    UnloadTexture(zombieSprites.attack);
    UnloadTexture(zombieSprites.dead);
    UnloadTexture(skeletonSprites.walk);
    UnloadTexture(skeletonSprites.idle);
    UnloadTexture(skeletonSprites.attack);
    UnloadTexture(skeletonSprites.dead);
    UnloadTexture(skeletonSprites.hit);
    UnloadTexture(minotaur1Sprites.walk);
    UnloadTexture(minotaur1Sprites.idle);
    UnloadTexture(minotaur1Sprites.attack);
    UnloadTexture(minotaur1Sprites.dead);
    UnloadTexture(minotaur2Sprites.walk);
    UnloadTexture(minotaur2Sprites.idle);
    UnloadTexture(minotaur2Sprites.attack);
    UnloadTexture(minotaur2Sprites.dead);
    UnloadTexture(minotaur3Sprites.walk);
    UnloadTexture(minotaur3Sprites.idle);
    UnloadTexture(minotaur3Sprites.attack);
    UnloadTexture(minotaur3Sprites.dead);

    UnloadTexture(effectsSprites.coin);
    UnloadTexture(effectsSprites.axe);
    UnloadTexture(effectsSprites.hitSpark);
    UnloadTexture(effectsSprites.dashTrail);
    UnloadTexture(effectsSprites.levelUp);
    UnloadTexture(effectsSprites.projectile);
    UnloadTexture(effectsSprites.healOrb);
    UnloadTexture(effectsSprites.healSparkle);
    UnloadTexture(effectsSprites.lightning);

    // O lobo nao tem Dead.png: wolfSprites.dead aponta para a MESMA textura do
    // idle. Descarregar os dois daria UnloadTexture duas vezes no mesmo id.
    UnloadTexture(wolfSprites.idle);
    UnloadTexture(wolfSprites.walk);
    UnloadTexture(wolfSprites.attack);
}
