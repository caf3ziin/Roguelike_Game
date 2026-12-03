#include "raylib.h"
#include "raymath.h"
#include "debug.h"
#include "skillTreeDescriptions.h"
#include "worldGeneration.h"
#include <algorithm>   // sort, para a ordenacao por Y do desenho
#include <math.h>
#include <stdio.h>   // sscanf, para ler o settings.txt; remove, para apagar o save
#include <string.h>  // strstr e strlen, para achar cada chave dentro do save
#include <vector>
#include <random>
#include <ctime>


using namespace std;

mt19937 gen{};

//-----------------------------------------------------------------------------------------
// ENUMS
enum PlayerSkin { KITSUNE, GANGSTER, SOLDIER};
enum EnemyType { ZOMBIE, WOLF, MINOTAUR_1, MINOTAUR_2, MINOTAUR_3 };
enum PlayerAnimation { PLAYER_RUN, PLAYER_IDLE, PLAYER_ATTACK, PLAYER_DEAD};

// LEVEL_UP e a tela das 3 melhorias. Ela NAO esta na cadeia do ESC de
// proposito: o player e obrigado a escolher uma antes de poder pausar de novo.
enum GameState { MENU, PLAYING, MAP, STATUS_TREE, PAUSED, SETTINGS, INSTRUCTIONS, LEVEL_UP, PLAYER_DYING, GAME_OVER };

// Melhorias que podem ser sorteadas ao subir de nivel. A ordem aqui e a mesma
// da tabela UPGRADES la embaixo: as duas sao indexadas pelo mesmo numero,
// entao mexer numa exige mexer na outra. Fica aqui em cima, e nao junto da
// tabela, porque o GameStructure precisa do UPGRADE_COUNT.
enum UpgradeId {
    UP_DAMAGE, UP_MAX_HEALTH, UP_DEFENSE, UP_SPEED,
    UP_FIRE_RATE, UP_DASH_COOLDOWN, UP_MAGNET, UP_HEAL,
    UP_MULTISHOT, UP_PIERCE, UP_DASH_DAMAGE, UP_LIFESTEAL,
    UPGRADE_COUNT
};

// Como o xp cai do inimigo. O player escolhe nas configuracoes: muitos orbes
// de 1 xp ficam melhor de ver, mas pesam quando a tela enche.
enum XpOrbMode { XP_ORBS_MANY, XP_ORBS_SINGLE };
enum EnemyState { ROAMING, SEARCHING, ATTACKING, IDLE, DYING};

// Fases de uma investida. Zumbi e minotauro so usam WINDUP (batem parados, o
// golpe sai num frame fixo). O lobo usa as tres: derrapa freando, salta na
// direcao travada, e fica um instante se recuperando.
enum AttackPhase { ATTACK_WINDUP, ATTACK_LEAP, ATTACK_RECOVER};

//------------------------------------------------------------------------------------------
//------------------------------------------------------------------------------------------
// INICIO DAS STRUCTS

// Caixa da hitbox geral (retângulos)
struct Collider {
    Vector2 size   = { 24, 16 };   // largura e altura da caixa
    Vector2 offset = { 0, 24 };    // deslocamento a partir do centro da entidade
};

// struct que guarda a posição, a velocidade e a hitbox (collider) de cada entidade do jogo
struct Entity {
    Vector2 position = { 0, 0 };
    float speed = 5.0f;
    Collider collider;
};

// Objetos de dano arremessados, com posição independente da entidade atacante
struct Projectile {
    Entity body;
    Vector2 direction = { 0, 0 };
    float screenTime = 0.0f;
    int damage = 10;
    int life = 1;
};

// Toda entidade com movimento e IA próprios com objetivo de matar o player
struct Enemy {
    EnemyType type = ZOMBIE;
    EnemyState enemyState = ROAMING;

    Entity body = {.speed = 2.0f};
    int healthPoints = 50;
    int powerPoints = 5;
    int attackRange = 5;

    bool facingLeft = false;

    // Animacao de andar, de CADA inimigo. Era um contador unico compartilhado;
    // separado assim, os inimigos deixam de andar todos em sincronia e cada
    // planilha anda na sua propria contagem de frames.
    int walkFrame = 0;
    float walkFrameTimer = 0.0f;

    // Destravamento: quando a perseguicao esbarra num obstaculo, o inimigo anda
    // de lado por um instante em vez de ficar empurrando a arvore pra sempre.
    bool movedThisFrame = false;      // o desenho usa isto para nao correr parado
    float stuckTimer = 0.0f;
    Vector2 detourDirection = {0.0f, 0.0f};
    float detourTimer = 0.0f;

    float roamingMovementTimer = 0.0f;
    Vector2 roamingDirection = {0.0f, 0.0f};
    // Marca que este inimigo ja levou o dano do dash ATUAL. Sem isso, o dash
    // com dano acertaria o mesmo inimigo a cada frame da travessia.
    bool hitByCurrentDash = false;

    int attackFrame = 0;
    float attackFrameTimer = 0.0f;
    float idleTimer = 0.0f;

    // investida com bote (lobo)
    AttackPhase attackPhase = ATTACK_WINDUP;
    float attackPhaseTimer = 0.0f;
    Vector2 attackDirection = {0.0f, 0.0f};   // travada no inicio do salto
    float attackSpeed = 0.0f;                 // px/s da derrapada e do salto
    bool attackHasHit = false;                // um dano por investida, no maximo

    // animação de morte (cada inimigo morre no seu proprio tempo,
    // por isso o frame e os timers são de cada um, não compartilhados)
    int deathFrame = 0;
    float deathFrameTimer = 0.0f;
    float deathHoldTimer = 0.0f;

    float hitFlashTimer = 0.0f;
};

// Ouro largado no chao por um inimigo morto. Fica parado ate o player chegar
// perto; dentro do raio do imã ele e puxado e coletado ao encostar.
struct GoldDrop {
    Vector2 position = { 0, 0 };
    int value = 1;
    float bobTimer = 0.0f;    // balancinho vertical, puramente visual
    float pullSpeed = 0.0f;   // velocidade atual da atracao (acelera enquanto puxa)

    int currentFrame = 0;
    float frameTimer = 0.0f;
};

// Orbe de experiencia largado por um inimigo morto. Usa a mesma mecanica do
// ouro: fica parado ate o player entrar no raio do ima, e dai e puxado
// acelerando ate encostar. O placeholder e um quadradinho ciano.
struct XpOrb {
    Vector2 position = { 0, 0 };
    int value = 1;
    float bobTimer = 0.0f;    // balancinho vertical, puramente visual
    float pullSpeed = 0.0f;   // velocidade atual da atracao
};

// Machado dropado por um chefe. Ao chegar perto dele, o jogador pega o item
// e passa a usar o ataque melee ao pressionar o botao direito do mouse.
struct AxeDrop {
    Vector2 position = { 0, 0 };
    float bobTimer = 0.0f;
};

// Faisca de impacto. E so visual: nasce onde um tiro acerta, toca a animacao
// uma vez e some. Nao tem hitbox e nada no jogo depende dela.
struct Impact {
    Vector2 position = { 0, 0 };
    float rotation = 0.0f;
    int currentFrame = 0;
    float frameTimer = 0.0f;
};

// Rastro de vento do dash: nasce no ponto de SAIDA, girado para o rumo do dash.
struct DashTrail {
    Vector2 position = { 0, 0 };
    float rotation = 0.0f;
    bool flipped = false;
    int currentFrame = 0;
    float frameTimer = 0.0f;
};

// Silhueta deixada para tras durante o dash. Guarda uma FOTOGRAFIA do player
// naquele instante, porque ele continua se mexendo e trocando de frame
// enquanto a silhueta desvanece parada no lugar.
struct Afterimage {
    Vector2 position = { 0, 0 };
    Texture2D texture = { 0 };
    int frame = 0;
    bool facingLeft = false;
    Vector2 spriteOffset = { 0, 0 };
    float life = 0.0f;
    float maxLife = 0.25f;
};

// ESTRUTURA DE CONFIGURAÇÕES GERAIS DO JOGO
struct GameStructure {
    GameState gameState = MENU;      // variável que guarda o estado do jogo para recursos de menu e mapa
    static const int TILE = 32;         // tamanho de cada "quadrado" da matriz em pixels
    static const int MAP_W = 157;       // largura (width) do mapa em tiles ("quadrados") na matriz do jogo
    static const int MAP_H = 157;       // altura (height) do mapa em tiles ("quadrados") na matriz do jogo
    // mundo em pixels = MAP_W * TILE = 5024 pixels

    bool debugModeON = false;

    // unsigned = não existem valores negativos
    // variável da seed da run
    unsigned int seed;

    struct WindowConfig {
        const int Width = 1280;
        const int Height = 720;
        const Vector2 Center = {Width/2.0f, Height/2.0f};
    };
    WindowConfig screen;

    struct WorldConfig {
        const int Width = MAP_W * TILE;
        const int Height = MAP_H * TILE;
        const Vector2 Center = {Width/2.0f, Height/2.0f};
    };
    WorldConfig world;

    vector<Projectile> projectiles;
    vector<Enemy> enemies;
    vector<GoldDrop> goldDrops;
    vector<AxeDrop> axeDrops;
    vector<Impact> impacts;
    vector<DashTrail> dashTrails;
    vector<Afterimage> afterimages;
    bool axeOwned = false;
    bool axeDropped = false;
    float axeCooldownTimer = 0.0f;
    float axeSwingTimer = 0.0f;
    Vector2 axeSwingDirection = { 1.0f, 0.0f };
    int gold = 0;        // ouro total, gasto na arvore de status
    int runGold = 0;     // ouro coletado so nesta run (para a tela de game over)
    int normalZombiesKilled = 0;
    int bossesSpawned = 0;

    // ---------------- EXPERIENCIA E NIVEL ----------------
    // Tudo aqui e da RUN: o startGame devolve o nivel a 1 e zera o resto. O que
    // o player compra na loja e outra coisa e nao passa por aqui.
    vector<XpOrb> xpOrbs;
    int playerLevel = 1;
    int runXp = 0;             // xp acumulado rumo ao proximo nivel
    int pendingLevelUps = 0;   // niveis subidos ainda sem melhoria escolhida

    // Efeito de level up tocando sobre o player. Enquanto ele toca o jogo segue
    // rodando; a tela de melhoria so abre quando a animacao termina.
    bool levelUpEffectPlaying = false;
    int levelUpEffectFrame = 0;
    float levelUpEffectTimer = 0.0f;

    // As 3 opcoes sorteadas para o nivel atual, como indices da tabela de
    // melhorias. -1 = vazio.
    int levelUpChoices[3] = { -1, -1, -1 };

    // Qual das 3 cartas esta marcada no momento (0..2), ou -1 se nenhuma. O
    // clique na carta so marca; quem aplica a melhoria e o botao de confirmar.
    int levelUpSelected = -1;

    // Quantas vezes cada melhoria ja foi pega NESTA run, para respeitar o teto
    // de cada uma no sorteio.
    int upgradeTaken[UPGRADE_COUNT] = { 0 };

    // Escala de tempo do mundo: 1.0 = normal. Na morte do player ela cai ate 0,
    // e tudo que anda/anima pelo mundo entra em camera lenta e congela junto.
    float worldTimeScale = 1.0f;
};
// Instância que guarda as configurações do jogo
GameStructure GAME;

// Tempo do frame ja multiplicado pela escala do mundo.
// Com worldTimeScale = 1 e identico ao GetFrameTime(). O que deve ignorar a
// camera lenta (a animacao de morte do player, os timers do game over) continua
// usando GetFrameTime() direto.
float getWorldDeltaTime() { return GetFrameTime() * GAME.worldTimeScale; }

// Cria uma faisca no ponto de impacto, virada para a direcao do tiro.
// Fica solta de proposito: qualquer coisa que acerte algo mais tarde (bala
// inimiga, explosao, golpe de machado) chama esta mesma funcao.
void spawnImpact(Vector2 position, Vector2 direction) {
    Impact impact;
    impact.position = position;

    if (Vector2Length(direction) > 0.0f)
        impact.rotation = atan2f(direction.y, direction.x) * RAD2DEG;

    GAME.impacts.push_back(impact);
}


// struct de cada jogador
struct Players {
    Entity body = {.position = GAME.world.Center};
    int healthPoints = 100;
    int maxHealthPoints = 100;   // vida cheia, usada para restaurar no inicio de cada run
    int speed = 5;
    int attackPower = 10;
    int defense = 0;
    int attackLevel = 0;
    int defenseLevel = 0;
    int movementLevel = 0;

    // ramo do ouro: ainda sem nos na arvore, mas as formulas de drop ja leem daqui
    int goldLevel = 0;         // quantos nos do ramo do ouro ja foram comprados
    int goldDropLevel = 0;     // aumenta a CHANCE de dropar
    int goldAmountLevel = 0;   // aumenta a QUANTIDADE dropada

    // Cadencia de tiro: attackDelay e o intervalo minimo entre dois disparos,
    // attackTimer conta pra baixo e so libera o proximo quando chega a zero.
    // Esta aqui (e nao como const no main) porque e status de personagem.
    float attackDelay = 0.25f;
    float attackTimer = 0.0f;

    // ---- DASH ----
    float dashDistance = 160.0f;   // o quao longe o dash leva, em pixels
    float dashDuration = 0.12f;    // tempo do deslize (curto: e pra ser um borrao)
    float dashCooldown = 5.0f;     // espera entre um dash e o proximo

    float dashTimer = 0.0f;        // tempo que falta do deslize (0 = nao esta dashando)
    float dashCooldownTimer = 0.0f;
    Vector2 dashDirection = { 0, 0 };
    float afterimageDistance = 0.0f;   // pixels desde a ultima silhueta solta
    float dashBarFade = 0.0f;          // opacidade da barrinha de dash

    // Invulnerabilidade. Ligada pelo dash E por levar dano; e um conceito
    // separado de proposito, para qualquer coisa futura usar o mesmo timer.
    float invulnerableTimer = 0.0f;
    float hitInvulnerability = 0.8f;   // tempo imune depois de um golpe

    // So o VISUAL do dano: diz ao desenho se pisca em vermelho (golpe) ou em
    // branco translucido (dash).
    float hitFlashTimer = 0.0f;

    // ---- MELHORIAS DA RUN ----
    // Estes campos sao exclusivos da partida: o startGame devolve todos ao
    // valor de fabrica. Ataque, defesa e velocidade NAO tem campo aqui porque
    // a loja tambem mexe neles, e o applySkillLevels ja os remonta a partir
    // dos niveis comprados.
    int projectileCount = 1;     // balas por disparo (leque)
    int projectilePierce = 0;    // inimigos a mais que a bala atravessa
    int dashDamage = 0;          // dano ao atravessar um inimigo dashando (0 = desligado)
    int lifeSteal = 0;           // vida recuperada por inimigo morto
    float magnetScale = 1.0f;    // multiplicador do raio do ima de coleta

    bool facingLeft = false;

    PlayerSkin skin = KITSUNE;
    PlayerAnimation animation = PLAYER_IDLE;

    Vector2 projectileOffset = { 0, 15 };

    int currentFrame = 0;
    float frameTimer = 0.0f;

    // morte do player
    float deathTimer = 0.0f;       // tempo desde a morte (tempo real), move a camera lenta
    float deathHoldTimer = 0.0f;   // tempo parado no ultimo frame antes do menu
};
// Player 1
Players player;

// ================= EXPERIENCIA, NIVEL E MELHORIAS =================

// Pisos de balanceamento: abaixo disto a melhoria deixaria de ter efeito util,
// entao ela para de ser oferecida em vez de virar uma carta morta no sorteio.
const float attackDelayFloor  = 0.08f;   // teto pratico de cadencia de tiro
const float dashCooldownFloor = 1.2f;

// Quanto xp cada inimigo larga, sorteado nesta faixa. Acompanha o quanto cada
// um custa para matar: o lobo tem menos vida que o zumbi, mas e bem mais
// rapido e perigoso, entao vale um pouco mais.
struct XpReward { int min; int max; };

XpReward getEnemyXpReward(EnemyType type) {
    switch (type) {
        case WOLF:       return {  5,   9 };
        case MINOTAUR_1: return { 60,  90 };
        case MINOTAUR_2: return { 100, 140 };
        case MINOTAUR_3: return { 150, 200 };
        case ZOMBIE:
        default:         return {  3,   6 };
    }
}

// Curva de nivel: o xp pedido cresce ~28% a cada nivel. Com o zumbi valendo
// de 3 a 6, o nivel 2 sai com ~6 zumbis e o 10 com ~30 - rapido no comeco da
// run e cada vez mais espacado.
const float xpBaseRequirement   = 25.0f;
const float xpRequirementGrowth = 1.28f;

int xpToNextLevel(int level) {
    return (int)(xpBaseRequirement * powf(xpRequirementGrowth, (float)(level - 1)));
}

// ---- TABELA DE MELHORIAS ----
struct Upgrade {
    const char* name;
    const char* description;
    int maxTimes;   // 0 = sem limite
};

// As tres primeiras sao sem limite de proposito: garantem que SEMPRE existam
// pelo menos 3 melhorias disponiveis para sortear, por mais longa que a run
// seja. Sem isso a tela poderia abrir com menos de 3 cartas.
const Upgrade UPGRADES[UPGRADE_COUNT] = {
    { "FORCA",        "+4 de dano por tiro",                0 },
    { "VITALIDADE",   "+20 de vida maxima e atual",         0 },
    { "+ARMADURA",      "+3 de defesa",                     0 },
    { "AGILIDADE",    "+1 de velocidade de movimento",      5 },
    { "GATILHO LEVE", "dispara 15% mais rapido",            6 },
    { "+FOLEGO",       "-0.6s no cooldown do dash",         5 },
    { "COBICA",       "+40% no raio de coleta",             4 },
    { "CURATIVO",     "recupera 40 de vida",                0 },
    { "ESCOPETA",   "+1 projetil por disparo",              4 },
    { "PERFURANTE",   "a bala atravessa +1 inimigo",        4 },
    { "INVESTIDA",    "o dash fere quem for atravessado",   3 },
    { "VAMPIRISMO",  "+2 de vida por inimigo morto",       5 },
};

// Uma melhoria so entra no sorteio se ainda fizer diferenca: curar com a vida
// cheia ou reduzir uma cadencia que ja bateu o piso seria carta desperdicada.
bool isUpgradeAvailable(int id) {
    if (UPGRADES[id].maxTimes > 0 && GAME.upgradeTaken[id] >= UPGRADES[id].maxTimes)
        return false;

    if (id == UP_HEAL)
        return player.healthPoints < player.maxHealthPoints;

    if (id == UP_FIRE_RATE)
        return player.attackDelay > attackDelayFloor;

    if (id == UP_DASH_COOLDOWN)
        return player.dashCooldown > dashCooldownFloor;

    return true;
}

void applyUpgrade(int id) {
    switch (id) {
        case UP_DAMAGE:
            player.attackPower += 4;
            break;

        case UP_MAX_HEALTH:
            player.maxHealthPoints += 20;
            player.healthPoints += 20;   // senao a vida nova nasce vazia
            break;

        case UP_DEFENSE:
            player.defense += 3;
            break;

        case UP_SPEED:
            player.speed += 1;
            player.body.speed = (float)player.speed;   // e o corpo que anda
            break;

        case UP_FIRE_RATE:
            player.attackDelay = fmaxf(attackDelayFloor, player.attackDelay * 0.85f);
            break;

        case UP_DASH_COOLDOWN:
            player.dashCooldown = fmaxf(dashCooldownFloor, player.dashCooldown - 0.6f);
            break;

        case UP_MAGNET:
            player.magnetScale += 0.4f;
            break;

        case UP_HEAL:
            player.healthPoints += 40;
            if (player.healthPoints > player.maxHealthPoints)
                player.healthPoints = player.maxHealthPoints;
            break;

        case UP_MULTISHOT:
            player.projectileCount++;
            break;

        case UP_PIERCE:
            player.projectilePierce++;
            break;

        case UP_DASH_DAMAGE:
            player.dashDamage += 25;
            break;

        case UP_LIFESTEAL:
            player.lifeSteal += 2;
            break;

        default:
            break;
    }

    GAME.upgradeTaken[id]++;
}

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

struct PlayerSprites {
    Texture2D idle;
    Texture2D run;
    Texture2D attack;
    Texture2D dead;
    Vector2 offset = { 4.0f, 0.0f };    // ajuste do boneco dentro do frame
};
PlayerSprites kitsuneSprites;
PlayerSprites gangsterSprites;
PlayerSprites soldierSprites;

struct EnemySprites {
    Texture2D walk;
    Texture2D idle;
    Texture2D attack;
    Texture2D dead;
    int walkFrames = 1;
    int idleFrames = 1;
    int attackFrames = 1;
    int deadFrames = 1;
};
EnemySprites zombieSprites;
EnemySprites wolfSprites;
EnemySprites minotaur1Sprites;
EnemySprites minotaur2Sprites;
EnemySprites minotaur3Sprites;


struct EffectsSprites {
    Texture2D coin;
    Texture2D axe;

    Texture2D hitSpark;
    int hitSparkFrames = 4;   // hit_spark_burst.png: 64x16 = 4 frames de 16x16

    Texture2D dashTrail;
    int dashTrailFrames = 8;  // player_dash.png: 1024x128 = 8 frames de 128x128

    Texture2D levelUp;
    int levelUpFrames = 8;    // level_up_burst.png: 256x32 = 8 frames de 32x32
};
EffectsSprites effectsSprites;


static PropSprites propSprites;

// FIM DAS STRUCTS
//------------------------------------------------------------------------------------------
//------------------------------------------------------------------------------------------
// INICIO DAS FUNCOES

// Vetor unidimensional que guarda os tipos de tiles
vector<TileType> tiles(GAME.MAP_W * GAME.MAP_H, FLOOR);
// Props do cenario (arvore, pedra, arbusto, lago), gerados a cada run
vector<Prop> worldProps;
TileType& tileAt(int x, int y) { return tiles[y * GAME.MAP_W + x]; }        // Função que retorna o tipo do tile na posição (x, y)


// Verifica automaticamente se a posição (x, y) é uma parede na matriz do jogo
bool isWall(float x, float y) {
    int tileX = (int)(x / GAME.TILE), tileY = (int)(y / GAME.TILE);

    if (tileX < 0 || tileY < 0 || tileX >= GAME.MAP_W || tileY >= GAME.MAP_H) return true;

    return tileAt(tileX, tileY) != FLOOR;   // WALL e WATER bloqueiam
}


// pega a caixa de hitbox atual do collider de acordo com a posição
Rectangle getHitbox(Vector2 pos, const Collider& c) {
    return {
        pos.x + c.offset.x - c.size.x/2,
        pos.y + c.offset.y - c.size.y/2,
        c.size.x,
        c.size.y
    };
}


// true se a hitbox nessa posicao cobre algum tile solido.
// Testa a FAIXA INTEIRA de tiles, e nao so os quatro cantos: a hitbox do player
// tem 64px de altura, entao um tile solido caberia inteiro entre dois cantos e
// passaria despercebido.
bool hitsWall(Vector2 position, const Collider& collider) {
    Rectangle box = getHitbox(position, collider);

    // 1) Borda do mundo, testada em pixels (indice de tile negativo trunca para
    //    zero em C++ e deixaria passar quem esta saindo pela esquerda/topo).
    if (box.x < 0.0f || box.y < 0.0f ||
        box.x + box.width  > (float)GAME.world.Width ||
        box.y + box.height > (float)GAME.world.Height)
        return true;

    // 2) Peneira rapida no grid. O carimbo de um prop e sempre MAIOR que a
    //    parte solida dele, entao nenhum tile tocado aqui significa, com
    //    certeza, nenhuma colisao - e sai sem olhar prop nenhum.
    //    Testa a faixa inteira de tiles, e nao so os quatro cantos: a hitbox do
    //    player tem 64px de altura, e um tile caberia inteiro entre dois cantos.
    int firstTileX = (int)(box.x / GAME.TILE);
    int firstTileY = (int)(box.y / GAME.TILE);
    int lastTileX  = (int)((box.x + box.width  - 1) / GAME.TILE);
    int lastTileY  = (int)((box.y + box.height - 1) / GAME.TILE);

    bool maybeBlocked = false;

    for (int tileY = firstTileY; tileY <= lastTileY && !maybeBlocked; tileY++)
        for (int tileX = firstTileX; tileX <= lastTileX; tileX++)
            if (tileAt(tileX, tileY) != FLOOR) {
                maybeBlocked = true;
                break;
            }

    if (!maybeBlocked)
        return false;

    // 3) Confirmacao exata contra a BASE do prop. E este passo que tira a
    //    barreira de ar: o grid arredonda para tiles de 32px, o retangulo nao.
    return propsBlock(worldProps, box);
}


// Move testando UM EIXO DE CADA VEZ. Batendo numa arvore, a entidade para
// naquele eixo mas continua andando no outro: ela desliza contornando o
// obstaculo em vez de grudar nele.
Vector2 moveWithCollision(Vector2 position, Vector2 delta, const Collider& collider) {
    Vector2 result = position;

    Vector2 tryX = { result.x + delta.x, result.y };
    if (!hitsWall(tryX, collider))
        result = tryX;

    Vector2 tryY = { result.x, result.y + delta.y };
    if (!hitsWall(tryY, collider))
        result = tryY;

    return result;
}


Enemy createEnemy(EnemyType type) {
    Enemy enemy;
    enemy.type = type;

    switch (type) {
        case MINOTAUR_1:
            enemy.body.speed = 1.6f;
            enemy.healthPoints = 500;
            enemy.powerPoints = 15;
            break;

        case MINOTAUR_2:
            enemy.body.speed = 1.8f;
            enemy.healthPoints = 900;
            enemy.powerPoints = 20;
            break;

        case MINOTAUR_3:
            enemy.body.speed = 2.0f;
            enemy.healthPoints = 1400;
            enemy.powerPoints = 25;
            break;

        case WOLF:
            enemy.body.speed = 3.5f;   // bem mais rapido que o zumbi
            enemy.healthPoints = 35;   // em compensacao, morre facil
            enemy.powerPoints = 8;
            break;

        case ZOMBIE:
        default:
            enemy.body.speed = 2.0f;
            enemy.healthPoints = 50;
            enemy.powerPoints = 5;
            break;
    }

    uniform_int_distribution<int> ranHeight(0, GAME.MAP_H * GAME.TILE - 40);
    uniform_int_distribution<int> ranWidth(0, GAME.MAP_W * GAME.TILE - 40);

    // o collider vem antes da posicao porque o teste de parede usa ele
    enemy.body.collider.offset = { 0, 25 };

    if (type == ZOMBIE)
        enemy.body.collider.size = { 20, 50 };
    else if (type == WOLF)
        enemy.body.collider.size = { 44, 30 };   // baixo e comprido
    else
        enemy.body.collider.size = { 34, 64 };

    // Procura um lugar longe do player e fora de arvore/pedra/lago.
    // O limite de tentativas evita laco infinito se o mapa estiver cheio.
    const int maxSpawnAttempts = 50;

    for (int attempt = 0; attempt < maxSpawnAttempts; attempt++) {
        enemy.body.position = {
            (float)ranWidth(gen),
            (float)ranHeight(gen)
        };

        if (Vector2Distance(enemy.body.position, player.body.position) >= 150 &&
            !hitsWall(enemy.body.position, enemy.body.collider))
            break;
    }

    return enemy;
}

// Como cada tipo ataca. O que e so do bote (lobo) fica zerado nos outros.
// Para um inimigo novo, basta mais um case aqui.
struct EnemyAttackProfile {
    float triggerRange;    // distancia em que ele parte pro ataque
    float hitRange;        // alcance do golpe de quem bate parado
    bool  leaps;           // true = derrapada + salto
    float windUpTime;      // duracao da derrapada antes do bote
    float leapSpeed;       // px/s durante o salto
    float leapTime;        // duracao do salto
    float recoverTime;     // tempo parado depois da investida
    int   leapStartFrame;  // frame da planilha em que o bote comeca
    int   hitFrame;        // frame que da dano (so para quem nao salta)
};

EnemyAttackProfile getAttackProfile(EnemyType type) {
    switch (type) {
        case WOLF:
            return EnemyAttackProfile{
                .triggerRange = 170.0f,   // comeca a freada de longe
                .hitRange = 34.0f,
                .leaps = true,
                .windUpTime = 0.35f,
                .leapSpeed = 620.0f,
                .leapTime = 0.30f,
                .recoverTime = 0.45f,
                .leapStartFrame = 6,
                .hitFrame = 0
            };

        default:
            return EnemyAttackProfile{
                .triggerRange = 28.0f,
                .hitRange = 28.0f,
                .leaps = false,
                .windUpTime = 0.0f,
                .leapSpeed = 0.0f,
                .leapTime = 0.0f,
                .recoverTime = 0.20f,
                .leapStartFrame = 0,
                .hitFrame = 2
            };
    }
}

// Quanto tempo o corpo fica no chao antes de sumir do vetor.
// Quem tem planilha de morte propria fica caido um bom tempo; o lobo, que por
// enquanto so desvanece, sai rapido - senao fica um corpo invisivel ocupando
// lugar por varios segundos.
float getEnemyDeathHoldTime(EnemyType type) {
    return (type == WOLF) ? 0.6f : 5.0f;
}

// Porta UNICA do dano no player: o dash e a carencia pos-golpe so precisam
// ligar o invulnerableTimer, e tudo que machuca e barrado aqui de graca.
void damagePlayer(int rawDamage) {
    if (player.invulnerableTimer > 0.0f)
        return;

    // A defesa corta uma PORCENTAGEM do dano, truncando para baixo (assim o
    // upgrade nunca arredonda o dano pra cima) e nunca deixando valer menos que 1.
    int damage = (int)(rawDamage * (1.0f - player.defense / 100.0f));
    if (damage < 1)
        damage = 1;

    player.healthPoints -= damage;

    // Cercado por tres inimigos voce leva UM golpe e tem tempo de sair,
    // em vez dos tres quase ao mesmo tempo.
    player.invulnerableTimer = player.hitInvulnerability;
    player.hitFlashTimer = player.hitInvulnerability;
}

// Gera os inimigos na volta do personagem.
// 30% de lobos: eles sao bem mais perigosos que o zumbi, e em maioria viram
// um massacre.
void createEnemies(vector<Enemy> &enemies, int enemiesAmount){
    uniform_int_distribution<int> ranType(0, 99);

    for (int i = 0; i < enemiesAmount; i++)
        enemies.push_back(createEnemy(ranType(gen) < 30 ? WOLF : ZOMBIE));
}

void spawnEnemy(vector<Enemy>& enemies, EnemyType type) {
    enemies.push_back(createEnemy(type));
}

// Move os inimigos em direção ao player de acordo com sua posição (x, y)
// OBS: o tamanho do vetor é lido com enemies.size() porque inimigos mortos são
// removidos do vetor durante a partida (a quantidade não é mais fixa).
void enemyMovement(vector<Enemy>& enemies, int enemyIndex) {
    Enemy& enemy = enemies[enemyIndex];
    enemy.movedThisFrame = false;

    const bool isBoss =
        enemy.type == MINOTAUR_1 ||
        enemy.type == MINOTAUR_2 ||
        enemy.type == MINOTAUR_3;

    // Lista de permissao: so anda quem esta ROAMING ou SEARCHING.
    // Assim, qualquer estado novo (DYING, etc.) ja nasce parado por padrao.
    if (enemy.enemyState != EnemyState::ROAMING &&
        enemy.enemyState != EnemyState::SEARCHING)
        return;

    const float deltaTime = getWorldDeltaTime();
    Vector2 direction = { 0.0f, 0.0f };

    if (enemy.enemyState == EnemyState::ROAMING && !isBoss) {
        if (enemy.roamingMovementTimer <= 0.0f) {
            uniform_int_distribution<int> ranDirection(0, 3);
            uniform_real_distribution<float> ranDuration(1.0f, 3.0f);

            switch (ranDirection(gen)) {
                case 0: enemy.roamingDirection = {1.0f, 0.0f}; break;
                case 1: enemy.roamingDirection = {-1.0f, 0.0f}; break;
                case 2: enemy.roamingDirection = {0.0f, 1.0f}; break;
                case 3: enemy.roamingDirection = {0.0f, -1.0f}; break;
            }

            enemy.roamingMovementTimer = ranDuration(gen);

            if (enemy.roamingDirection.x != 0.0f)
                enemy.facingLeft = enemy.roamingDirection.x < 0.0f;
        }

        enemy.roamingMovementTimer -= deltaTime;
        direction = enemy.roamingDirection;
    } else if (enemy.enemyState == EnemyState::SEARCHING || isBoss) {
        // Com um desvio em andamento ele anda de lado; senao, vai reto no player.
        if (enemy.detourTimer > 0.0f) {
            enemy.detourTimer -= deltaTime;
            direction = enemy.detourDirection;
        } else {
            direction = Vector2Subtract(player.body.position, enemy.body.position);
        }

        // Perseguindo, ele encara o PLAYER - e nao o rumo em que esta andando.
        // Contornando uma arvore de lado, continua de olho em quem persegue.
        if (player.body.position.x != enemy.body.position.x)
            enemy.facingLeft = player.body.position.x < enemy.body.position.x;
    }

    if (enemy.enemyState == EnemyState::ROAMING) {
        if (direction.x < 0.0f)
            enemy.facingLeft = true;
        else if (direction.x > 0.0f)
            enemy.facingLeft = false;
    }

    if (Vector2Length(direction) == 0.0f)
        return;

    direction = Vector2Normalize(direction);

    // ---- SEPARACAO: EMPURRAO, E NAO BLOQUEIO ----
    // Antes, um colega perto demais fazia a funcao dar return e o inimigo
    // congelava. Pior: quando dois se travavam ao mesmo tempo, nenhum dos dois
    // saia - A esperando B, B esperando A - e ficavam parados para sempre.
    // Agora a proximidade vira um vetor de repulsao somado ao rumo.
    const float minimumDistance = 30.0f;
    Vector2 push = { 0.0f, 0.0f };

    for (int i = 0; i < (int)enemies.size(); i++) {
        if (i == enemyIndex || enemies[i].enemyState == EnemyState::DYING)
            continue;

        Vector2 away = Vector2Subtract(enemy.body.position, enemies[i].body.position);
        float gap = Vector2Length(away);

        if (gap > 0.01f && gap < minimumDistance)
            push = Vector2Add(push, Vector2Scale(away, (minimumDistance - gap) / gap));
    }

    if (Vector2Length(push) > 0.0f)
        direction = Vector2Normalize(
            Vector2Add(direction, Vector2Scale(Vector2Normalize(push), 0.8f)));

    Vector2 delta = Vector2Scale(direction, enemy.body.speed * 60.0f * deltaTime);
    Vector2 moved;

    if (isBoss) {
        moved = Vector2Add(enemy.body.position, delta);
        moved.x = Clamp(moved.x, 0.0f, (float)GAME.world.Width);
        moved.y = Clamp(moved.y, 0.0f, (float)GAME.world.Height);
    } else {
        moved = moveWithCollision(enemy.body.position, delta, enemy.body.collider);
    }

    bool blocked = (moved.x == enemy.body.position.x && moved.y == enemy.body.position.y);

    if (blocked) {
        enemy.stuckTimer += deltaTime;

        if (enemy.enemyState == EnemyState::ROAMING) {
            // Bateu numa parede vagando sem rumo: sorteia outra direcao agora,
            // em vez de empurrar o obstaculo ate o timer de roaming acabar.
            enemy.roamingMovementTimer = 0.0f;
            enemy.stuckTimer = 0.0f;
        } else if (enemy.stuckTimer >= 0.2f && enemy.detourTimer <= 0.0f) {
            // Preso perseguindo: sai PELO LADO por meio segundo para contornar.
            // O lado e sorteado para que um bando travado na mesma arvore nao
            // va todo junto.
            uniform_int_distribution<int> coin(0, 1);
            float side = coin(gen) ? 1.0f : -1.0f;

            enemy.detourDirection = { -direction.y * side, direction.x * side };
            enemy.detourTimer = 0.5f;
            enemy.stuckTimer = 0.0f;
        }
    } else {
        enemy.stuckTimer = 0.0f;
        enemy.movedThisFrame = true;
    }

    enemy.body.position = moved;
}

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

// ---------------- CONFIGURACOES SALVAS EM DISCO ----------------
// Um txt simples ao lado do executavel. O ChangeDirectory no inicio da main
// garante que esse caminho relativo caia na pasta certa.
const char* settingsFilePath = "settings.txt";
const char* saveFilePath = "save.txt";

// Le "chave=valor" de QUALQUER linha do texto, e nao so da primeira.
// O sscanf cru so olha o comeco do arquivo, e era por isso que varias linhas
// nao davam para ler de uma vez. Serve tanto para o settings.txt quanto para
// o save.txt. Chave ausente devolve defaultValue, entao um arquivo gravado por
// uma versao com menos campos continua carregando o que tem.
int readKeyedInt(const char* fileText, const char* key, int defaultValue) {
    const char* found = strstr(fileText, key);

    while (found != nullptr) {
        // A chave tem que comecar a linha e vir seguida de '='. Sem isso, uma
        // chave nova que termine com o nome de outra leria o numero errado.
        const bool atLineStart = found == fileText || *(found - 1) == '\n';
        const char* afterKey = found + strlen(key);

        if (atLineStart && *afterKey == '=') {
            int value = defaultValue;

            if (sscanf(afterKey + 1, "%d", &value) != 1)
                return defaultValue;   // chave certa, numero quebrado

            return value;
        }

        found = strstr(found + 1, key);
    }

    return defaultValue;
}

// Carrega volume e tela cheia de uma vez. Passa pelo readKeyedInt porque agora
// o settings.txt tem mais de uma linha, e o sscanf cru so lia a primeira.
void loadSettings(int& volume, bool& fullscreen, XpOrbMode& xpOrbMode) {
    if (!FileExists(settingsFilePath))
        return;   // primeira vez abrindo: ficam os valores de fabrica

    char* fileText = LoadFileText(settingsFilePath);
    if (fileText == nullptr)
        return;

    volume = readKeyedInt(fileText, "musicVolume", volume);
    fullscreen = readKeyedInt(fileText, "fullscreen", fullscreen ? 1 : 0) != 0;

    const int savedOrbMode = readKeyedInt(fileText, "xpOrbMode", (int)xpOrbMode);

    UnloadFileText(fileText);

    // o arquivo pode ter sido editado na mao: nao confie no numero
    volume = (int)Clamp((float)volume, 0.0f, 100.0f);
    xpOrbMode = (savedOrbMode == (int)XP_ORBS_SINGLE) ? XP_ORBS_SINGLE : XP_ORBS_MANY;
}

void saveSettings(int volume, bool fullscreen, XpOrbMode xpOrbMode) {
    // SaveFileText pede char* (nao const), dai o cast
    SaveFileText(settingsFilePath, (char*)TextFormat(
        "musicVolume=%d\n"
        "fullscreen=%d\n"
        "xpOrbMode=%d\n",
        volume, fullscreen ? 1 : 0, (int)xpOrbMode));
}

// ---------------- PROGRESSO SALVO EM DISCO ----------------
// O save guarda o que sobrevive a morte do player: o ouro e os nos comprados
// na arvore. O que e da partida (vida, inimigos, machado) nao entra aqui.

// O save.txt usa o mesmo leitor do settings.txt.
int readSavedInt(const char* fileText, const char* key, int defaultValue) {
    return readKeyedInt(fileText, key, defaultValue);
}

// Carrega o progresso. Cada campo cai no valor que o struct ja tinha quando
// nao esta no arquivo, entao nao existe save "pela metade" que zere o resto.
void loadSaveState() {
    if (!FileExists(saveFilePath))
        return;   // primeira vez abrindo o jogo: ficam os valores de fabrica

    char* fileText = LoadFileText(saveFilePath);
    if (fileText == nullptr)
        return;

    GAME.gold = readSavedInt(fileText, "goldAcquired", GAME.gold);

    player.attackLevel     = readSavedInt(fileText, "attackLevel",     player.attackLevel);
    player.defenseLevel    = readSavedInt(fileText, "defenseLevel",    player.defenseLevel);
    player.movementLevel   = readSavedInt(fileText, "movementLevel",   player.movementLevel);
    player.goldLevel       = readSavedInt(fileText, "goldLevel",       player.goldLevel);
    player.goldDropLevel   = readSavedInt(fileText, "goldDropLevel",   player.goldDropLevel);
    player.goldAmountLevel = readSavedInt(fileText, "goldAmountLevel", player.goldAmountLevel);

    UnloadFileText(fileText);

    // O arquivo pode ter sido editado na mao: nao confie nos numeros.
    // Nivel acima do teto deixaria um ramo comprado e sem no para clicar.
    const float maxLevel = (float)SKILL_NODES_PER_BRANCH;

    if (GAME.gold < 0)
        GAME.gold = 0;

    player.attackLevel     = (int)Clamp((float)player.attackLevel,     0.0f, maxLevel);
    player.defenseLevel    = (int)Clamp((float)player.defenseLevel,    0.0f, maxLevel);
    player.movementLevel   = (int)Clamp((float)player.movementLevel,   0.0f, maxLevel);
    player.goldLevel       = (int)Clamp((float)player.goldLevel,       0.0f, maxLevel);
    player.goldDropLevel   = (int)Clamp((float)player.goldDropLevel,   0.0f, maxLevel);
    player.goldAmountLevel = (int)Clamp((float)player.goldAmountLevel, 0.0f, maxLevel);
}

// Grava os niveis, e nao o attackPower/defense/speed que sai deles: assim
// mexer no balanceamento reajusta os saves antigos sozinho.
void saveGame() {
    // SaveFileText pede char* (nao const), dai o cast
    SaveFileText(saveFilePath, (char*)TextFormat(
        "goldAcquired=%d\n"
        "attackLevel=%d\n"
        "defenseLevel=%d\n"
        "movementLevel=%d\n"
        "goldLevel=%d\n"
        "goldDropLevel=%d\n"
        "goldAmountLevel=%d\n",
        GAME.gold,
        player.attackLevel,
        player.defenseLevel,
        player.movementLevel,
        player.goldLevel,
        player.goldDropLevel,
        player.goldAmountLevel));
}

/*
    TODO:
        - Sistema de itens
        - criar diferentes tipos de projéteis
        - criar armas corpo a corpo
        - adicionar música "Never Gonna Give You Up - 8 bit" como easter egg
        - criar a geração de fases do mundo
        - criar sistema de xp e levels
        - criar geração de poderes aleatórios a cada level novo
*/


// Item da fila de desenho ordenada por Y. Ver o bloco "ORDENACAO POR Y" no
// desenho do mundo.
enum DrawKind { DRAW_PROP, DRAW_ENEMY, DRAW_PLAYER };

struct DrawItem {
    float sortY;     // o PE do objeto: quem tem o pe mais embaixo fica na frente
    DrawKind kind;
    int index;       // posicao no vetor correspondente ao kind
};


// raylib.com
//------------------------------------------------------------------------------------
// Program main entry point
//------------------------------------------------------------------------------------

int main() {

    Projectile tempbullet;
    tempbullet.body.position = GAME.world.Center;
    tempbullet.direction = {1, 0};
    tempbullet.damage = 0;
    tempbullet.body.collider.offset = { 0, 0 };
    tempbullet.body.collider.size = { 10, 8 };

    const int enemiesAmount = 50;
    GAME.enemies.resize(enemiesAmount);

    // Initialization
    //-------------------------------------------------------------------------------------
    ChangeDirectory(GetApplicationDirectory());                         // Muda o diretório de inicialiçação para o diretório onde se encontra o executável
    InitWindow(GAME.screen.Width, GAME.screen.Height, "DENUO - A Roguelike Project");     // INICIALIZAÇÃO DA JANELA (INIT-WINDOW)
    InitAudioDevice();
    SetTargetFPS(60);               // Set our game to run at 60 frames-per-second
    SetExitKey(KEY_NULL);           // Retira o ESC como tecla de fechar o jogo

    // Ouro e niveis da arvore voltam do disco. Os stats que saem desses niveis
    // (attackPower, defense, speed) sao remontados mais abaixo, junto dos
    // ganhos por nivel.
    loadSaveState();

    // O jogo inteiro e desenhado nesta textura de 1280x720, que depois e
    // esticada para o tamanho da janela. E o que deixa a tela cheia funcionar
    // sem mexer em nada: camera, botoes e cliques seguem todos em coordenada
    // de 1280x720, independente do tamanho real da janela.
    RenderTexture2D screenTarget = LoadRenderTexture(GAME.screen.Width, GAME.screen.Height);
    SetTextureFilter(screenTarget.texture, TEXTURE_FILTER_BILINEAR);

    Music menuMusic = LoadMusicStream("resources/audio/menuMusic.ogg");
    Music gameMusic = LoadMusicStream("resources/audio/gameMusic.ogg");
    menuMusic.looping = true;
    gameMusic.looping = true;
    int musicVolume = 15;          // padrao de quem nunca abriu as configuracoes
    bool fullscreenEnabled = false;
    // Muitos orbes como padrao: e o visual melhor. Quem sentir queda de fps
    // troca para o orbe unico nas configuracoes.
    XpOrbMode xpOrbMode = XP_ORBS_MANY;
    loadSettings(musicVolume, fullscreenEnabled, xpOrbMode);

    // Quem fechou o jogo em tela cheia reabre em tela cheia.
    if (fullscreenEnabled && !IsWindowFullscreen()) {
        const int monitor = GetCurrentMonitor();
        SetWindowSize(GetMonitorWidth(monitor), GetMonitorHeight(monitor));
        ToggleFullscreen();
    }
    SetMusicVolume(menuMusic, musicVolume / 100.0f);
    SetMusicVolume(gameMusic, musicVolume / 100.0f);
    PlayMusicStream(menuMusic);

    //-------------------------------------------------------------------------------------
    //Sprites Generation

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

    //
    //--------------------------------------------------------------------------------------

    //-------------------------------------------------------------------------------------
    // variables
    Texture2D background = LoadTexture("resources/backgrounds/grassBackground.png");
    Texture2D menuBackground = LoadTexture("resources/backgrounds/menuBackground.png");
    Texture2D skillTreeBackground = LoadTexture("resources/backgrounds/skillTreeBackground.png");
    Texture2D defenseStatsIcon = LoadTexture("resources/statusImages/defenseStats.png");
    Texture2D skullIcon = LoadTexture("resources/statusImages/skull.png");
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

    // Entrega as texturas ao worldGeneration. Precisa vir antes de gerar o
    // mundo: o tamanho de cada prop sai da proporcao do sprite.
    setPropSprites(propSprites);
    Image playerImage = LoadImage("resources/sprites/player/kitsune/Run.png");
    ImageColorReplace(&playerImage, WHITE, BLANK);
    UnloadImage(playerImage);
    Image enemyImage = LoadImage("resources/sprites/enemy/zombie/Walk.png");
    ImageColorReplace(&enemyImage, WHITE, BLANK);
    Texture2D enemyZombie = LoadTextureFromImage(enemyImage);
    UnloadImage(enemyImage);
    SetTextureWrap(background, TEXTURE_WRAP_REPEAT);
    Camera2D camera = {0};

    camera.target = (Vector2){player.body.position.x, player.body.position.y};
    camera.offset = GAME.screen.Center;
    camera.rotation = 0.0f;
    camera.zoom = 1.0f;

    float frameDuration = 0.1f;
    // O contador global de frame dos inimigos saiu daqui: agora cada Enemy tem
    // o seu walkFrame, porque as planilhas tem 8, 10 e 12 frames e um contador
    // unico nunca batia para todos.

    // attackDistance virou triggerRange/hitRange em getAttackProfile(): cada
    // tipo de inimigo tem o seu alcance.
    const float enemyAttackIdleTime = 0.20f;
    // enemyDeathHoldTime virou getEnemyDeathHoldTime(type): o lobo some mais
    // rapido que os outros, porque ele desvanece em vez de cair.
    const float playerDeathFrameDuration = 0.15f; // morte do player: mais lenta que os 0,1s do resto
    const float impactFrameDuration = 0.04f;      // faisca: 4 frames em ~0,16s (tem que ser rapida)
    const float impactSize = 32.0f;               // 16px da planilha desenhados em 32 (dobro exato)
    const float dashTrailFrameDuration = 0.035f;  // 8 frames em ~0,28s
    const float dashTrailSize = 110.0f;           // um pouco maior que o player (96)
    const float dashBarWidth = 34.0f;             // barrinha de dash acima da cabeca
    const float dashBarHeight = 4.0f;
    const float dashBarOffsetY = 46.0f;           // altura acima do centro do player
    const float gameOverDelay = 2.0f;             // tempo travado no ultimo frame antes do menu
    const float slowMotionStart = 0.35f;          // velocidade do mundo no instante da morte
    const float slowMotionDuration = 2.0f;        // tempo ate o mundo congelar de vez
    const float gameOverFadeDuration = 0.5f;      // duracao do escurecimento da tela
    // ---- ouro ----
    const float goldBaseDropChance = 0.40f;       // 40% dos inimigos dropam
    const int goldBaseMinValue = 1;               // quantidade minima dropada
    const int goldBaseMaxValue = 3;               // quantidade maxima dropada
    const float goldDropChancePerLevel = 0.10f;   // skill futura: +10 pontos percentuais por nivel
    const int goldValuePerLevel = 1;              // skill futura: +1 no minimo e no maximo
    const float goldMagnetRadius = 90.0f;         // distancia em que o ouro comeca a ser puxado
    const float goldPickupRadius = 16.0f;         // distancia em que o ouro e coletado
    const float goldPullSpeedStart = 60.0f;       // px/s no inicio da atracao
    const float goldPullAcceleration = 900.0f;    // px/s^2 enquanto esta sendo puxado
    const float goldSize = 20.0f;                 // PLACEHOLDER: lado do quadrado amarelo
    // ---- experiencia ----
    const float xpMagnetRadius = 130.0f;          // ima maior que o do ouro: xp e o recurso principal
    const float xpPickupRadius = 18.0f;
    const float xpPullSpeedStart = 80.0f;
    const float xpPullAcceleration = 1100.0f;     // puxa mais forte que o ouro
    const float xpOrbSize = 7.0f;                 // PLACEHOLDER: lado do quadradinho ciano
    const int xpOrbsPerDropCap = 12;              // teto de orbes por inimigo no modo "muitos"
    const int xpOrbsActiveCap = 400;              // teto global: acima disso o drop vira orbe unico
    const float levelUpFrameDuration = 0.07f;     // 8 frames em ~0,56s
    const float levelUpEffectSize = 128.0f;       // os 32px da planilha ampliados ao tamanho do player

    const float axePickupRadius = 32.0f;
    const float axeAttackRange = 78.0f;
    const float axeAttackCooldown = 0.45f;
    const float axeSwingDuration = 0.18f;
    const float axeAttackAngle = 75.0f;           // alcance lateral de +/- 75 graus
    const int axeAttackDamage = 30;
    float gameOverFadeTimer = 0.0f;
    const Rectangle gameOverWindow = { 440.0f, 230.0f, 400.0f, 260.0f };
    const Rectangle gameOverMenuButton = { 490.0f, 390.0f, 300.0f, 55.0f };
    // Os cinco botoes do menu, empilhados a partir de um ponto so: mexendo no
    // menuButtonTop ou no menuButtonStep a pilha inteira se reajusta.
    const float menuButtonTop = GAME.screen.Center.y - 90.0f;
    const float menuButtonStep = 80.0f;
    const float menuButtonW = 240.0f;
    const float menuButtonH = 60.0f;

    const Rectangle startButton = {
        GAME.screen.Center.x - menuButtonW / 2.0f,
        menuButtonTop, menuButtonW, menuButtonH
    };
    const Rectangle statusTreeButton = {
        GAME.screen.Center.x - menuButtonW / 2.0f,
        menuButtonTop + menuButtonStep, menuButtonW, menuButtonH
    };
    const Rectangle instructionsButton = {
        GAME.screen.Center.x - menuButtonW / 2.0f,
        menuButtonTop + menuButtonStep * 2, menuButtonW, menuButtonH
    };
    const Rectangle statusTreeBackButton = { 20.0f, 20.0f, 140.0f, 45.0f };
    const Rectangle menuSettingsButton = {
        GAME.screen.Center.x - menuButtonW / 2.0f,
        menuButtonTop + menuButtonStep * 3, menuButtonW, menuButtonH
    };
    const Rectangle quitButton = {
        GAME.screen.Center.x - menuButtonW / 2.0f,
        menuButtonTop + menuButtonStep * 4, menuButtonW, menuButtonH
    };

    // ---- TELA DE INSTRUCOES ----
    const Rectangle instructionsPanel = { 220.0f, 60.0f, 840.0f, 600.0f };
    const Rectangle instructionsBackButton = { 490.0f, 585.0f, 300.0f, 50.0f };

    bool quitRequested = false;   // botao SAIR: encerra o loop no fim do frame

    // ---------------- CONTEUDO DAS INSTRUCOES ----------------
    // Dividido em paginas: antes era tudo empilhado numa tela so, e as ultimas
    // linhas acabavam escondidas atras do botao VOLTAR. Com paginas, cada tema
    // cabe com folga e da para acrescentar texto sem quebrar o layout de novo.
    //
    // Quebradas na mao: o DrawText da raylib nao quebra linha sozinho, e a
    // fonte padrao e larga. Mantenha cada linha abaixo de ~50 caracteres.
    struct InstructionLine {
        const char* key;    // nullptr = linha corrida, sem coluna
        const char* text;
    };

    struct InstructionPage {
        const char* title;
        const InstructionLine* lines;
        int lineCount;
    };

    static const InstructionLine controlLines[] = {
        { "WASD",            "Mover o personagem" },
        { "Mouse",           "Mirar" },
        { "Clique esquerdo", "Atirar (pode segurar)" },
        { "Clique direito",  "Machado (depois de pegar)" },
        { "ESPACO",          "Dash (atravessa ataques sem dano)" },
        { "M",               "Mapa" },
        { "ESC",             "Pausar" },
        { "F1",              "Modo debug" },
        { "F2",              "Trocar a aparencia do personagem" }
    };

    static const InstructionLine howToPlayLines[] = {
        { nullptr, "Derrote inimigos para coletar ouro. O ouro NAO" },
        { nullptr, "se perde ao morrer: gaste na arvore de status" },
        { nullptr, "para comecar a proxima run mais forte." },
        { nullptr, "" },
        { nullptr, "Lobos derrapam antes de saltar. Essa freada e o" },
        { nullptr, "aviso: use o dash para atravessar o bote." },
        { nullptr, "" },
        { nullptr, "A cada 100 zumbis mortos nasce um minotauro." },
        { nullptr, "O primeiro deles larga o machado." }
    };

    static const InstructionLine progressionLines[] = {
        { nullptr, "Todo inimigo morto larga orbes azuis de" },
        { nullptr, "experiencia. Chegue perto para atrair e coletar." },
        { nullptr, "" },
        { nullptr, "Ao encher a barra da base da tela voce sobe de" },
        { nullptr, "nivel e escolhe UMA de tres melhorias. Elas valem" },
        { nullptr, "so para a run atual e somem quando ela acaba." },
        { nullptr, "" },
        { nullptr, "O que nao se perde e o ouro e a arvore de status:" },
        { nullptr, "essa progressao fica salva entre as runs." }
    };

    const InstructionPage instructionPages[] = {
        { "CONTROLES",  controlLines,     9 },
        { "COMO JOGAR", howToPlayLines,   9 },
        { "PROGRESSAO", progressionLines, 9 }
    };
    const int instructionPageCount = 3;
    int instructionPage = 0;   // pagina aberta no momento

    // Setas de troca de pagina, ladeando o indicador "1/3".
    const Rectangle instructionsPrevButton = { 420.0f, 585.0f, 50.0f, 50.0f };
    const Rectangle instructionsNextButton = { 810.0f, 585.0f, 50.0f, 50.0f };
    // De onde a tela de configuracoes foi aberta: e para ca que o VOLTAR e o ESC
    // devolvem o jogador. Evita precisar de um estado separado so para o menu.
    GameState settingsReturnState = PAUSED;
    const Vector2 statusTreeCenter = { 700.0f, 430.0f };
    const Vector2 attackNodes[] = {
        { 650.0f, 310.0f }, { 570.0f, 240.0f }, { 480.0f, 170.0f }
    };
    const Vector2 defenseNodes[] = {
        { 600.0f, 390.0f }, { 500.0f, 340.0f }, { 390.0f, 270.0f }
    };
    const Vector2 movementNodes[] = {
        { 800.0f, 390.0f }, { 900.0f, 340.0f }, { 1010.0f, 270.0f }
    };
    const Vector2 weaponsNodes[] = {
        { 760.0f, 300.0f }, { 830.0f, 230.0f }, { 920.0f, 170.0f }
    };
    // Ramo do ouro: sobe reto pelo meio, entre o de ataque e o de armas.
    // No 1 = chance de dropar, no 2 = quantidade, no 3 = os dois.
    const Vector2 goldNodes[] = {
        { 700.0f, 270.0f }, { 700.0f, 180.0f }, { 700.0f, 90.0f }
    };
    const float statusNodeRadius = 12.0f;
    const int statusUpgradeCosts[] = { 10, 20, 30 };
    const int goldUpgradeCosts[] = { 5, 15, 25 };   // mais baratos que os outros ramos

    // Ganho de cada nivel. Estao nomeados porque as descricoes do tooltip leem
    // daqui: mudando o balanceamento, o texto muda junto sozinho.
    const int attackPowerPerLevel = 5;
    const int defensePerLevel = 5;
    const int speedPerLevel = 1;

    const SkillValues skillValues = {
        .attackPerLevel = attackPowerPerLevel,
        .defensePerLevel = defensePerLevel,
        .speedPerLevel = speedPerLevel,
        .goldChancePerLevel = (int)(goldDropChancePerLevel * 100.0f),
        .goldAmountPerLevel = goldValuePerLevel
    };

    // ---------------- STATS QUE SAEM DOS NIVEIS SALVOS ----------------
    // Os niveis vieram do save la em cima, mas o ganho de cada nivel so existe
    // aqui. Remontar em vez de salvar o valor pronto faz com que mudar o
    // balanceamento reajuste quem ja tinha save.
    //
    // A base sai de um Players recem-criado, e nao de numeros repetidos aqui,
    // para nao sair de sincronia com os valores padrao do struct.
    auto applySkillLevels = [&]() {
        const Players playerDefaults;

        player.attackPower = playerDefaults.attackPower + player.attackLevel * attackPowerPerLevel;
        player.defense     = playerDefaults.defense     + player.defenseLevel * defensePerLevel;
        player.speed       = playerDefaults.speed       + player.movementLevel * speedPerLevel;
        player.body.speed  = (float)player.speed;
    };
    applySkillLevels();

    // Zera o progresso permanente e apaga o save do disco.
    float saveResetMessageTimer = 0.0f;   // tempo restante do aviso na tela

    auto resetSaveState = [&]() {
        GAME.gold = 0;
        player.attackLevel = 0;
        player.defenseLevel = 0;
        player.movementLevel = 0;
        player.goldLevel = 0;
        player.goldDropLevel = 0;
        player.goldAmountLevel = 0;
        applySkillLevels();   // devolve attackPower, defense e speed para a base

        if (FileExists(saveFilePath))
            remove(saveFilePath);

        saveResetMessageTimer = 2.5f;
    };

    // ---------------- TELA DE MELHORIA DE NIVEL ----------------
    // Tres cartas lado a lado, centralizadas nos 1280x720.
    const Rectangle levelUpCards[3] = {
        { 160.0f, 200.0f, 300.0f, 300.0f },
        { 490.0f, 200.0f, 300.0f, 300.0f },
        { 820.0f, 200.0f, 300.0f, 300.0f }
    };

    // Fica abaixo das cartas e so responde depois que uma delas e marcada.
    const Rectangle levelUpConfirmButton = { 490.0f, 538.0f, 300.0f, 54.0f };

    // Sorteia 3 melhorias DISTINTAS entre as disponiveis e abre a tela. Nao
    // mexe no worldTimeScale: o congelamento vem do proprio gameState, que e
    // como a pausa ja funciona.
    auto openLevelUpScreen = [&]() {
        int pool[UPGRADE_COUNT];
        int poolSize = 0;

        for (int id = 0; id < UPGRADE_COUNT; id++) {
            if (isUpgradeAvailable(id))
                pool[poolSize++] = id;
        }

        for (int slot = 0; slot < 3; slot++) {
            // As tres melhorias sem teto garantem poolSize >= 3. A guarda fica
            // de pe mesmo assim: se um dia alguem puser teto nelas, a tela
            // mostra menos cartas em vez de ler lixo do vetor.
            if (poolSize == 0) {
                GAME.levelUpChoices[slot] = -1;
                continue;
            }

            uniform_int_distribution<int> ranPick(0, poolSize - 1);
            const int picked = ranPick(gen);

            GAME.levelUpChoices[slot] = pool[picked];
            pool[picked] = pool[--poolSize];   // tira do pool: nao repete carta
        }

        GAME.levelUpSelected = -1;   // cada tela comeca sem nada marcado
        GAME.gameState = LEVEL_UP;
    };

    const float skillTreeZoom = 1.6f;
    Vector2 skillTreePan = { 0.0f, 0.0f };
    Vector2 skillTreeDragStart = { 0.0f, 0.0f };
    Vector2 skillTreePanStart = { 0.0f, 0.0f };
    bool skillTreeDragging = false;
    bool skillTreeDidDrag = false;

    auto skillTreeToScreen = [&](Vector2 point) {
        return Vector2{
            GAME.screen.Center.x + (point.x - statusTreeCenter.x) * skillTreeZoom + skillTreePan.x,
            GAME.screen.Center.y + (point.y - statusTreeCenter.y) * skillTreeZoom + skillTreePan.y
        };
    };
    auto clampSkillTreePan = [&]() {
        float scaledWidth = skillTreeBackground.width * skillTreeZoom;
        float scaledHeight = skillTreeBackground.height * skillTreeZoom;
        float baseLeft = GAME.screen.Center.x - statusTreeCenter.x * skillTreeZoom;
        float baseTop = GAME.screen.Center.y - statusTreeCenter.y * skillTreeZoom;
        float minPanX = GAME.screen.Width - scaledWidth - baseLeft;
        float maxPanX = -baseLeft;
        float minPanY = GAME.screen.Height - scaledHeight - baseTop;
        float maxPanY = -baseTop;
        skillTreePan.x = Clamp(skillTreePan.x, minPanX, maxPanX);
        skillTreePan.y = Clamp(skillTreePan.y, minPanY, maxPanY);
    };
    const Rectangle pauseWindow = { 440.0f, 150.0f, 400.0f, 420.0f };
    const Rectangle resumeButton = { 490.0f, 260.0f, 300.0f, 55.0f };
    const Rectangle restartButton = { 490.0f, 330.0f, 300.0f, 55.0f };
    const Rectangle menuButton = { 490.0f, 400.0f, 300.0f, 55.0f };
    const Rectangle settingsButton = { 490.0f, 470.0f, 300.0f, 55.0f };
    const Rectangle settingsBackButton = { 490.0f, 500.0f, 300.0f, 55.0f };
    const Rectangle musicSlider = { 500.0f, 330.0f, 280.0f, 8.0f };
    const Rectangle musicSliderHitArea = { 475.0f, 300.0f, 330.0f, 70.0f };

    // Caixa de "Tela Cheia". A area clicavel inclui o texto ao lado, porque
    // acertar um quadradinho de 26px com o mouse e chato.
    const Rectangle fullscreenBox = { 500.0f, 408.0f, 26.0f, 26.0f };
    const Rectangle fullscreenHitArea = { 495.0f, 403.0f, 290.0f, 36.0f };

    // Caixa de "orbes de xp divididos". Marcada = muitos orbes de 1 xp;
    // desmarcada = um orbe so com o valor inteiro, que pesa bem menos quando
    // a tela enche de inimigo.
    const Rectangle xpOrbModeBox = { 500.0f, 448.0f, 26.0f, 26.0f };
    const Rectangle xpOrbModeHitArea = { 495.0f, 443.0f, 290.0f, 36.0f };

    player.body.collider.size =     { 32.0f, 64.0f };
    player.body.collider.offset =   { 0.0f, 24.0f };

    // Fila de desenho ordenada por Y, remontada todo frame. Declarada aqui fora
    // para reaproveitar a memoria em vez de alocar 60 vezes por segundo.
    vector<DrawItem> drawOrder;

    // O desenho do inimigo e o do player viraram lambdas porque a ordenacao por
    // Y precisa chamar os dois intercalados com os props, em ordem variavel.
    auto drawEnemySprite = [&](int index) {
        Enemy& enemy = GAME.enemies[index];
        EnemySprites& sprites = getEnemySprites(enemy.type);
        Texture2D enemyTexture = sprites.walk;

        // walkFrame agora e de cada inimigo: cada planilha anda na sua propria
        // contagem, e eles deixam de andar todos em sincronia.
        int currentFrame = enemy.walkFrame % sprites.walkFrames;
        Color tint = enemy.hitFlashTimer > 0.0f ? RED : WHITE;

        if (enemy.enemyState == EnemyState::DYING) {
            enemyTexture = sprites.dead;
            currentFrame = enemy.deathFrame;

            // Quem nao tem planilha de morte propria (o lobo, por enquanto)
            // congela num frame parado e some em fade.
            if (sprites.deadFrames <= 1)
                tint = Fade(tint,
                    1.0f - Clamp(enemy.deathHoldTimer / getEnemyDeathHoldTime(enemy.type),
                        0.0f, 1.0f));
        } else if (enemy.enemyState == EnemyState::ATTACKING) {
            enemyTexture = sprites.attack;
            currentFrame = enemy.attackFrame;
        } else if (enemy.enemyState == EnemyState::IDLE || !enemy.movedThisFrame) {
            // Tambem cai aqui quem ESTA em ROAMING/SEARCHING mas nao saiu do
            // lugar neste frame (espremido contra uma arvore, por exemplo).
            // Sem isso ele corre parado.
            enemyTexture = sprites.idle;
            currentFrame = enemy.walkFrame % sprites.idleFrames;
        }

        Rectangle enemySource = { currentFrame * 128.0f, 0.0f, 128.0f, 128.0f };

        if (enemy.facingLeft)
            enemySource.width = -enemySource.width;

        const float spriteSize =
            (enemy.type == ZOMBIE || enemy.type == WOLF) ? 96.0f : 128.0f;
        Rectangle enemyDestination = {
            enemy.body.position.x - spriteSize / 2.0f,
            enemy.body.position.y - spriteSize / 2.0f,
            spriteSize,
            spriteSize
        };

        DrawTexturePro(enemyTexture, enemySource, enemyDestination,
            (Vector2){ 0.0f, 0.0f }, 0.0f, tint);

        if (GAME.debugModeON && enemy.enemyState != EnemyState::DYING)
            DrawRectangleLinesEx(getHitbox(enemy.body.position, enemy.body.collider),
                1.0f, ORANGE);
    };

    auto drawPlayerSprite = [&]() {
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

        // Brilho de level up, por cima do player. Os 32px da planilha sao
        // ampliados ao tamanho do sprite do player, senao o efeito ficaria
        // perdido no meio dele.
        if (GAME.levelUpEffectPlaying) {
            DrawTexturePro(
                effectsSprites.levelUp,
                (Rectangle){ GAME.levelUpEffectFrame * 32.0f, 0.0f, 32.0f, 32.0f },
                (Rectangle){ player.body.position.x, player.body.position.y,
                             levelUpEffectSize, levelUpEffectSize },
                (Vector2){ levelUpEffectSize / 2.0f, levelUpEffectSize / 2.0f },
                0.0f,
                WHITE
            );
        }

        if (GAME.debugModeON) {
            DrawRectangleLinesEx(getHitbox(player.body.position, player.body.collider), 2.0f, ORANGE);
            DrawLine(player.body.position.x, player.body.position.y - 60,
                    player.body.position.x, player.body.position.y + 60, GREEN);
        }
    };

    auto startGame = [&]() {
        unsigned int seed = (unsigned int)time(nullptr);
        SetRandomSeed(seed);
        gen.seed(seed);
        GAME.seed = seed;
        printSeedDebug(GAME.seed);

        GAME.projectiles.clear();
        GAME.goldDrops.clear();
        GAME.axeDrops.clear();
        GAME.impacts.clear();        // senao a run nova comeca com efeitos da anterior
        GAME.dashTrails.clear();
        GAME.afterimages.clear();
        GAME.axeOwned = false;
        GAME.axeDropped = false;
        GAME.axeCooldownTimer = 0.0f;
        GAME.axeSwingTimer = 0.0f;
        GAME.axeSwingDirection = { 1.0f, 0.0f };
        GAME.runGold = 0;
        GAME.normalZombiesKilled = 0;
        GAME.bossesSpawned = 0;

        // ---------------- RESET DA PROGRESSAO DA RUN ----------------
        // Toda run comeca no nivel 1, sem xp e sem nenhuma melhoria de nivel.
        GAME.xpOrbs.clear();
        GAME.playerLevel = 1;
        GAME.runXp = 0;
        GAME.pendingLevelUps = 0;
        GAME.levelUpEffectPlaying = false;
        GAME.levelUpEffectFrame = 0;
        GAME.levelUpEffectTimer = 0.0f;

        for (int id = 0; id < UPGRADE_COUNT; id++)
            GAME.upgradeTaken[id] = 0;

        // Ataque, defesa e velocidade voltam a ser SO o que a loja comprou: o
        // applySkillLevels recalcula a partir dos niveis salvos, apagando
        // qualquer ganho de nivel da run anterior.
        applySkillLevels();

        // Os demais nao passam pela loja, entao voltam ao valor de fabrica do
        // struct - tirado de um Players novo em vez de numeros repetidos aqui,
        // para nao sair de sincronia se os padroes mudarem.
        const Players playerDefaults;
        player.maxHealthPoints  = playerDefaults.maxHealthPoints;
        player.attackDelay      = playerDefaults.attackDelay;
        player.dashCooldown     = playerDefaults.dashCooldown;
        player.projectileCount  = playerDefaults.projectileCount;
        player.projectilePierce = playerDefaults.projectilePierce;
        player.dashDamage       = playerDefaults.dashDamage;
        player.lifeSteal        = playerDefaults.lifeSteal;
        player.magnetScale      = playerDefaults.magnetScale;

        // Depois do reset acima, senao a vida cheia seria a da run passada.
        player.healthPoints = player.maxHealthPoints;
        player.body.speed = (float)player.speed;
        player.body.position = GAME.world.Center;
        player.facingLeft = false;
        player.attackTimer = 0.0f;         // sem cooldown herdado da run passada
        player.dashTimer = 0.0f;
        player.dashCooldownTimer = 0.0f;
        player.invulnerableTimer = 0.0f;   // senao a run nova comeca imune
        player.hitFlashTimer = 0.0f;
        player.afterimageDistance = 0.0f;
        player.dashBarFade = 0.0f;
        player.deathTimer = 0.0f;
        player.deathHoldTimer = 0.0f;
        setPlayerAnimation(PLAYER_IDLE);
        player.currentFrame = 0;
        player.frameTimer = 0.0f;
        GAME.worldTimeScale = 1.0f;
        gameOverFadeTimer = 0.0f;

        WorldGenConfig worldConfig;
        worldConfig.tileSize         = GAME.TILE;
        worldConfig.mapWidthInTiles  = GAME.MAP_W;
        worldConfig.mapHeightInTiles = GAME.MAP_H;
        worldConfig.playerSpawn      = GAME.world.Center;

        generateWorld(worldProps, tiles, worldConfig, seed);

        GAME.enemies.clear();
        createEnemies(GAME.enemies, enemiesAmount);

        StopMusicStream(menuMusic);
        PlayMusicStream(gameMusic);
        GAME.gameState = PLAYING;
    };

    //--------------------------------------------------------------------------------------

    // Main game loop
    while (!WindowShouldClose() && !quitRequested) {

        // Update
        //----------------------------------------------------------------------------------
        // Update your variables here

        // ---------------- ESCALA DA JANELA (LETTERBOX) ----------------
        // Fator que leva os 1280x720 do jogo ao tamanho atual da janela. O
        // fminf mantem a proporcao: o que sobra vira barra preta, em vez de
        // esticar a imagem ou revelar mundo que nao deveria aparecer.
        const float viewScale = fminf(
            (float)GetScreenWidth()  / (float)GAME.screen.Width,
            (float)GetScreenHeight() / (float)GAME.screen.Height);
        const float viewOffsetX =
            (GetScreenWidth()  - GAME.screen.Width  * viewScale) * 0.5f;
        const float viewOffsetY =
            (GetScreenHeight() - GAME.screen.Height * viewScale) * 0.5f;

        // Desfaz essa escala no mouse. E o que faz o GetMousePosition() do
        // resto do frame continuar devolvendo coordenada de 1280x720, e por
        // isso nenhum dos botoes precisou ser mexido.
        // Precisa vir aqui no topo: o primeiro GetMousePosition() do frame
        // acontece logo abaixo, na checagem dos botoes do menu.
        SetMouseOffset((int)-viewOffsetX, (int)-viewOffsetY);
        SetMouseScale(1.0f / viewScale, 1.0f / viewScale);

        // Estado em que o frame COMECOU. Toda checagem de clique abaixo usa isto,
        // e nao o GAME.gameState atual.
        //
        // Sem isso, um clique que troca de tela e lido de novo pela tela nova no
        // mesmo frame: o botao CONFIGURACOES do menu (y 490-550) fica em cima do
        // botao VOLTAR da tela de configuracoes (y 500-555), entao o mesmo clique
        // abria a tela e ja saia dela, salvando o settings.txt no caminho.
        const GameState frameState = GAME.gameState;

        if (frameState == MENU) {
            if (IsMouseButtonPressed(MOUSE_BUTTON_LEFT) &&
                 CheckCollisionPointRec(GetMousePosition(), startButton)) {
                startGame();
            }

            if (IsMouseButtonPressed(MOUSE_BUTTON_LEFT) &&
                CheckCollisionPointRec(GetMousePosition(), statusTreeButton)) {
                GAME.gameState = STATUS_TREE;
            }

            if (IsMouseButtonPressed(MOUSE_BUTTON_LEFT) &&
                CheckCollisionPointRec(GetMousePosition(), instructionsButton)) {
                instructionPage = 0;   // sempre abre na primeira pagina
                GAME.gameState = INSTRUCTIONS;
            }

            if (IsMouseButtonPressed(MOUSE_BUTTON_LEFT) &&
                CheckCollisionPointRec(GetMousePosition(), menuSettingsButton)) {
                settingsReturnState = MENU;
                GAME.gameState = SETTINGS;
            }

            // Nao fecha a janela aqui no meio do frame: levanta a bandeira e
            // deixa o loop terminar, para a limpeza no fim da main (UnloadTexture,
            // saveGame, CloseAudioDevice) rodar como deve.
            if (IsMouseButtonPressed(MOUSE_BUTTON_LEFT) &&
                CheckCollisionPointRec(GetMousePosition(), quitButton)) {
                quitRequested = true;
            }

            // CTRL+F12 apaga o save. So no menu principal: no meio de uma run
            // isso tiraria os upgrades que a partida esta usando. O CTRL junto
            // evita perder tudo num F12 sem querer.
            if (IsKeyPressed(KEY_F12) &&
                (IsKeyDown(KEY_LEFT_CONTROL) || IsKeyDown(KEY_RIGHT_CONTROL))) {
                resetSaveState();
            }
        }

        if (saveResetMessageTimer > 0.0f)
            saveResetMessageTimer -= GetFrameTime();   // aviso roda em tempo real

        if (frameState == INSTRUCTIONS) {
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
                instructionPage =
                    (instructionPage + pageStep + instructionPageCount) % instructionPageCount;
            }
        }

        if (frameState == STATUS_TREE) {
            Vector2 keyboardPan = { 0.0f, 0.0f };
            if (IsKeyDown(KEY_A))
                keyboardPan.x += 1.0f;
            if (IsKeyDown(KEY_D))
                keyboardPan.x -= 1.0f;
            if (IsKeyDown(KEY_W))
                keyboardPan.y += 1.0f;
            if (IsKeyDown(KEY_S))
                keyboardPan.y -= 1.0f;
            skillTreePan = Vector2Add(
                skillTreePan,
                Vector2Scale(keyboardPan, 500.0f * GetFrameTime())
            );
            clampSkillTreePan();

            if (IsMouseButtonPressed(MOUSE_BUTTON_LEFT) &&
                CheckCollisionPointRec(GetMousePosition(), statusTreeBackButton)) {
                GAME.gameState = MENU;
                skillTreeDragging = false;
                skillTreeDidDrag = false;
            } else if (IsMouseButtonPressed(MOUSE_BUTTON_LEFT)) {
                skillTreeDragging = true;
                skillTreeDidDrag = false;
                skillTreeDragStart = GetMousePosition();
                skillTreePanStart = skillTreePan;
            }

            if (skillTreeDragging && IsMouseButtonDown(MOUSE_BUTTON_LEFT)) {
                Vector2 mousePosition = GetMousePosition();
                Vector2 dragDistance = Vector2Subtract(mousePosition, skillTreeDragStart);
                if (Vector2Length(dragDistance) > 5.0f)
                    skillTreeDidDrag = true;

                skillTreePan = Vector2Add(skillTreePanStart, dragDistance);
                clampSkillTreePan();
            }

            if (skillTreeDragging && IsMouseButtonReleased(MOUSE_BUTTON_LEFT)) {
                if (!skillTreeDidDrag) {
                    Vector2 mousePosition = GetMousePosition();

                    // Marca se saiu compra neste clique, para gravar uma vez so
                    // no fim do laco em vez de uma vez por ramo.
                    bool boughtSomething = false;

                    for (int i = 0; i < 3; i++) {
                        Vector2 attackNode = skillTreeToScreen(attackNodes[i]);
                        Vector2 defenseNode = skillTreeToScreen(defenseNodes[i]);
                        Vector2 movementNode = skillTreeToScreen(movementNodes[i]);
                        Vector2 goldNode = skillTreeToScreen(goldNodes[i]);
                        float nodeRadius = statusNodeRadius * skillTreeZoom;

                        if (i == player.attackLevel &&
                            CheckCollisionPointCircle(mousePosition, attackNode, nodeRadius) &&
                            GAME.gold >= statusUpgradeCosts[i]) {
                            GAME.gold -= statusUpgradeCosts[i];
                            player.attackPower += attackPowerPerLevel;
                            player.attackLevel++;
                            boughtSomething = true;
                        }

                        if (i == player.defenseLevel &&
                            CheckCollisionPointCircle(mousePosition, defenseNode, nodeRadius) &&
                            GAME.gold >= statusUpgradeCosts[i]) {
                            GAME.gold -= statusUpgradeCosts[i];
                            player.defense += defensePerLevel;
                            player.defenseLevel++;
                            boughtSomething = true;
                        }

                        if (i == player.movementLevel &&
                            CheckCollisionPointCircle(mousePosition, movementNode, nodeRadius) &&
                            GAME.gold >= statusUpgradeCosts[i]) {
                            GAME.gold -= statusUpgradeCosts[i];
                            player.speed += speedPerLevel;
                            player.body.speed = (float)player.speed;  // e o corpo que anda
                            player.movementLevel++;
                            boughtSomething = true;
                        }

                        if (i == player.goldLevel &&
                            CheckCollisionPointCircle(mousePosition, goldNode, nodeRadius) &&
                            GAME.gold >= goldUpgradeCosts[i]) {
                            GAME.gold -= goldUpgradeCosts[i];

                            if (i == 0 || i == 2) player.goldDropLevel++;    // chance
                            if (i == 1 || i == 2) player.goldAmountLevel++;  // quantidade

                            player.goldLevel++;
                            boughtSomething = true;
                        }
                    }

                    // Grava na hora da compra. Sem isso o progresso so ia para o
                    // disco no fechamento, e um crash levava junto todo o ouro
                    // gasto. Compra e raro, entao escrever direto nao pesa.
                    if (boughtSomething)
                        saveGame();
                }
                skillTreeDragging = false;
            }
        }
        if (IsKeyPressed(KEY_F1)) GAME.debugModeON = (GAME.debugModeON + 1) % 2;
        // a skin nao muda depois que o player morre: a animacao de morte tem que
        // terminar na mesma skin em que a run foi jogada
        if (IsKeyPressed(KEY_F2) &&
            GAME.gameState != PLAYER_DYING && GAME.gameState != GAME_OVER)
            player.skin = (PlayerSkin)((player.skin + 1) % 3);

        if (frameState == PAUSED &&
            IsMouseButtonPressed(MOUSE_BUTTON_LEFT)) {
            Vector2 mousePosition = GetMousePosition();

            if (CheckCollisionPointRec(mousePosition, resumeButton)) {
                GAME.gameState = PLAYING;
            } else if (CheckCollisionPointRec(mousePosition, restartButton)) {
                saveGame();   // abandonar a run tambem a encerra: grava antes de zerar
                startGame();
            } else if (CheckCollisionPointRec(mousePosition, menuButton)) {
                StopMusicStream(gameMusic);
                PlayMusicStream(menuMusic);
                GAME.gameState = MENU;
                saveGame();   // idem: sair para o menu encerra a run
            } else if (CheckCollisionPointRec(mousePosition, settingsButton)) {
                settingsReturnState = PAUSED;
                GAME.gameState = SETTINGS;
            }
        }

        if (frameState == SETTINGS &&
            IsMouseButtonPressed(MOUSE_BUTTON_LEFT) &&
            CheckCollisionPointRec(GetMousePosition(), settingsBackButton)) {
            saveSettings(musicVolume, fullscreenEnabled, xpOrbMode);
            GAME.gameState = settingsReturnState;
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
            fullscreenEnabled = !fullscreenEnabled;

            if (fullscreenEnabled && !IsWindowFullscreen()) {
                const int monitor = GetCurrentMonitor();
                SetWindowSize(GetMonitorWidth(monitor), GetMonitorHeight(monitor));
                ToggleFullscreen();
            } else if (!fullscreenEnabled && IsWindowFullscreen()) {
                ToggleFullscreen();
                SetWindowSize(GAME.screen.Width, GAME.screen.Height);
            }

            // grava na hora: se o jogo fechar pelo X, a escolha nao se perde
            saveSettings(musicVolume, fullscreenEnabled, xpOrbMode);
        }

        // ---- CAIXA DE ORBES DE XP ----
        // Muda so como o xp CAI; o total sorteado e o mesmo nos dois modos,
        // entao trocar no meio da run nao altera o balanceamento.
        if (frameState == SETTINGS &&
            IsMouseButtonPressed(MOUSE_BUTTON_LEFT) &&
            CheckCollisionPointRec(GetMousePosition(), xpOrbModeHitArea)) {
            xpOrbMode = (xpOrbMode == XP_ORBS_MANY) ? XP_ORBS_SINGLE : XP_ORBS_MANY;
            saveSettings(musicVolume, fullscreenEnabled, xpOrbMode);
        }

        if (frameState == SETTINGS &&
            IsMouseButtonDown(MOUSE_BUTTON_LEFT) &&
            CheckCollisionPointRec(GetMousePosition(), musicSliderHitArea)) {
            float sliderPosition = Clamp(
                (GetMousePosition().x - musicSlider.x) / musicSlider.width,
                0.0f,
                1.0f
            );
            musicVolume = (int)(roundf(sliderPosition * 20.0f) * 5.0f);
            SetMusicVolume(menuMusic, musicVolume / 100.0f);
            SetMusicVolume(gameMusic, musicVolume / 100.0f);
        }

        // Nas configuracoes, quem manda e a tela de tras: aberta pelo menu, quem
        // precisa continuar sendo alimentada e a musica do menu.
        bool onMenuMusic = GAME.gameState == MENU || GAME.gameState == STATUS_TREE ||
            GAME.gameState == INSTRUCTIONS ||
            (GAME.gameState == SETTINGS && settingsReturnState == MENU);

        if (onMenuMusic)
            UpdateMusicStream(menuMusic);
        else
            UpdateMusicStream(gameMusic);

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
            if (IsKeyPressed(KEY_SPACE) &&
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

                    for (Enemy& enemy : GAME.enemies) {
                        if (enemy.enemyState == EnemyState::DYING || enemy.hitByCurrentDash)
                            continue;

                        const Rectangle enemyBox =
                            getHitbox(enemy.body.position, enemy.body.collider);

                        if (CheckCollisionRecs(dashBox, enemyBox)) {
                            enemy.healthPoints -= player.dashDamage;
                            enemy.hitFlashTimer = 0.12f;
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

        if (IsKeyPressed(KEY_M))
            if (GAME.gameState == GameState::PLAYING) GAME.gameState = GameState::MAP;
            else if (GAME.gameState == MAP) GAME.gameState = GameState::PLAYING;
        if (IsKeyPressed(KEY_ESCAPE)) {
            if (GAME.gameState == STATUS_TREE)
                GAME.gameState = MENU;
            else if (GAME.gameState == INSTRUCTIONS)
                GAME.gameState = MENU;
            else if (GAME.gameState == PLAYING)
                GAME.gameState = PAUSED;
            else if (GAME.gameState == PAUSED)
                GAME.gameState = PLAYING;
            else if (GAME.gameState == SETTINGS) {
                saveSettings(musicVolume, fullscreenEnabled, xpOrbMode);
                GAME.gameState = settingsReturnState;
            }
            // LEVEL_UP nao aparece nesta cadeia de proposito: com a tela de
            // melhoria aberta o ESC nao faz nada, e o player e obrigado a
            // escolher antes de poder pausar de novo.
        }

        // ---------------- EFEITO DE LEVEL UP ----------------
        // Roda em TEMPO REAL e com o jogo seguindo normalmente: o player ainda
        // anda, atira e pode levar dano enquanto o brilho toca. So quando a
        // animacao acaba e que a tela de melhoria abre.
        if (GAME.levelUpEffectPlaying) {
            GAME.levelUpEffectTimer += GetFrameTime();

            if (GAME.levelUpEffectTimer >= levelUpFrameDuration) {
                GAME.levelUpEffectTimer -= levelUpFrameDuration;
                GAME.levelUpEffectFrame++;

                if (GAME.levelUpEffectFrame >= effectsSprites.levelUpFrames) {
                    GAME.levelUpEffectPlaying = false;
                    GAME.levelUpEffectFrame = 0;

                    // So abre se a run ainda estiver de pe. Morrer durante o
                    // brilho encerra a partida, e a tela de melhoria nao pode
                    // subir por cima do game over.
                    if (GAME.gameState == PLAYING && GAME.pendingLevelUps > 0)
                        openLevelUpScreen();
                }
            }
        }

        // ---------------- ESCOLHA DA MELHORIA ----------------
        // Dois passos: a carta so MARCA, e o botao de confirmar e quem aplica.
        // Da para trocar de ideia quantas vezes quiser antes de confirmar.
        if (frameState == LEVEL_UP && IsMouseButtonPressed(MOUSE_BUTTON_LEFT)) {
            const Vector2 cardCursor = GetMousePosition();

            for (int slot = 0; slot < 3; slot++) {
                if (GAME.levelUpChoices[slot] < 0)
                    continue;

                if (CheckCollisionPointRec(cardCursor, levelUpCards[slot])) {
                    GAME.levelUpSelected = slot;
                    break;
                }
            }

            // O botao so vale com uma carta marcada: sem isso, clicar nele
            // antes de escolher leria levelUpChoices[-1].
            if (GAME.levelUpSelected >= 0 &&
                CheckCollisionPointRec(cardCursor, levelUpConfirmButton)) {
                applyUpgrade(GAME.levelUpChoices[GAME.levelUpSelected]);
                GAME.pendingLevelUps--;

                // Dois niveis de uma vez: sorteia a proxima tela em vez de
                // devolver o player ao jogo com uma escolha ainda na fila.
                if (GAME.pendingLevelUps > 0) {
                    openLevelUpScreen();
                } else {
                    GAME.levelUpSelected = -1;
                    GAME.gameState = PLAYING;
                }
            }
        }

        camera.target = player.body.position;

        Vector2 visibleWorldTopLeft = GetScreenToWorld2D(
            (Vector2){0.0f, 0.0f},
            camera
        );
        Vector2 visibleWorldBottomRight = GetScreenToWorld2D(
            (Vector2){(float)GAME.screen.Width, (float)GAME.screen.Height},
            camera
        );
        Rectangle visibleWorld = {
            visibleWorldTopLeft.x,
            visibleWorldTopLeft.y,
            visibleWorldBottomRight.x - visibleWorldTopLeft.x,
            visibleWorldBottomRight.y - visibleWorldTopLeft.y
        };

        if (GAME.gameState == PLAYING || GAME.gameState == PLAYER_DYING) {
            for (int i = 0; i < (int)GAME.enemies.size(); i++) {
                Enemy& enemy = GAME.enemies[i];
                EnemySprites& enemySprites = getEnemySprites(enemy.type);

                // Animacao de andar, de cada inimigo e na contagem de frames
                // da planilha dele. Substitui o contador global, que com
                // planilhas de 8, 10 e 12 frames nunca batia para todos.
                enemy.walkFrameTimer += getWorldDeltaTime();
                if (enemy.walkFrameTimer >= frameDuration) {
                    enemy.walkFrameTimer = 0.0f;
                    enemy.walkFrame++;

                    if (enemy.walkFrame >= 1000)   // evita crescer sem limite
                        enemy.walkFrame = 0;
                }

                switch (enemy.enemyState) {
                    case EnemyState::DYING: {
                        // Toca a animacao de morte UMA vez e trava no ultimo frame;
                        // dali em diante so conta o tempo caido no chao.
                        if (enemy.deathFrame < enemySprites.deadFrames - 1) {
                            enemy.deathFrameTimer += getWorldDeltaTime();

                            if (enemy.deathFrameTimer >= frameDuration) {
                                enemy.deathFrameTimer = 0.0f;
                                enemy.deathFrame++;
                            }
                        } else {
                            enemy.deathHoldTimer += getWorldDeltaTime();
                        }
                        break;
                    }

                    case EnemyState::ATTACKING: {
                        const EnemyAttackProfile profile = getAttackProfile(enemy.type);
                        const float attackDeltaTime = getWorldDeltaTime();

                        // ---- avanco da animacao ----
                        // Na derrapada a animacao para no ultimo frame ANTES do
                        // bote: o lobo fica agachado segurando a pose ate a hora
                        // de saltar, em vez de gastar a animacao toda freando.
                        int lastFrame = enemySprites.attackFrames - 1;
                        if (profile.leaps && enemy.attackPhase == ATTACK_WINDUP)
                            lastFrame = profile.leapStartFrame - 1;

                        enemy.attackFrameTimer += attackDeltaTime;

                        if (enemy.attackFrameTimer >= frameDuration) {
                            enemy.attackFrameTimer = 0.0f;

                            if (enemy.attackFrame < lastFrame || !profile.leaps)
                                enemy.attackFrame++;
                        }

                        // ---- ATAQUE PARADO (zumbi e minotauro) ----
                        if (!profile.leaps) {
                            if (enemy.attackFrame == profile.hitFrame &&
                                !enemy.attackHasHit && GAME.gameState == PLAYING) {
                                enemy.attackHasHit = true;

                                float distance = Vector2DistanceSqr(
                                    enemy.body.position, player.body.position);

                                if (distance <= profile.hitRange * profile.hitRange)
                                    damagePlayer(enemy.powerPoints);
                            }

                            if (enemy.attackFrame >= enemySprites.attackFrames) {
                                enemy.attackFrame = 0;
                                enemy.attackHasHit = false;

                                const bool boss =
                                    enemy.type == MINOTAUR_1 ||
                                    enemy.type == MINOTAUR_2 ||
                                    enemy.type == MINOTAUR_3;
                                enemy.enemyState = boss
                                    ? EnemyState::SEARCHING
                                    : EnemyState::IDLE;
                                enemy.idleTimer = boss ? 0.0f : enemyAttackIdleTime;
                            }
                            break;
                        }

                        // ---- ATAQUE COM BOTE (lobo) ----
                        enemy.attackPhaseTimer += attackDeltaTime;

                        switch (enemy.attackPhase) {
                            case ATTACK_WINDUP: {
                                // A DERRAPADA: ele chega correndo e a velocidade
                                // cai ate zero sem mudar de direcao. E isso que
                                // da a freada nas patas da frente - ele continua
                                // deslizando enquanto ja esta agachando.
                                float t = Clamp(
                                    enemy.attackPhaseTimer / profile.windUpTime, 0.0f, 1.0f);
                                float skidSpeed = enemy.attackSpeed * (1.0f - t);

                                enemy.body.position = moveWithCollision(
                                    enemy.body.position,
                                    Vector2Scale(enemy.attackDirection,
                                        skidSpeed * attackDeltaTime),
                                    enemy.body.collider);

                                // durante a freada ele ainda acompanha o player
                                // com o olhar, mesmo ja derrapando
                                enemy.facingLeft =
                                    player.body.position.x < enemy.body.position.x;

                                if (enemy.attackPhaseTimer >= profile.windUpTime) {
                                    enemy.attackPhase = ATTACK_LEAP;
                                    enemy.attackPhaseTimer = 0.0f;
                                    enemy.attackFrame = profile.leapStartFrame;
                                    enemy.attackFrameTimer = 0.0f;
                                    enemy.attackSpeed = profile.leapSpeed;
                                    enemy.attackHasHit = false;

                                    // A direcao do bote e TRAVADA aqui, e so
                                    // aqui. Depois disso o lobo nao corrige mais
                                    // a rota: e essa janela que deixa o player
                                    // desviar, e e o que torna o ataque justo.
                                    Vector2 toPlayer = Vector2Subtract(
                                        player.body.position, enemy.body.position);

                                    if (Vector2Length(toPlayer) > 0.0f)
                                        enemy.attackDirection = Vector2Normalize(toPlayer);
                                }
                                break;
                            }

                            case ATTACK_LEAP: {
                                enemy.body.position = moveWithCollision(
                                    enemy.body.position,
                                    Vector2Scale(enemy.attackDirection,
                                        enemy.attackSpeed * attackDeltaTime),
                                    enemy.body.collider);

                                // No bote o dano sai por CONTATO, nao por frame:
                                // quem estiver no caminho leva, e so uma vez.
                                if (!enemy.attackHasHit && GAME.gameState == PLAYING &&
                                    CheckCollisionRecs(
                                        getHitbox(enemy.body.position, enemy.body.collider),
                                        getHitbox(player.body.position, player.body.collider))) {
                                    enemy.attackHasHit = true;
                                    damagePlayer(enemy.powerPoints);
                                }

                                if (enemy.attackPhaseTimer >= profile.leapTime) {
                                    enemy.attackPhase = ATTACK_RECOVER;
                                    enemy.attackPhaseTimer = 0.0f;
                                }
                                break;
                            }

                            case ATTACK_RECOVER: {
                                // parado de proposito: e a janela em que o
                                // player consegue revidar depois de desviar
                                if (enemy.attackPhaseTimer >= profile.recoverTime) {
                                    enemy.enemyState = EnemyState::SEARCHING;
                                    enemy.attackPhase = ATTACK_WINDUP;
                                    enemy.attackFrame = 0;
                                    enemy.attackFrameTimer = 0.0f;
                                    enemy.attackPhaseTimer = 0.0f;
                                    enemy.attackHasHit = false;
                                }
                                break;
                            }
                        }
                        break;
                    }

                    case EnemyState::IDLE: {
                        enemy.idleTimer -= getWorldDeltaTime();

                        if (enemy.idleTimer <= 0.0f)
                            enemy.enemyState = EnemyState::SEARCHING;
                        break;
                    }

                    case EnemyState::ROAMING:
                    case EnemyState::SEARCHING: {
                        // distância do inimigo até o player (é melhor calcular com "Vector2DistanceSqr" pq não usa de raiz quadrada - e raiz quadrada pesa bastante)
                        // porém daí a distância é calculada ao quadrado
                        float distance = Vector2DistanceSqr(enemy.body.position, player.body.position);

                        // e portanto é importante lembrar de calcular o quadrado da distância que se deseja comparar:
                        const EnemyAttackProfile profile = getAttackProfile(enemy.type);

                        if (distance <= profile.triggerRange * profile.triggerRange) {
                            enemy.enemyState = EnemyState::ATTACKING;
                            enemy.attackPhase = ATTACK_WINDUP;
                            enemy.attackFrame = 0;
                            enemy.attackFrameTimer = 0.0f;
                            enemy.attackPhaseTimer = 0.0f;
                            enemy.attackHasHit = false;

                            // Guarda a direcao e a velocidade com que ele vinha
                            // correndo: e ela que vai decaindo na derrapada.
                            Vector2 toPlayer = Vector2Subtract(
                                player.body.position, enemy.body.position);

                            enemy.attackDirection = Vector2Length(toPlayer) > 0.0f
                                ? Vector2Normalize(toPlayer)
                                : Vector2{ 1.0f, 0.0f };
                            enemy.attackSpeed = enemy.body.speed * 60.0f;   // px/s da corrida
                        } else if (CheckCollisionPointRec(enemy.body.position, visibleWorld)) {
                            enemy.enemyState = EnemyState::SEARCHING;
                        } else {
                            enemy.enemyState = EnemyState::ROAMING;
                        }
                        break;
                    }
                }

                enemyMovement(GAME.enemies, i);
            }
            
            for (int i = (int)GAME.goldDrops.size() - 1; i >= 0; i--) {
                GoldDrop& gold = GAME.goldDrops[i];

                gold.frameTimer += getWorldDeltaTime();
                if (gold.frameTimer >= frameDuration * 2) {
                    gold.frameTimer = 0.0f;
                    gold.currentFrame++;

                    if (gold.currentFrame >= 6) gold.currentFrame = 0;
                }
            }
        }

        // ---------------- MORTE DO PLAYER E GAME OVER ----------------
        // Dispara no frame em que a vida zera: tira o controle do player, comeca
        // a animacao de morte e liga a camera lenta.
        if (GAME.gameState == PLAYING && player.healthPoints <= 0) {
            player.healthPoints = 0;           // evita vida negativa no HUD
            GAME.gameState = PLAYER_DYING;
            setPlayerAnimation(PLAYER_DEAD);   // zera currentFrame e frameTimer
            player.deathTimer = 0.0f;
            player.deathHoldTimer = 0.0f;
            gameOverFadeTimer = 0.0f;
        }

        if (GAME.gameState == PLAYER_DYING) {
            // A animacao do player roda em TEMPO REAL: se entrasse na camera lenta
            // ela congelaria no meio junto com o mundo.
            const float realDeltaTime = GetFrameTime();

            // mundo desacelerando de slowMotionStart ate parar de vez
            player.deathTimer += realDeltaTime;
            GAME.worldTimeScale = slowMotionStart *
                (1.0f - Clamp(player.deathTimer / slowMotionDuration, 0.0f, 1.0f));

            if (player.currentFrame < getPlayerFrameCount() - 1) {
                player.frameTimer += realDeltaTime;

                if (player.frameTimer >= playerDeathFrameDuration) {
                    player.frameTimer = 0.0f;
                    player.currentFrame++;
                }
            } else {
                // travado no ultimo frame: conta o tempo de leitura antes do menu
                player.deathHoldTimer += realDeltaTime;

                if (player.deathHoldTimer >= gameOverDelay) {
                    GAME.gameState = GAME_OVER;
                    saveGame();   // fim de run: o ouro juntado nela fica garantido
                }
            }
        }

        if (GAME.gameState == GAME_OVER) {
            GAME.worldTimeScale = 0.0f;        // mundo parado por baixo do menu
            gameOverFadeTimer += GetFrameTime();

            if (IsMouseButtonPressed(MOUSE_BUTTON_LEFT) &&
                CheckCollisionPointRec(GetMousePosition(), gameOverMenuButton)) {
                StopMusicStream(gameMusic);
                PlayMusicStream(menuMusic);
                GAME.worldTimeScale = 1.0f;
                GAME.gameState = MENU;
            }
        }

        Vector2 mouseScreen = GetMousePosition();
        Vector2 mouseWorld = GetScreenToWorld2D(mouseScreen, camera);

        camera.target = (Vector2){player.body.position.x, player.body.position.y};

        if (GAME.gameState == PLAYING || GAME.gameState == PLAYER_DYING) {
            GAME.axeCooldownTimer =
                fmaxf(0.0f, GAME.axeCooldownTimer - getWorldDeltaTime());
            GAME.axeSwingTimer =
                fmaxf(0.0f, GAME.axeSwingTimer - getWorldDeltaTime());

            // ---------------- CADENCIA DE TIRO ----------------
            // O timer conta pra baixo todo frame e so libera outro disparo
            // quando chega a zero. Segurando o botao, sai uma rajada no ritmo
            // do attackDelay; como ele comeca em zero, o primeiro tiro e imediato.
            if (player.attackTimer > 0.0f)
                player.attackTimer -= getWorldDeltaTime();

            // atirar so enquanto vivo; as balas ja no ar seguem na camera lenta
            if (GAME.gameState == PLAYING && player.attackTimer <= 0.0f &&
                IsCursorOnScreen() && IsMouseButtonDown(MOUSE_BUTTON_LEFT)) {
                player.attackTimer = player.attackDelay;

                Vector2 shotDirection =
                    Vector2Subtract(mouseWorld, player.body.position);
                float shotLength = Vector2Length(shotDirection);

                if (shotLength > 0.0f) {
                    shotDirection = Vector2Scale(shotDirection, 1.0f / shotLength);

                    // Leque do tiro multiplo: com uma bala so ela sai reta na
                    // mira; com mais, elas se abrem simetricamente em volta
                    // dela, entao o centro do leque e sempre o cursor.
                    const float shotSpreadStep = 9.0f;   // graus entre uma bala e a seguinte
                    const float firstShotAngle =
                        -shotSpreadStep * (player.projectileCount - 1) / 2.0f;

                    for (int shot = 0; shot < player.projectileCount; shot++) {
                        Projectile p;
                        p.body.position = Vector2Add(player.body.position, player.projectileOffset);
                        p.body.speed    = 10.0f;
                        p.direction     = Vector2Rotate(shotDirection,
                            (firstShotAngle + shotSpreadStep * shot) * DEG2RAD);
                        p.damage        = player.attackPower;   // upgrade de ataque entra aqui
                        // life ja era o contador de quantos inimigos a bala
                        // aguenta antes de sumir: o perfurante so soma nele.
                        p.life          = 1 + player.projectilePierce;
                        p.body.collider.offset = { 0, 0 };
                        p.body.collider.size = { 10, 8 };
                        GAME.projectiles.push_back(p);
                    }
                }
            }

            // Botao direito usa o machado sem substituir a arma a distancia.
            if (GAME.gameState == PLAYING && GAME.axeOwned &&
                IsCursorOnScreen() && IsMouseButtonPressed(MOUSE_BUTTON_RIGHT) &&
                GAME.axeCooldownTimer <= 0.0f) {
                Vector2 attackDirection =
                    Vector2Subtract(mouseWorld, player.body.position);
                float attackLength = Vector2Length(attackDirection);

                if (attackLength > 0.0f) {
                    attackDirection = Vector2Scale(attackDirection, 1.0f / attackLength);
                    GAME.axeSwingDirection = attackDirection;
                    float attackCos = cosf(axeAttackAngle * DEG2RAD);
                    GAME.axeCooldownTimer = axeAttackCooldown;
                    GAME.axeSwingTimer = axeSwingDuration;

                    for (int i = (int)GAME.enemies.size() - 1; i >= 0; i--) {
                        Enemy& enemy = GAME.enemies[i];

                        if (enemy.enemyState == EnemyState::DYING)
                            continue;

                        Vector2 toEnemy =
                            Vector2Subtract(enemy.body.position, player.body.position);
                        float distance = Vector2Length(toEnemy);

                        if (distance > 0.0f && distance <= axeAttackRange) {
                            Vector2 enemyDirection =
                                Vector2Scale(toEnemy, 1.0f / distance);
                            float directionDot =
                                Vector2DotProduct(attackDirection, enemyDirection);

                            if (directionDot >= attackCos) {
                                enemy.healthPoints -= axeAttackDamage;
                                enemy.hitFlashTimer = 0.12f;
                            }
                        }
                    }
                }
            }

            for (int i = (int)GAME.projectiles.size() - 1; i >= 0; i--) {
                Projectile& bullet = GAME.projectiles[i];

                bullet.screenTime += getWorldDeltaTime();

                // Colisão das balas com os inimigos
                for (int j = (int)GAME.enemies.size() - 1; j >= 0; j--) {
                    Enemy& enemy = GAME.enemies[j];

                    // quem esta morrendo perdeu a hitbox: a bala passa direto
                    // (zerar o collider nao basta - CheckCollisionRecs ainda
                    //  acusa colisao para um retangulo degenerado por dentro de outro)
                    if (enemy.enemyState == EnemyState::DYING)
                        continue;

                    Rectangle bulletBox = getHitbox(bullet.body.position, bullet.body.collider);
                    Rectangle enemyBox  = getHitbox(enemy.body.position, enemy.body.collider);

                    if (CheckCollisionRecs(bulletBox, enemyBox)) {
                            bullet.life--;
                            enemy.healthPoints -= bullet.damage;

                            // A faisca nasce no CENTRO DA SOBREPOSICAO das duas
                            // hitboxes, e nao no centro da bala: assim aparece
                            // encostada no inimigo, e nao dentro dele.
                            Rectangle overlap = GetCollisionRec(bulletBox, enemyBox);
                            spawnImpact(
                                (Vector2){ overlap.x + overlap.width / 2.0f,
                                           overlap.y + overlap.height / 2.0f },
                                bullet.direction);
                        }

                    if (bullet.life <= 0) break;
                }

                if (bullet.screenTime > 5.0f || bullet.life <= 0) {
                    GAME.projectiles.erase(GAME.projectiles.begin() + i);
                    continue;
                }

                Vector2 nextBulletPosition = Vector2Add(bullet.body.position,
                    Vector2Scale(bullet.direction, bullet.body.speed * GAME.worldTimeScale));

                // A bala para na arvore/pedra em vez de atravessar. A faisca
                // sai na posicao ANTERIOR, que e a ultima fora do obstaculo -
                // na nova ela ja estaria enfiada dentro do tronco.
                if (hitsWall(nextBulletPosition, bullet.body.collider)) {
                    spawnImpact(bullet.body.position, bullet.direction);
                    GAME.projectiles.erase(GAME.projectiles.begin() + i);
                    continue;
                }

                bullet.body.position = nextBulletPosition;
            }

            // ---- FAISCAS DE IMPACTO ----
            // Puramente visuais: tocam a animacao uma vez e saem do vetor.
            for (int i = (int)GAME.impacts.size() - 1; i >= 0; i--) {
                Impact& impact = GAME.impacts[i];

                impact.frameTimer += getWorldDeltaTime();

                if (impact.frameTimer >= impactFrameDuration) {
                    impact.frameTimer = 0.0f;
                    impact.currentFrame++;

                    if (impact.currentFrame >= effectsSprites.hitSparkFrames)
                        GAME.impacts.erase(GAME.impacts.begin() + i);
                }
            }

            // ---- RASTROS DE VENTO DO DASH ----
            for (int i = (int)GAME.dashTrails.size() - 1; i >= 0; i--) {
                DashTrail& trail = GAME.dashTrails[i];

                trail.frameTimer += getWorldDeltaTime();

                if (trail.frameTimer >= dashTrailFrameDuration) {
                    trail.frameTimer = 0.0f;
                    trail.currentFrame++;

                    if (trail.currentFrame >= effectsSprites.dashTrailFrames)
                        GAME.dashTrails.erase(GAME.dashTrails.begin() + i);
                }
            }

            // ---- SILHUETAS ----
            for (int i = (int)GAME.afterimages.size() - 1; i >= 0; i--) {
                GAME.afterimages[i].life -= getWorldDeltaTime();

                if (GAME.afterimages[i].life <= 0.0f)
                    GAME.afterimages.erase(GAME.afterimages.begin() + i);
            }

            int normalZombiesKilledThisFrame = 0;

            // Inimigo sem vida entra em DYING (perde a hitbox e para de agir);
            // so sai do vetor depois da animacao + o tempo caido no chao.
            for (int i = (int)GAME.enemies.size() - 1; i >= 0; i--) {
                Enemy& enemy = GAME.enemies[i];

                enemy.hitFlashTimer =
                    fmaxf(0.0f, enemy.hitFlashTimer - getWorldDeltaTime());

                if (enemy.healthPoints <= 0 && enemy.enemyState != EnemyState::DYING) {
                    enemy.enemyState = EnemyState::DYING;
                    enemy.deathFrame = 0;
                    enemy.deathFrameTimer = 0.0f;
                    enemy.deathHoldTimer = 0.0f;
                    enemy.body.collider.size = { 0.0f, 0.0f };   // sem hitbox a partir daqui

                    if (enemy.type == ZOMBIE)
                        normalZombiesKilledThisFrame++;

                    // So o PRIMEIRO minotauro larga o machado. Antes era um
                    // "else" solto, que pegava tudo que nao fosse zumbi - e com
                    // a chegada do lobo isso passou a incluir lobo tambem.
                    if (enemy.type == MINOTAUR_1 && !GAME.axeDropped) {
                        AxeDrop axe;
                        axe.position = Vector2Add(enemy.body.position, (Vector2){ 0.0f, 25.0f });
                        GAME.axeDrops.push_back(axe);
                        GAME.axeDropped = true;
                    }

                    // Sorteio do drop de ouro. Os dois niveis entram aqui: um na
                    // chance, outro na quantidade (ambos em 0 ate o ramo existir).
                    uniform_real_distribution<float> ranChance(0.0f, 1.0f);
                    float dropChance = goldBaseDropChance +
                        player.goldDropLevel * goldDropChancePerLevel;

                    if (ranChance(gen) < dropChance) {
                        uniform_int_distribution<int> ranValue(
                            goldBaseMinValue + player.goldAmountLevel * goldValuePerLevel,
                            goldBaseMaxValue + player.goldAmountLevel * goldValuePerLevel);

                        GoldDrop drop;
                        // cai nos pes do inimigo, nao no centro do sprite
                        drop.position = Vector2Add(enemy.body.position, (Vector2){ 0.0f, 25.0f });
                        drop.value = ranValue(gen);
                        GAME.goldDrops.push_back(drop);
                    }

                    // ---------------- DROP DE EXPERIENCIA ----------------
                    // Ao contrario do ouro, xp cai de TODO inimigo: e o recurso
                    // que move a progressao da run, entao nao pode depender de
                    // sorte para aparecer.
                    const XpReward reward = getEnemyXpReward(enemy.type);
                    uniform_int_distribution<int> ranXp(reward.min, reward.max);
                    const int xpDropped = ranXp(gen);

                    const Vector2 xpOrigin =
                        Vector2Add(enemy.body.position, (Vector2){ 0.0f, 25.0f });

                    // No modo "muitos" o valor vira varios orbes de 1 xp
                    // espalhados. Dois tetos seguram o custo: um por inimigo e
                    // um global - acima do global ate o chefe vira orbe unico,
                    // senao matar tres minotauros encheria a tela de uma vez.
                    const bool asManyOrbs =
                        xpOrbMode == XP_ORBS_MANY &&
                        (int)GAME.xpOrbs.size() < xpOrbsActiveCap;

                    if (asManyOrbs) {
                        int orbCount = xpDropped;
                        if (orbCount > xpOrbsPerDropCap)
                            orbCount = xpOrbsPerDropCap;
                        if (orbCount < 1)
                            orbCount = 1;   // guarda a divisao abaixo se o xp for ajustado para 0

                        uniform_real_distribution<float> ranSpread(-18.0f, 18.0f);

                        for (int orb = 0; orb < orbCount; orb++) {
                            XpOrb xp;
                            xp.position = Vector2Add(xpOrigin,
                                (Vector2){ ranSpread(gen), ranSpread(gen) });

                            // O valor total e dividido entre os orbes, com o
                            // resto nos primeiros: assim a soma bate exatamente
                            // com o sorteado, mesmo batendo no teto de orbes.
                            xp.value = xpDropped / orbCount + (orb < xpDropped % orbCount ? 1 : 0);
                            GAME.xpOrbs.push_back(xp);
                        }
                    } else {
                        XpOrb xp;
                        xp.position = xpOrigin;
                        xp.value = xpDropped;
                        GAME.xpOrbs.push_back(xp);
                    }

                    // Roubo de vida: cura por inimigo morto, nao por acerto,
                    // senao o perfurante multiplicaria a cura num tiro so.
                    if (player.lifeSteal > 0 && player.healthPoints > 0) {
                        player.healthPoints += player.lifeSteal;

                        if (player.healthPoints > player.maxHealthPoints)
                            player.healthPoints = player.maxHealthPoints;
                    }
                }

                if (enemy.enemyState == EnemyState::DYING &&
                    enemy.deathHoldTimer >= getEnemyDeathHoldTime(enemy.type)) {
                    GAME.enemies.erase(GAME.enemies.begin() + i);
                }
            }

            for (int i = 0; i < normalZombiesKilledThisFrame; i++) {
                GAME.normalZombiesKilled++;

                if (GAME.bossesSpawned < 3 &&
                    GAME.normalZombiesKilled == (GAME.bossesSpawned + 1) * 100) {
                    EnemyType bossType = (EnemyType)(MINOTAUR_1 + GAME.bossesSpawned);
                    spawnEnemy(GAME.enemies, bossType);
                    GAME.bossesSpawned++;
                } else {
                    for(int i = 0; i < 3; i++){
                        spawnEnemy(GAME.enemies, ZOMBIE);
                    }
                }
            }

            // ---------------- OURO NO CHAO ----------------
            // Fora do raio do ima o ouro so fica parado (sem timer: some quando o
            // player pegar). Dentro do raio ele e puxado acelerando ate encostar.
            if (GAME.gameState == PLAYING) {
                Vector2 playerCenter = Vector2Add(player.body.position, player.body.collider.offset);

                for (int i = (int)GAME.goldDrops.size() - 1; i >= 0; i--) {
                    GoldDrop& drop = GAME.goldDrops[i];

                    drop.bobTimer += getWorldDeltaTime();

                    float distance = Vector2Distance(drop.position, playerCenter);
                    bool collected = distance <= goldPickupRadius;

                    if (!collected && distance <= goldMagnetRadius * player.magnetScale) {
                        if (drop.pullSpeed < goldPullSpeedStart)
                            drop.pullSpeed = goldPullSpeedStart;

                        drop.pullSpeed += goldPullAcceleration * getWorldDeltaTime();

                        float step = drop.pullSpeed * getWorldDeltaTime();

                        if (step >= distance) {
                            // o passo passaria do player: coleta em vez de atravessar
                            // (protege contra o ouro furar o raio de coleta com FPS baixo)
                            collected = true;
                        } else {
                            Vector2 toPlayer = Vector2Normalize(
                                Vector2Subtract(playerCenter, drop.position));
                            drop.position = Vector2Add(drop.position, Vector2Scale(toPlayer, step));
                        }
                    } else if (!collected) {
                        drop.pullSpeed = 0.0f;   // saiu do alcance: para e volta a esperar
                    }

                    if (collected) {
                        GAME.gold += drop.value;
                        GAME.runGold += drop.value;
                        GAME.goldDrops.erase(GAME.goldDrops.begin() + i);
                    }
                }

                // ---------------- XP NO CHAO ----------------
                // Mesma mecanica do ouro, com ima um pouco maior e puxada mais
                // forte, porque orbe de xp aparece muito mais.
                for (int i = (int)GAME.xpOrbs.size() - 1; i >= 0; i--) {
                    XpOrb& orb = GAME.xpOrbs[i];

                    orb.bobTimer += getWorldDeltaTime();

                    float distance = Vector2Distance(orb.position, playerCenter);
                    bool collected = distance <= xpPickupRadius;

                    if (!collected && distance <= xpMagnetRadius * player.magnetScale) {
                        if (orb.pullSpeed < xpPullSpeedStart)
                            orb.pullSpeed = xpPullSpeedStart;

                        orb.pullSpeed += xpPullAcceleration * getWorldDeltaTime();

                        float step = orb.pullSpeed * getWorldDeltaTime();

                        if (step >= distance) {
                            // o passo passaria do player: coleta em vez de atravessar
                            collected = true;
                        } else {
                            Vector2 toPlayer = Vector2Normalize(
                                Vector2Subtract(playerCenter, orb.position));
                            orb.position = Vector2Add(orb.position, Vector2Scale(toPlayer, step));
                        }
                    } else if (!collected) {
                        orb.pullSpeed = 0.0f;   // saiu do alcance: para e volta a esperar
                    }

                    if (collected) {
                        GAME.runXp += orb.value;
                        GAME.xpOrbs.erase(GAME.xpOrbs.begin() + i);
                    }
                }

                // Um orbe de chefe pode valer mais de um nivel de uma vez, por
                // isso while e nao if: cada nivel passado vira uma escolha de
                // melhoria na fila, e nenhuma se perde.
                while (GAME.runXp >= xpToNextLevel(GAME.playerLevel)) {
                    GAME.runXp -= xpToNextLevel(GAME.playerLevel);
                    GAME.playerLevel++;
                    GAME.pendingLevelUps++;

                    // Reinicia o efeito do zero. Subir dois niveis junto toca a
                    // animacao uma vez so, e nao duas sobrepostas.
                    GAME.levelUpEffectPlaying = true;
                    GAME.levelUpEffectFrame = 0;
                    GAME.levelUpEffectTimer = 0.0f;
                }

                for (int i = (int)GAME.axeDrops.size() - 1; i >= 0; i--) {
                    AxeDrop& drop = GAME.axeDrops[i];
                    drop.bobTimer += getWorldDeltaTime();

                    if (Vector2Distance(drop.position, playerCenter) <= axePickupRadius) {
                        GAME.axeDrops.erase(GAME.axeDrops.begin() + i);
                        GAME.axeOwned = true;
                    }
                }
            }

        }

        //----------------------------------------------------------------------------------

        // Draw
        //----------------------------------------------------------------------------------
        // Tudo daqui para baixo e desenhado DENTRO da textura de 1280x720, e nao
        // direto na janela. Por isso o desenho todo seguiu igual: aqui dentro a
        // "tela" tem sempre 1280x720, qualquer que seja o tamanho da janela.
        BeginTextureMode(screenTarget);

            ClearBackground(BLACK);
            // O menu tambem e desenhado por tras das configuracoes abertas por ele,
            // senao o fundo cairia no desenho do mundo (com inimigos de alguma run velha).
            bool drawingMenu = GAME.gameState == MENU ||
                (GAME.gameState == SETTINGS && settingsReturnState == MENU);

            if (drawingMenu) {
                DrawTexturePro(
                    menuBackground,
                    (Rectangle){0, 0, (float)menuBackground.width, (float)menuBackground.height},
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
                // o CTRL+F12 apaga tudo sem dar nenhum sinal na tela.
                // Preso ao menuButtonsActive: com as configuracoes abertas por
                // cima, a tecla nao responde, entao a dica nao deve aparecer.
                if (menuButtonsActive)
                    DrawText("CTRL+F12 - Resetar o save",
                        10, GAME.screen.Height - 28, 18, Fade(WHITE, 0.6f));

                if (menuButtonsActive && saveResetMessageTimer > 0.0f)
                    DrawText("SAVE RESETADO",
                        (int)GAME.screen.Center.x - MeasureText("SAVE RESETADO", 24) / 2,
                        (int)GAME.screen.Center.y + 210, 24, GOLD);
            } else if (GAME.gameState == INSTRUCTIONS) {
                DrawTexturePro(
                    menuBackground,
                    (Rectangle){0, 0, (float)menuBackground.width, (float)menuBackground.height},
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
                const InstructionPage& page = instructionPages[instructionPage];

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
                    TextFormat("%d / %d", instructionPage + 1, instructionPageCount);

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
            } else if (GAME.gameState == STATUS_TREE) {
                Vector2 treeTopLeft = skillTreeToScreen({ 0.0f, 0.0f });
                DrawTexturePro(
                    skillTreeBackground,
                    (Rectangle){ 0, 0, (float)skillTreeBackground.width, (float)skillTreeBackground.height },
                    (Rectangle){
                        treeTopLeft.x,
                        treeTopLeft.y,
                        skillTreeBackground.width * skillTreeZoom,
                        skillTreeBackground.height * skillTreeZoom
                    },
                    (Vector2){ 0, 0 },
                    0.0f,
                    WHITE
                );

                Vector2 screenCenter = skillTreeToScreen(statusTreeCenter);
                DrawLineEx(screenCenter, skillTreeToScreen(attackNodes[0]), 3.0f, DARKBROWN);
                DrawLineEx(screenCenter, skillTreeToScreen(defenseNodes[0]), 3.0f, DARKBROWN);
                DrawLineEx(screenCenter, skillTreeToScreen(movementNodes[0]), 3.0f, DARKBROWN);
                DrawLineEx(screenCenter, skillTreeToScreen(weaponsNodes[0]), 3.0f, DARKBROWN);
                DrawLineEx(screenCenter, skillTreeToScreen(goldNodes[0]), 3.0f, DARKBROWN);
                for (int i = 0; i < 2; i++) {
                    DrawLineEx(skillTreeToScreen(attackNodes[i]), skillTreeToScreen(attackNodes[i + 1]),
                        3.0f, DARKBROWN);
                    DrawLineEx(skillTreeToScreen(defenseNodes[i]), skillTreeToScreen(defenseNodes[i + 1]),
                        3.0f, DARKBROWN);
                    DrawLineEx(skillTreeToScreen(movementNodes[i]), skillTreeToScreen(movementNodes[i + 1]),
                        3.0f, DARKBROWN);
                    DrawLineEx(skillTreeToScreen(weaponsNodes[i]), skillTreeToScreen(weaponsNodes[i + 1]),
                        3.0f, DARKBROWN);
                    DrawLineEx(skillTreeToScreen(goldNodes[i]), skillTreeToScreen(goldNodes[i + 1]),
                        3.0f, DARKBROWN);
                }

                DrawCircleV(screenCenter, 34.0f, RED);
                DrawCircleV(screenCenter, 22.0f, ORANGE);
                DrawCircleLines((int)screenCenter.x, (int)screenCenter.y, 34.0f, WHITE);

                for (int i = 0; i < 3; i++) {
                    drawStatusNode(skillTreeToScreen(attackNodes[i]), statusNodeRadius * skillTreeZoom,
                        i < player.attackLevel,
                        i == player.attackLevel && GAME.gold >= statusUpgradeCosts[i],
                        statusUpgradeCosts[i], 0);
                    drawDefenseStatusNode(skillTreeToScreen(defenseNodes[i]), statusNodeRadius * skillTreeZoom,
                        i < player.defenseLevel,
                        i == player.defenseLevel && GAME.gold >= statusUpgradeCosts[i],
                        statusUpgradeCosts[i], defenseStatsIcon);
                    drawStatusNode(skillTreeToScreen(movementNodes[i]), statusNodeRadius * skillTreeZoom,
                        i < player.movementLevel,
                        i == player.movementLevel && GAME.gold >= statusUpgradeCosts[i],
                        statusUpgradeCosts[i], 2);
                    drawStatusNode(skillTreeToScreen(weaponsNodes[i]), statusNodeRadius * skillTreeZoom,
                        false, false, statusUpgradeCosts[i], 0);
                    drawStatusNode(skillTreeToScreen(goldNodes[i]), statusNodeRadius * skillTreeZoom,
                        i < player.goldLevel,
                        i == player.goldLevel && GAME.gold >= goldUpgradeCosts[i],
                        goldUpgradeCosts[i], 3);
                }

                // ---------------- TOOLTIP DO NO SOB O CURSOR ----------------
                // Desenhado por ultimo, para ficar por cima dos nos e das linhas.
                // Some enquanto o jogador esta arrastando a arvore.
                if (!(skillTreeDragging && skillTreeDidDrag)) {
                    const Vector2 cursor = GetMousePosition();
                    const float nodeRadius = statusNodeRadius * skillTreeZoom;

                    const Vector2* branchNodes[] = {
                        attackNodes, defenseNodes, movementNodes, weaponsNodes, goldNodes
                    };
                    const SkillBranch branchIds[] = {
                        SKILL_ATTACK, SKILL_DEFENSE, SKILL_MOVEMENT, SKILL_WEAPONS, SKILL_GOLD
                    };
                    const int* branchCosts[] = {
                        statusUpgradeCosts, statusUpgradeCosts, statusUpgradeCosts,
                        statusUpgradeCosts, goldUpgradeCosts
                    };
                    // nivel atual de cada ramo; -1 no de armas, que nao e comprável
                    const int branchLevels[] = {
                        player.attackLevel, player.defenseLevel, player.movementLevel,
                        -1, player.goldLevel
                    };
                    const int branchCount = 5;

                    int hoveredBranch = -1;
                    int hoveredNode = -1;

                    for (int b = 0; b < branchCount && hoveredBranch < 0; b++) {
                        for (int i = 0; i < SKILL_NODES_PER_BRANCH; i++) {
                            if (CheckCollisionPointCircle(cursor,
                                    skillTreeToScreen(branchNodes[b][i]), nodeRadius)) {
                                hoveredBranch = b;
                                hoveredNode = i;
                                break;
                            }
                        }
                    }

                    if (hoveredBranch >= 0) {
                        SkillBranch branch = branchIds[hoveredBranch];
                        int branchLevel = branchLevels[hoveredBranch];
                        int cost = branchCosts[hoveredBranch][hoveredNode];

                        const char* title = getSkillName(branch, hoveredNode);
                        const char* description =
                            getSkillDescription(branch, hoveredNode, skillValues);

                        const char* status;
                        Color statusColor;

                        if (branch == SKILL_WEAPONS) {
                            status = "EM BREVE";
                            statusColor = GRAY;
                        } else if (hoveredNode < branchLevel) {
                            status = "COMPRADO";
                            statusColor = GREEN;
                        } else if (hoveredNode == branchLevel && GAME.gold >= cost) {
                            status = TextFormat("CUSTO: %d - clique para comprar", cost);
                            statusColor = GOLD;
                        } else if (hoveredNode == branchLevel) {
                            status = TextFormat("CUSTO: %d - ouro insuficiente", cost);
                            statusColor = RED;
                        } else {
                            status = TextFormat("CUSTO: %d - requer o no anterior", cost);
                            statusColor = GRAY;
                        }

                        const int titleSize = 18;
                        const int textSize = 16;
                        const int padding = 10;
                        const int lineGap = 6;

                        int boxWidth = MeasureText(title, titleSize);
                        if (MeasureText(description, textSize) > boxWidth)
                            boxWidth = MeasureText(description, textSize);
                        if (MeasureText(status, textSize) > boxWidth)
                            boxWidth = MeasureText(status, textSize);
                        boxWidth += padding * 2;

                        int boxHeight = padding * 2 + titleSize + textSize * 2 + lineGap * 2;

                        // sai de baixo do cursor e vira para dentro da tela quando nao cabe
                        float boxX = cursor.x + 18.0f;
                        float boxY = cursor.y + 18.0f;

                        if (boxX + boxWidth > GAME.screen.Width)
                            boxX = cursor.x - 18.0f - boxWidth;
                        if (boxY + boxHeight > GAME.screen.Height)
                            boxY = cursor.y - 18.0f - boxHeight;

                        DrawRectangle((int)boxX, (int)boxY, boxWidth, boxHeight, Fade(BLACK, 0.9f));
                        DrawRectangleLines((int)boxX, (int)boxY, boxWidth, boxHeight, WHITE);

                        int textX = (int)boxX + padding;
                        int textY = (int)boxY + padding;

                        DrawText(title, textX, textY, titleSize, WHITE);
                        textY += titleSize + lineGap;
                        DrawText(description, textX, textY, textSize, LIGHTGRAY);
                        textY += textSize + lineGap;
                        DrawText(status, textX, textY, textSize, statusColor);
                    }
                }

                const bool backButtonHovered =
                    CheckCollisionPointRec(GetMousePosition(), statusTreeBackButton);
                DrawRectangleRec(statusTreeBackButton,
                    backButtonHovered ? MAROON : RED);
                DrawRectangleLinesEx(statusTreeBackButton, 2.0f, WHITE);
                DrawText(
                    "VOLTAR",
                    (int)(statusTreeBackButton.x + statusTreeBackButton.width / 2.0f) -
                        MeasureText("VOLTAR", 20) / 2,
                    (int)statusTreeBackButton.y + 12,
                    20,
                    WHITE
                );
            } else if (GAME.gameState == MAP) {
                DrawRectangle(0, 0, GAME.screen.Width, GAME.screen.Height, YELLOW);
                DrawTextPro(GetFontDefault(), "MAPA", GAME.screen.Center, (Vector2){60, 20}, 0.0f, 40.0f, 5.0f, BLACK);
            } else {
                BeginMode2D(camera);
                    DrawTexturePro(
                        background,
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

                        if (x0 < 0) x0 = 0;  if (x1 >= GAME.MAP_W) x1 = GAME.MAP_W - 1;
                        if (y0 < 0) y0 = 0;  if (y1 >= GAME.MAP_H) y1 = GAME.MAP_H - 1;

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
                        for (const XpOrb& orb : GAME.xpOrbs) {
                            float bob = sinf(orb.bobTimer * 5.0f) * 1.5f;
                            int orbX = (int)(orb.position.x - xpOrbSize / 2.0f);
                            int orbY = (int)(orb.position.y - xpOrbSize / 2.0f + bob);

                            DrawRectangle(orbX, orbY, (int)xpOrbSize, (int)xpOrbSize, SKYBLUE);
                            DrawRectangleLines(orbX, orbY, (int)xpOrbSize, (int)xpOrbSize, DARKBLUE);
                        }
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
                        for (const auto& bullet : GAME.projectiles) {
                            Rectangle bulletSprite = {bullet.body.position.x, bullet.body.position.y, 8.0f, 4.0f};
                            DrawRectanglePro(bulletSprite, (Vector2){4.0f, 2.0f}, (atan2f(bullet.direction.y, bullet.direction.x) * RAD2DEG), YELLOW);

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
            if (GAME.gameState == PAUSED || GAME.gameState == SETTINGS) {
                DrawRectangle(0, 0, GAME.screen.Width, GAME.screen.Height, Fade(BLACK, 0.6f));

                if (GAME.gameState == PAUSED) {
                    DrawRectangleRec(pauseWindow, DARKGRAY);
                    DrawRectangleLinesEx(pauseWindow, 3.0f, WHITE);
                    DrawText("PAUSADO", 555, 185, 36, WHITE);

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
                    const char* volumeText = TextFormat("%d%%", musicVolume);
                    DrawText(volumeText,
                        (int)(musicSlider.x + musicSlider.width / 2.0f) -
                            MeasureText(volumeText, 22) / 2,
                        365, 22, WHITE);

                    DrawRectangleRec(musicSlider, LIGHTGRAY);
                    float sliderProgress = musicVolume / 100.0f;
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
                    if (fullscreenEnabled) {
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
                        settingsReturnState == MENU ? "ESC: voltar para o menu"
                                                    : "ESC: voltar para a pausa",
                        520, 590, 18, LIGHTGRAY);
                }
            }
            // ---------------- TELA DE MELHORIA DE NIVEL ----------------
            // Sobe por cima do mundo congelado. Nao tem botao de fechar nem
            // sai no ESC: escolher uma das cartas e a unica saida.
            if (GAME.gameState == LEVEL_UP) {
                DrawRectangle(0, 0, GAME.screen.Width, GAME.screen.Height, Fade(BLACK, 0.75f));

                const char* levelText = TextFormat("NIVEL %d", GAME.playerLevel);
                DrawText(levelText,
                    (int)GAME.screen.Center.x - MeasureText(levelText, 54) / 2,
                    90, 54, SKYBLUE);

                const char* subtitle = "ESCOLHA UMA MELHORIA";
                DrawText(subtitle,
                    (int)GAME.screen.Center.x - MeasureText(subtitle, 24) / 2,
                    160, 24, WHITE);

                const Vector2 cardCursor = GetMousePosition();

                for (int slot = 0; slot < 3; slot++) {
                    const int choice = GAME.levelUpChoices[slot];

                    if (choice < 0)
                        continue;

                    const Rectangle card = levelUpCards[slot];
                    const bool cardHovered = CheckCollisionPointRec(cardCursor, card);
                    const bool cardSelected = GAME.levelUpSelected == slot;

                    // A marcada ganha borda dourada e grossa; o hover e so um
                    // realce mais fraco, para os dois estados nao se confundirem.
                    DrawRectangleRec(card,
                        cardSelected ? Fade(GOLD, 0.18f)
                                     : (cardHovered ? DARKGRAY : Fade(DARKGRAY, 0.75f)));
                    DrawRectangleLinesEx(card,
                        cardSelected ? 5.0f : (cardHovered ? 3.0f : 2.0f),
                        cardSelected ? GOLD : (cardHovered ? SKYBLUE : WHITE));

                    const char* name = UPGRADES[choice].name;
                    DrawText(name,
                        (int)(card.x + card.width / 2.0f) - MeasureText(name, 26) / 2,
                        (int)card.y + 40, 26, GOLD);

                    // A descricao e quebrada em duas linhas no espaco: carta de
                    // 300px nao cabe as frases maiores numa linha so.
                    const char* description = UPGRADES[choice].description;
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

                    // Quantas vezes esta melhoria ja foi pega nesta run, para o
                    // player saber o que esta empilhando.
                    if (GAME.upgradeTaken[choice] > 0) {
                        const char* stack = TextFormat("ja pego %dx", GAME.upgradeTaken[choice]);
                        DrawText(stack,
                            (int)(card.x + card.width / 2.0f) - MeasureText(stack, 16) / 2,
                            (int)(card.y + card.height) - 40, 16, Fade(WHITE, 0.6f));
                    }
                }

                // ---- botao de confirmar ----
                // Cinza e inerte enquanto nada esta marcado; verde e clicavel
                // assim que uma carta e escolhida.
                {
                    const bool confirmReady = GAME.levelUpSelected >= 0;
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

                // Avisa que ainda vem mais escolha, senao o player estranha a
                // tela reabrir sozinha depois de confirmar.
                if (GAME.pendingLevelUps > 1) {
                    const char* queued =
                        TextFormat("+%d nivel(is) na fila", GAME.pendingLevelUps - 1);
                    DrawText(queued,
                        (int)GAME.screen.Center.x - MeasureText(queued, 20) / 2,
                        610, 20, Fade(SKYBLUE, 0.8f));
                }
            }

            if (GAME.gameState == GAME_OVER) {
                // escurecimento e menu entram juntos, em fade, sobre o mundo congelado
                float fade = Clamp(gameOverFadeTimer / gameOverFadeDuration, 0.0f, 1.0f);

                DrawRectangle(0, 0, GAME.screen.Width, GAME.screen.Height, Fade(BLACK, 0.7f * fade));

                DrawRectangleRec(gameOverWindow, Fade(DARKGRAY, fade));
                DrawRectangleLinesEx(gameOverWindow, 3.0f, Fade(WHITE, fade));

                DrawText("GAME OVER",
                    (int)GAME.screen.Center.x - MeasureText("GAME OVER", 50) / 2,
                    285, 50, Fade(RED, fade));

                bool gameOverHovered = CheckCollisionPointRec(GetMousePosition(), gameOverMenuButton);
                DrawRectangleRec(gameOverMenuButton, Fade(gameOverHovered ? BLUE : DARKBLUE, fade));
                DrawRectangleLinesEx(gameOverMenuButton, 2.0f, Fade(WHITE, fade));
                DrawText("VOLTAR AO MENU",
                    (int)(gameOverMenuButton.x + gameOverMenuButton.width / 2.0f) -
                        MeasureText("VOLTAR AO MENU", 20) / 2,
                    (int)gameOverMenuButton.y + 17, 20, Fade(WHITE, fade));
            }
            if (GAME.gameState == MENU || GAME.gameState == STATUS_TREE)
                DrawText(TextFormat("GOLD: %d", GAME.gold), GAME.screen.Width - 180, 20, 24, GOLD);
            if (GAME.gameState == PLAYING || GAME.gameState == PAUSED ||
                GAME.gameState == PLAYER_DYING) {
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
                DrawRectangleLinesEx(
                    (Rectangle){ (float)healthBarX, (float)healthBarY,
                        (float)healthBarWidth, (float)healthBarHeight },
                    2.0f,
                    WHITE
                );

                DrawTexturePro(
                    skullIcon,
                    (Rectangle){ 0.0f, 0.0f, (float)skullIcon.width, (float)skullIcon.height },
                    (Rectangle){ (float)GAME.screen.Width -38.0f, 14.0f, 28.0f, 28.0f },
                    (Vector2){ 0, 0 },
                    0.0f,
                    WHITE
                );
                DrawText(TextFormat("%d", GAME.normalZombiesKilled), GAME.screen.Width - 65, 20, 24, WHITE);

                DrawTexturePro(
                    effectsSprites.coin,
                    (Rectangle){ 2.0f, 0.0f, 13.0f, 13.0f },
                    (Rectangle){ 12.0f, 49.0f, 28.0f, 28.0f },
                    (Vector2){ 0, 0 },
                    0.0f,
                    WHITE
                );
                DrawText(TextFormat("%d", GAME.runGold), 48, 53, 22, GOLD);

                // ---- NIVEL E BARRA DE XP ----
                // Atravessa a base da tela de ponta a ponta. O nivel fica na
                // ponta esquerda e o quanto falta na direita, com a barra
                // ocupando o vao entre os dois.
                {
                    const int xpNeeded = xpToNextLevel(GAME.playerLevel);
                    const float xpProgress = xpNeeded > 0
                        ? Clamp((float)GAME.runXp / (float)xpNeeded, 0.0f, 1.0f)
                        : 0.0f;

                    const char* levelLabel = TextFormat("NV %d", GAME.playerLevel);
                    const char* xpLabel = TextFormat("%d/%d", GAME.runXp, xpNeeded);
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
                        DrawLineV(Vector2Add(GAME.screen.Center, player.projectileOffset), mouseScreen, RED);
                    DrawText(TextFormat("seed: %u", GAME.seed), GAME.screen.Width - 180, 10, 20, WHITE);      // Debug: escreve a seed no canto da tela
                }
            }
        EndTextureMode();

        // ---------------- A TEXTURA DO JOGO NA JANELA ----------------
        // Unico lugar que desenha em coordenada de janela de verdade: joga os
        // 1280x720 centralizados, no maior tamanho que couber, e o que sobra
        // nas laterais (ou em cima e embaixo) fica preto.
        BeginDrawing();
            ClearBackground(BLACK);   // as barras do letterbox

            DrawTexturePro(
                screenTarget.texture,
                // Altura NEGATIVA de proposito: render texture vem espelhada no
                // eixo Y pelo OpenGL. Sem o sinal, o jogo aparece de cabeca para baixo.
                (Rectangle){
                    0.0f,
                    0.0f,
                    (float)screenTarget.texture.width,
                    -(float)screenTarget.texture.height
                },
                (Rectangle){
                    viewOffsetX,
                    viewOffsetY,
                    GAME.screen.Width * viewScale,
                    GAME.screen.Height * viewScale
                },
                (Vector2){ 0.0f, 0.0f },
                0.0f,
                WHITE
            );
        EndDrawing();
    }

    // De-Initialization
    //--------------------------------------------------------------------------------------
    saveSettings(musicVolume, fullscreenEnabled, xpOrbMode);   // garante o volume salvo mesmo fechando pelo X
    saveGame();                     // ouro e niveis da arvore, mesmo fechando pelo X

    UnloadRenderTexture(screenTarget);

    UnloadTexture(background);
    UnloadTexture(menuBackground);
    UnloadTexture(skillTreeBackground);
    UnloadTexture(defenseStatsIcon);
    UnloadTexture(skullIcon);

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

    // (o bloco repetido de UnloadTexture dos props saiu daqui: eles ja sao
    //  descarregados mais acima, e descarregar o mesmo id duas vezes e o
    //  mesmo problema que o comentario do lobo evita logo abaixo)

    UnloadTexture(effectsSprites.coin);
    UnloadTexture(effectsSprites.axe);
    UnloadTexture(effectsSprites.hitSpark);
    UnloadTexture(effectsSprites.dashTrail);
    UnloadTexture(effectsSprites.levelUp);

    // O lobo nao tem Dead.png: wolfSprites.dead aponta para a MESMA textura do
    // idle. Descarregar os dois daria UnloadTexture duas vezes no mesmo id.
    UnloadTexture(wolfSprites.idle);
    UnloadTexture(wolfSprites.walk);
    UnloadTexture(wolfSprites.attack);

    UnloadMusicStream(menuMusic);
    UnloadMusicStream(gameMusic);
    CloseAudioDevice();
    CloseWindow();        // Close window and OpenGL context
    //--------------------------------------------------------------------------------------

    return 0;
}