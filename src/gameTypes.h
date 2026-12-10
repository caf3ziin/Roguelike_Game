// ---------------------------------------------------------------------------
// TIPOS DO JOGO
// ---------------------------------------------------------------------------
// So struct, enum e numero de ajuste. Nenhuma funcao com corpo e nenhuma
// variavel global moram aqui, de proposito: este header entra em todo mundo, e
// qualquer coisa com corpo aqui viraria simbolo duplicado ou uma copia por
// arquivo.
//
// Quem procura "onde fica o estado do jogo" quer gameState.h; aqui so estao as
// FORMAS que esse estado tem.

#ifndef GAME_TYPES_H
#define GAME_TYPES_H

#include "raylib.h"
#include "raymath.h"
#include "runProgression.h"
#include "powers.h"
#include "worldGeneration.h"

#include <vector>

// ---------------------------------------------------------------------------
//  AJUSTES DA PERSEGUICAO COM CAMINHO (A*)
// ---------------------------------------------------------------------------
// Quantos pontos de caminho cada inimigo guarda. Depois da suavizacao um
// caminho tipico tem 2 ou 3; 12 e folga para contornar um lago inteiro.
inline constexpr int enemyPathCapacity = 12;

// Teto de buscas por frame, somando TODOS os inimigos. Medido no build de
// debug (que e o sem -O2, o mais lento): 0,54ms por busca em media. Tres por
// frame dao ~1,6ms dos 16,7 disponiveis, e no release isso cai para menos de
// meio. Ninguem fica sem caminho por causa da cota: quem acabou de calcular
// segura o dele por meio segundo e devolve a vez.
inline constexpr int maxPathSearchesPerFrame = 3;
// extern: a contagem e UMA no programa todo. Definida num header ela viraria
// uma copia por arquivo, e dai o teto de buscas por frame nao valeria nada -
// cada arquivo contaria o seu. A definicao mora no enemies.cpp.
extern int pathSearchesThisFrame;

// Teto de nos por busca. Estourando, o A* devolve o trecho que chegou mais
// perto em vez de nada: o inimigo anda na direcao certa e tenta de novo
// depois, em vez de congelar esperando um caminho completo. Na pratica a
// busca tipica no mapa do jogo gasta ~470 nos, entao este teto so pega caso
// patologico - e e ele que segura o pior caso em ~2,5ms.
inline constexpr int enemyPathNodeBudget = 1500;

// De quanto em quanto tempo o caminho e refeito, e o quanto o player pode se
// afastar de onde ele apontava antes de valer a pena refazer na hora.
inline constexpr float enemyPathRefreshTime = 0.5f;
inline constexpr float enemyPathGoalTolerance = 64.0f;   // 2 tiles

// Espera depois de uma busca que nao deu em nada (sem rota, ou obstaculo
// grande demais para o orcamento). Sem ela, esse inimigo tentaria de novo em
// TODO frame e sozinho comeria a cota de todos os outros - foi o que o teste
// de perseguicao pegou: 7797 buscas em 8000 frames, de um inimigo so.
inline constexpr float enemyPathFailureDelay = 0.8f;

// A que distancia do ponto ele considera que chegou e segue para o proximo.
inline constexpr float enemyPathWaypointRadius = 12.0f;


//-----------------------------------------------------------------------------------------
// ENUMS
enum PlayerSkin { KITSUNE, GANGSTER, SOLDIER};
enum PlayerAnimation { PLAYER_RUN, PLAYER_IDLE, PLAYER_ATTACK, PLAYER_DEAD};

// EnemyType, XpOrbMode e UpgradeId vivem em runProgression.h: sao a chave das
// tabelas de xp e de melhorias.

// LEVEL_UP e a tela das 3 melhorias. Ela NAO esta na cadeia do ESC de
// proposito: o player e obrigado a escolher uma antes de poder pausar de novo.
// DIFFICULTY e a tela que abre ao clicar JOGAR, antes da run comecar.
// DIFFICULTY e a tela que abre ao clicar JOGAR; VICTORY e a dos tres chefes
// mortos, de onde da para voltar ao menu ou seguir jogando.
enum GameState { MENU, PLAYING, MAP, STATUS_TREE, PAUSED, SETTINGS, INSTRUCTIONS, LEVEL_UP, PLAYER_DYING, GAME_OVER, DIFFICULTY, VICTORY, BOSS_DEFEATED };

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
    int life = 1;   // quantos inimigos ainda aguenta atravessar

    // Alcance: a bala some depois de percorrer maxRange pixels. Medido em
    // distancia, e nao em tempo, porque e assim que o player enxerga - "ate
    // onde o tiro chega" - e porque assim o numero nao muda se a velocidade
    // da bala for mexida depois.
    float travelled = 0.0f;
    float maxRange = 420.0f;

    // Quem esta bala JA acertou. Sem esta lista, a bala perfurante continua
    // sobreposta ao mesmo inimigo no frame seguinte e gasta toda a perfuracao
    // nele, em vez de seguir para o proximo - era por isso que o PERFURANTE
    // nao parecia fazer nada.
    //
    // O tamanho sai do teto do PERFURANTE e nao de um numero escrito a mao:
    // com o escalonamento das cartas (1, 2, 2 e 5) uma bala passa a atravessar
    // ate 10 inimigos, e uma lista menor que isso faria a bala voltar a acertar
    // o primeiro alvo depois de encher - o bug de novo, so que mais tarde.
    static const int maxHits = pierceTotalMax + 1;
    unsigned int hitIds[maxHits] = { 0 };
    int hitCount = 0;

    bool alreadyHit(unsigned int enemyId) const {
        for (int i = 0; i < hitCount; i++)
            if (hitIds[i] == enemyId)
                return true;

        return false;
    }

    void markHit(unsigned int enemyId) {
        if (hitCount < (int)(sizeof(hitIds) / sizeof(hitIds[0])))
            hitIds[hitCount++] = enemyId;
    }
};

// Toda entidade com movimento e IA próprios com objetivo de matar o player
struct Enemy {
    // Identidade unica e estavel deste inimigo. O indice no vetor nao serve:
    // ele muda quando um inimigo morre e sai da lista. A bala perfurante usa
    // isto para nao acertar o mesmo alvo duas vezes.
    unsigned int id = 0;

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

    // ---- CAMINHO ATE O PLAYER (A*) ----
    // Guardado em vetor fixo, e nao em std::vector: sao centenas de inimigos,
    // e cada um alocando e liberando memoria a cada recalculo seria um custo
    // escondido por frame. Depois da suavizacao um caminho raramente passa de
    // meia duzia de pontos, entao 12 sobra.
    Vector2 pathPoints[enemyPathCapacity];
    int pathCount = 0;        // pontos validos em pathPoints
    int pathIndex = 0;        // para qual deles ele esta indo agora
    float pathTimer = 0.0f;   // quanto falta para o caminho vencer
    Vector2 pathGoal = { 0.0f, 0.0f };   // onde o player estava quando foi calculado

    // Tempo que ainda falta da animacao de dano. Vale so para quem tem planilha
    // de dano (hoje, o esqueleto). E puramente visual: nao vira estado, nao
    // interrompe o ataque e nao para o inimigo de andar - fosse um EnemyState,
    // cada regra de movimento, ataque e morte teria de aprender a conviver com
    // ele, e um tranco de 0,26s nao justifica esse preco.
    float hitAnimTimer = 0.0f;

    // Carencia do poder ORBITA neste inimigo. E por inimigo, e nao global:
    // sem ela um orbe parado em cima de um zumbi o mataria em dois frames, e
    // com ela global um unico inimigo encostado bloquearia todos os outros.
    float orbitHitTimer = 0.0f;

    // O ULTIMO dano que este inimigo levou veio de um estilhaco? E o que
    // impede a reacao em cadeia: quem morre pelo estouro nao dispara outro.
    // Guarda a ultima fonte, e nao "ja foi tocado pelo estilhaco", porque um
    // inimigo ferido pelo estouro e morto a bala DEVE estourar normalmente.
    bool lastHitWasShrapnel = false;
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

// XpOrb vive em runProgression.h, junto do resto da progressao da run.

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

    // static constexpr, e nao const de instancia: assim estes valores servem
    // em expressao constante, e e isso que deixa o uiLayout.h montar os
    // retangulos de menu em tempo de compilacao a partir do centro da tela.
    // Ler GAME.screen.Width continua funcionando igual.
    struct WindowConfig {
        static constexpr int Width = 1280;
        static constexpr int Height = 720;
        static constexpr Vector2 Center = { Width / 2.0f, Height / 2.0f };
    };
    WindowConfig screen;

    // Mesma troca da WindowConfig, pelo mesmo motivo. MAP_W e TILE ja eram
    // static const, entao a conta toda e de compilacao: 157 * 32 = 5024.
    struct WorldConfig {
        static constexpr int Width = MAP_W * TILE;
        static constexpr int Height = MAP_H * TILE;
        static constexpr Vector2 Center = { Width / 2.0f, Height / 2.0f };
    };
    WorldConfig world;

    std::vector<Projectile> projectiles;
    std::vector<Enemy> enemies;
    std::vector<GoldDrop> goldDrops;
    std::vector<AxeDrop> axeDrops;
    std::vector<Impact> impacts;
    std::vector<DashTrail> dashTrails;
    std::vector<Afterimage> afterimages;
    bool axeOwned = false;
    bool axeDropped = false;
    float axeCooldownTimer = 0.0f;
    float axeSwingTimer = 0.0f;
    Vector2 axeSwingDirection = { 1.0f, 0.0f };
    int gold = 0;        // ouro total, gasto na arvore de status
    // Ouro ainda EM RISCO: coletado desde o ultimo deposito e sujeito a rampa.
    // Ele so entra no GAME.gold quando a run fecha.
    int runGold = 0;

    // Ouro ja GARANTIDO nesta run: depositado ao matar um chefe, e dali em
    // diante nao se perde mais, nem morrendo.
    int bankedGold = 0;

    // Mortes desde o ultimo deposito. E o que alimenta a rampa - zera junto
    // com o deposito, entao continuar depois de um chefe arrisca so o novo.
    int killsSinceBank = 0;

    // Sobra da reposicao por morte. Cada morte repoe enemyRespawnPerKill (0,5)
    // inimigo, e como inimigo e inteiro, o que nao fecha fica guardado aqui ate
    // a proxima morte. Mesma solucao do regenCarry da vida do player.
    float respawnCarry = 0.0f;

    // Revives que ainda restam NESTA run. Recarregado pelo nivel do ramo no
    // comeco de cada run.
    int revivesLeft = 0;

    // Quanto a ULTIMA run pagou, e quanto ela tinha juntado no total. Guardado
    // porque o cashOutRun zera tudo, e as telas de fim precisam mostrar a conta
    // DEPOIS dela ter sido fechada - sem isso o game over mostraria zero.
    int lastRunPayout = 0;
    int lastRunEarned = 0;
    // Mortes de inimigos NORMAIS (zumbi, lobo e o que vier). Chefe nao entra:
    // ele e consequencia da progressao, nao combustivel dela. Este numero move
    // a dificuldade da run E os gatilhos de minotauro, e e o que o HUD mostra.
    int normalEnemiesKilled = 0;
    int bossesSpawned = 0;

    // Chefes JA MORTOS. Separado do bossesSpawned porque sao perguntas
    // diferentes: um decide quando nasce o proximo, o outro decide quando a
    // run foi vencida.
    int bossesKilled = 0;

    // Fica de pe enquanto houver chefe vivo no mapa. Enquanto isso, matar
    // inimigo normal nao soma no contador - sem essa trava, o player podia
    // fugir do minotauro matando zumbi e chegar nas 200 mortes com o primeiro
    // chefe ainda vivo, juntando dois (ou tres) chefes na tela ao mesmo tempo.
    bool bossAlive = false;

    // Um chefe (que nao o terceiro) caiu neste frame e a tela de deposito
    // ainda nao abriu. Flag em vez de trocar o estado na hora porque a morte e
    // percebida la dentro do laco de limpeza, que ainda tem trabalho a fazer.
    bool bossScreenPending = false;

    // Quantas vezes a run ja foi vencida e continuada, e ha quanto tempo. O
    // relogio so anda depois da vitoria, e e ele que aperta a corda.
    int victoryLaps = 0;
    float victoryElapsed = 0.0f;

    // Poderes desta run: quais o player tem, em que nivel, e os relogios de
    // cada um.
    PowerRuntime powers;

    // Relogio das levas por tempo: conta para baixo e, ao chegar a zero, solta
    // uma leva e volta a contar pelo intervalo atual (que encurta com a run).
    float spawnTimer = 0.0f;

    // Dificuldade da run atual. Escolhida na tela que abre ao clicar JOGAR e
    // guardada no settings.txt, para vir ja marcada na proxima vez. Reiniciar
    // pela pausa nao pergunta de novo: repete a mesma.
    Difficulty difficulty = DIFFICULTY_NORMAL;

    // Experiencia, nivel e melhorias da partida atual. Tudo em runProgression.h:
    // o startGame chama run.reset() e a run nova nasce no nivel 1.
    RunProgress run;

    // Escala de tempo do mundo: 1.0 = normal. Na morte do player ela cai ate 0,
    // e tudo que anda/anima pelo mundo entra em camera lenta e congela junto.
    float worldTimeScale = 1.0f;
};
// Instância que guarda as configurações do jogo

// do codigo continua escrevendo player.attackPower, player.dashCooldown etc.
struct Players : PlayerRunStats {
    // Centro do mundo, escrito a partir das constantes em vez de ler
    // GAME.world.Center: um valor DEFAULT de struct nao pode depender de uma
    // variavel global que mora em outro arquivo. Mesma conta, mesmo numero
    // (157 * 32 / 2 = 2512). O startGame reescreve isto a cada run.
    Entity body = {.position = {
        GameStructure::MAP_W * GameStructure::TILE / 2.0f,
        GameStructure::MAP_H * GameStructure::TILE / 2.0f }};
    int attackLevel = 0;
    int defenseLevel = 0;
    int movementLevel = 0;

    // ramo do ouro: ainda sem nos na arvore, mas as formulas de drop ja leem daqui
    int goldLevel = 0;         // quantos nos do ramo do ouro ja foram comprados
    int goldDropLevel = 0;     // aumenta a CHANCE de dropar
    int goldAmountLevel = 0;   // aumenta a QUANTIDADE dropada

    // Ramos novos da arvore.
    int vitalityLevel = 0;     // vida maxima permanente
    int arcaneLevel = 0;       // dano magico permanente
    int experienceLevel = 0;   // xp ganho a mais
    int choiceLevel = 0;       // cartas a mais na tela de melhoria
    int reviveLevel = 0;       // revives por run

    // attackDelay (o intervalo entre tiros) fica no PlayerRunStats, porque uma
    // melhoria mexe nele. Este aqui e so o relogio: conta pra baixo e libera o
    // proximo disparo quando chega a zero.
    float attackTimer = 0.0f;

    // ---- DASH ----
    float dashDistance = 160.0f;   // o quao longe o dash leva, em pixels
    float dashDuration = 0.12f;    // tempo do deslize (curto: e pra ser um borrao)

    float dashTimer = 0.0f;        // tempo que falta do deslize (0 = nao esta dashando)
    float dashCooldownTimer = 0.0f;
    Vector2 dashDirection = { 0, 0 };
    float afterimageDistance = 0.0f;   // pixels desde a ultima silhueta solta
    float dashBarFade = 0.0f;          // opacidade da barrinha de dash

    // Brilho de cura tocando sobre o player. Visual puro: nao pausa nada, nao
    // mexe em stat nenhum e some sozinho ao acabar a animacao.
    bool healEffectPlaying = false;
    int healEffectFrame = 0;
    float healEffectTimer = 0.0f;

    // Invulnerabilidade. Ligada pelo dash E por levar dano; e um conceito
    // separado de proposito, para qualquer coisa futura usar o mesmo timer.
    float invulnerableTimer = 0.0f;
    // Carencia depois de levar um golpe. Ficou em ZERO de proposito: com os
    // 0,8s de antes, estar cercado por cinco inimigos custava o mesmo que
    // estar de frente para um so, e deixar-se cercar virava a jogada certa.
    // Agora cada golpe que conecta machuca, e sair do meio da horda e o que
    // mantem vivo. A invulnerabilidade do DASH nao passa por aqui: ela e
    // marcada direto no invulnerableTimer e continua valendo.
    float hitInvulnerability = 0.0f;

    // Quanto tempo o player pisca de vermelho ao levar dano. Separado da
    // carencia justamente porque uma coisa e o aviso e outra e a regra.
    float hitFlashTime = 0.18f;

    // So o VISUAL do dano: diz ao desenho se pisca em vermelho (golpe) ou em
    // branco translucido (dash).
    float hitFlashTimer = 0.0f;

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

struct PlayerSprites {
    Texture2D idle;
    Texture2D run;
    Texture2D attack;
    Texture2D dead;
    Vector2 offset = { 4.0f, 0.0f };    // ajuste do boneco dentro do frame
};

// Geometria de UMA planilha de animacao.
//
// Ate o esqueleto chegar, toda planilha de inimigo era 128x128 com o boneco
// centrado, e quem desenhava podia usar 128 na marra. As do esqueleto mudam de
// tamanho de quadro A CADA animacao (24x32 parado, 43x37 atacando), entao o
// tamanho do quadro passou a vir junto com a planilha.
//
// So o tamanho nao bastaria: desenhar o quadro centrado faria o esqueleto
// saltar de lugar na troca de animacao, porque o quadro de ataque e largo por
// causa da ARMA e o corpo nao fica no meio dele. Por isso cada planilha carrega
// tambem a sua ancora: o ponto do quadro que o desenho prega sempre no mesmo
// lugar do mundo. Com a ancora certa, o boneco fica firme e so a arma varre.
struct SpriteFrame {
    float width  = 128.0f;
    float height = 128.0f;

    float anchorX = 64.0f;    // coluna do centro do CORPO dentro do quadro
    float anchorY = 128.0f;   // linha que encosta no chao (base do quadro)
};

struct EnemySprites {
    Texture2D walk;
    Texture2D idle;
    Texture2D attack;
    Texture2D dead;
    int walkFrames = 1;
    int idleFrames = 1;
    int attackFrames = 1;
    int deadFrames = 1;

    // Planilha de dano. So o esqueleto tem, por enquanto; nos outros fica com
    // hitFrames = 0, e quem desenha simplesmente nao troca para ela.
    Texture2D hit;
    int hitFrames = 0;

    // Geometria de cada animacao. O padrao ja e o 128x128 centrado de antes,
    // entao zumbi, lobo e minotauro continuam valendo sem configurar nada.
    SpriteFrame walkGeometry;
    SpriteFrame idleGeometry;
    SpriteFrame attackGeometry;
    SpriteFrame deadGeometry;
    SpriteFrame hitGeometry;

    // Quanto a planilha e esticada na tela, e a que distancia abaixo da posicao
    // do inimigo fica o chao em que ele pisa. Os dois substituem o antigo
    // "spriteSize" chaveado por tipo dentro do desenho.
    float drawScale    = 0.75f;   // 96/128: o tamanho em que o zumbi ja aparecia
    float groundOffset = 48.0f;

    // Quanto dura CADA quadro deste inimigo. Era um 0,1s unico para todo mundo,
    // o que funcionava com planilhas de 4 a 12 quadros. A de ataque do
    // esqueleto tem 18: no ritmo antigo, um golpe levaria 1,8s e ele quase nao
    // conseguiria atacar.
    float animDuration = 0.1f;
};


// Quanto tempo o inimigo mostra a planilha de dano depois de levar um tiro.
// Curto de proposito: e um tranco, nao uma pausa.
inline constexpr float enemyHitAnimTime = 0.26f;

// Para quem NAO tem planilha de dano (zumbi, lobo, minotauro) a reacao e
// desenhada por codigo: pisca vermelho e volta ao normal em fade, do mesmo
// jeito que o player. Mais curto que a planilha porque e so um pisca.
inline constexpr float enemyHitFlashTime = 0.18f;

// Quanto dura cada quadro do risco da bala. Curto: sao 6 quadros e a bala vive
// menos de um segundo, entao o risco tem que tremer rapido para dar o efeito.
inline constexpr float projectileFrameDuration = 0.04f;

// O quanto o risco da bala e ampliado na tela. A planilha e de 32x32 com o
// risco ocupando 16x4 pixels dentro dela: em 1x aquilo some no meio da horda.
// Em 1,5x ele fica com 24x6 na tela - da para acompanhar o tiro sem o risco
// tapar o que esta na frente do player.
inline constexpr float projectileDrawScale = 1.5f;


struct EffectsSprites {
    Texture2D coin;
    Texture2D axe;

    Texture2D hitSpark;
    int hitSparkFrames = 4;   // hit_spark_burst.png: 64x16 = 4 frames de 16x16

    Texture2D dashTrail;
    int dashTrailFrames = 8;  // player_dash.png: 1024x128 = 8 frames de 128x128

    Texture2D levelUp;
    int levelUpFrames = 8;    // level_up_burst.png: 256x32 = 8 frames de 32x32

    // projectile_tracer.png: 192x32 = 6 frames de 32x32. O risco fica deitado
    // dentro do quadro apontando para a DIREITA, entao desenhar e so girar o
    // quadro pelo angulo da direcao da bala.
    Texture2D projectile;
    int projectileFrames = 6;

    // heal_orb.png: 192x32 = 6 quadros de 32x32 (o orbe no chao)
    Texture2D healOrb;
    int healOrbFrames = 6;

    // heal_sparkle.png: 96x16 = 6 quadros de 16x16 (o brilho sobre o player)
    Texture2D healSparkle;
    int healSparkleFrames = 6;

    // lightning_strike.png: 80x16 = 5 quadros de 16x16
    Texture2D lightning;
};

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

// Item da fila de desenho ordenada por Y. Ver o bloco "ORDENACAO POR Y" no
// desenho do mundo.
enum DrawKind { DRAW_PROP, DRAW_ENEMY, DRAW_PLAYER };

struct DrawItem {
    float sortY;     // o PE do objeto: quem tem o pe mais embaixo fica na frente
    DrawKind kind;
    int index;       // posicao no vetor correspondente ao kind
};

// ---------------------------------------------------------------------------
// O ENCAIXE DOS 1280x720 NA JANELA (LETTERBOX)
// ---------------------------------------------------------------------------
// Os tres numeros que levam a resolucao virtual ao tamanho atual da janela:
// quanto esticar, e quanto sobra de barra preta de cada lado.
//
// Viram struct em vez de tres locais do main() porque sao usados em DOIS
// lugares separados por meio laco - o fitViewportToWindow(), no topo, que os
// calcula e desfaz a escala no mouse; e o drawGameTexture(), no fim, que
// estica a textura. Os dois tem que concordar, e com a struct a concordancia
// e estrutural, em vez de "tres locais que continuam no escopo".
struct ViewportFit {
    float scale;     // fator que leva 1280x720 ao tamanho da janela
    float offsetX;   // barra preta a esquerda (e a direita)
    float offsetY;   // barra preta em cima (e embaixo)
};

#endif   // GAME_TYPES_H