#include "raylib.h"
#include "raymath.h"
#include "debug.h"
#include "skillTreeDescriptions.h"
#include "worldGeneration.h"
#include "runProgression.h"   // xp, nivel e melhorias da run
#include "Pathfinding.h"      // A* e linha de visada, para a perseguicao
#include "Powers.h"           // poderes da run: o eixo que fere varios de uma vez
#include <algorithm>   // sort, para a ordenacao por Y do desenho
#include <math.h>
#include <stdio.h>   // sscanf, para ler o settings.txt; remove, para apagar o save
#include <string.h>  // strstr e strlen, para achar cada chave dentro do save
#include <vector>
#include <random>
#include <ctime>


using namespace std;

/*
    TODO (a lista do autor, de quando o projeto comecou):
        - Sistema de itens
        - criar diferentes tipos de projéteis
        - criar armas corpo a corpo
        - adicionar música "Never Gonna Give You Up - 8 bit" como easter egg
        - criar a geração de fases do mundo
        - criar sistema de xp e levels          <- feito
        - criar geração de poderes aleatórios a cada level novo   <- feito
*/

// ---- MODULOS DO JOGO ----
// O que era um main.cpp de 7000 linhas virou estes
// modulos. Cada header diz, no topo, o que ele cobre.
#include "gameTypes.h"
#include "gameState.h"
#include "worldCollision.h"
#include "sprites.h"
#include "combat.h"
#include "economy.h"
#include "enemies.h"
#include "saveFile.h"
#include "uiWidgets.h"
#include "uiLayout.h"
#include "tuning.h"
#include "instructionsContent.h"



// Tempo do frame ja multiplicado pela escala do mundo.





// FIM DAS STRUCTS
//------------------------------------------------------------------------------------------
//------------------------------------------------------------------------------------------

// definicao do saveGame fica mais abaixo, junto do resto do save.
void saveGame();
// achou lugar livre - perto da borda do mapa boa parte do anel cai na agua ou
//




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

    // Reserva inicial do vetor. A quantidade que a run realmente usa sai da
    // dificuldade escolhida, no startGame; aqui e so uma folga de memoria.
    GAME.enemies.reserve(enemyPopulationCap);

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

    // Todo o carregamento de textura mudou para loadGameSprites(), no
    // sprites.cpp: eram quase duzentas linhas de LoadTexture no meio do main().
    loadGameSprites();

    Camera2D camera = {0};

    camera.target = (Vector2){player.body.position.x, player.body.position.y};
    camera.offset = GAME.screen.Center;
    camera.rotation = 0.0f;
    camera.zoom = 1.0f;

    float frameDuration = 0.1f;
    // ---- ONDE OS NUMEROS MORAM AGORA ----
    // Nada de constante de ajuste neste arquivo. Elas estao em quatro lugares,
    // por assunto:
    //   tuning.h          sensacao: tempo de animacao, tamanho de efeito,
    //                     coleta de ouro, golpe do machado
    //   uiLayout.h        posicao e tamanho de janela, painel e botao
    //   runProgression.h  balanceamento: vida, dano, custo, dificuldade, ouro
    //   Powers.h          os seis poderes e as escalas de cada nivel
    // O texto da tela de instrucoes esta no instructionsContent.h.
    // O que fica aqui dentro do main() e ESTADO que muda durante a partida.

    // O dano da machadada nao e mais constante: sai de axeDamage(player), que
    // escala com o ataque fisico. No attackPower de fabrica da os mesmos 30.
    float gameOverFadeTimer = 0.0f;



    const Rectangle menuSettingsButton = {
        GAME.screen.Center.x - menuButtonW / 2.0f,
        menuButtonTop + menuButtonStep * 3, menuButtonW, menuButtonH
    };
    const Rectangle quitButton = {
        GAME.screen.Center.x - menuButtonW / 2.0f,
        menuButtonTop + menuButtonStep * 4, menuButtonW, menuButtonH
    };


    bool quitRequested = false;   // botao SAIR: encerra o loop no fim do frame

    int instructionPage = 0;   // pagina aberta no momento

    // De onde a tela de configuracoes foi aberta: e para ca que o VOLTAR e o ESC
    // devolvem o jogador. Evita precisar de um estado separado so para o menu.
    GameState settingsReturnState = PAUSED;
    const Vector2 statusTreeCenter = { 700.0f, 430.0f };
    // ---------------- A ARVORE, COMO DADO ----------------
    // Antes eram cinco vetores de posicao soltos, com o desenho, o clique e o
    // tooltip repetidos ramo a ramo. Para chegar a nove ramos isso teria que
    // ser escrito nove vezes em quatro lugares - entao virou tabela: cada ramo
    // diz onde comeca, para onde cresce e quanto custa, e um laco so trata
    // todos. Ramo novo agora e uma linha aqui e uma no skillTreeDescriptions.
    //
    // Os cinco ramos antigos mantiveram o ANGULO em que ja estavam (eles
    // abrem em leque pela metade de cima); os quatro novos ocupam a metade de
    // baixo, que estava vazia. O espacamento encolheu de ~110 para 48 porque
    // agora sao ate seis nos por ramo no lugar de tres, e o fundo da arvore
    // tem 1376x768.
    const float statusNodeRadius = 12.0f;
    const float skillNodeSpacing = 48.0f;

    const int attackCosts[]     = { 10, 20, 30, 50, 80, 120 };
    const int defenseCosts[]    = { 10, 20, 30, 50, 80, 120 };
    const int movementCosts[]   = { 10, 20, 30, 50, 80, 120 };
    const int weaponsCosts[]    = { 10, 20, 30 };
    const int goldCosts[]       = { 5, 15, 25, 40, 65, 100 };   // sempre o mais barato
    const int vitalityCosts[]   = { 10, 20, 30, 50, 80, 120 };
    const int arcaneCosts[]     = { 10, 20, 30, 50, 80, 120 };
    const int experienceCosts[] = { 40, 70, 110, 160 };
    const int choiceCosts[]     = { 120, 260 };
    const int reviveCosts[]     = { 200 };

    struct SkillBranchInfo {
        SkillBranch id;
        int* level;            // aponta para o campo do player; nullptr = nao compravel
        const int* costs;
        int costCount;         // quantos custos a tabela acima tem de verdade
        float angleDegrees;    // direcao em que o ramo cresce, a partir do centro
        float firstRadius;     // distancia do centro ate o primeiro no
        Texture2D* icon;       // nullptr = no sem icone
    };

    // Quantos nos este ramo REALMENTE tem. O tamanho vem do descricoes, mas
    // nunca passa do numero de custos escritos aqui: se alguem acrescentar um
    // no la e esquecer o preco aqui, o ramo fica um no menor em vez de ler
    // memoria fora da tabela.
    auto skillBranchNodes = [](const SkillBranchInfo& branch) {
        const int declared = getSkillNodeCount(branch.id);
        return declared < branch.costCount ? declared : branch.costCount;
    };

    const SkillBranchInfo skillBranches[] = {
        { SKILL_ATTACK,     &player.attackLevel,     attackCosts,     6, -112.0f, 130.0f, &uiTextures.attackStatsIcon  },
        { SKILL_GOLD,       &player.goldLevel,       goldCosts,       6,  -90.0f, 160.0f, &uiTextures.luckStatsIcon    },
        { SKILL_WEAPONS,    nullptr,                 weaponsCosts,    3,  -65.0f, 143.0f, nullptr           },
        { SKILL_DEFENSE,    &player.defenseLevel,    defenseCosts,    6, -158.0f, 108.0f, &uiTextures.defenseStatsIcon },
        { SKILL_MOVEMENT,   &player.movementLevel,   movementCosts,   6,  -22.0f, 108.0f, &uiTextures.speedStatsIcon   },
        { SKILL_VITALITY,   &player.vitalityLevel,   vitalityCosts,   6,   25.0f, 130.0f, nullptr           },
        { SKILL_ARCANE,     &player.arcaneLevel,     arcaneCosts,     6,  -135.0f, 150.0f, nullptr          },
        { SKILL_EXPERIENCE, &player.experienceLevel, experienceCosts, 4,   70.0f, 130.0f, nullptr           },
        { SKILL_CHOICE,     &player.choiceLevel,     choiceCosts,     2,  110.0f, 130.0f, nullptr           },
        { SKILL_REVIVE,     &player.reviveLevel,     reviveCosts,     1,  155.0f, 130.0f, nullptr           },
    };
    const int skillBranchCount = (int)(sizeof(skillBranches) / sizeof(skillBranches[0]));

    // Posicao de um no: anda em linha reta na direcao do ramo. Calcular em vez
    // de escrever a mao e o que torna "mais um no" uma mudanca de um numero.
    auto skillNodePosition = [&](const SkillBranchInfo& branch, int node) {
        const float radians = branch.angleDegrees * DEG2RAD;
        const float distance = branch.firstRadius + skillNodeSpacing * node;

        return Vector2{
            statusTreeCenter.x + cosf(radians) * distance,
            statusTreeCenter.y + sinf(radians) * distance
        };
    };

    // Ganho de cada nivel. Estao nomeados porque as descricoes do tooltip leem
    // daqui: mudando o balanceamento, o texto muda junto sozinho.
    const int attackPowerPerLevel = 5;
    const int defensePerLevel = 5;

    // Ramos novos. Vitalidade e o buraco mais obvio que a arvore tinha: sem
    // ela a vida base de 100 era o teto de erro do player a run inteira.
    const int healthPerVitalityLevel = 15;
    const int magicPowerPerLevel = 5;   // irmao do attackPowerPerLevel
    const int xpPercentPerLevel = 12;
    const int revivePercent = 40;

    // Folego depois de levantar. Sem ele a mesma horda que matou o player o
    // mata de novo no frame seguinte, e a carga some sem ele ver que existiu.
    const float reviveInvulnerability = 2.0f;
    // Ganho de velocidade de CADA no do ramo de movimento, em ordem. Virou
    // tabela porque os nos deixaram de valer todos a mesma coisa: o ultimo e
    // o salto grande, os dois primeiros sao degraus curtos.
    // Um ganho por NO, e nao um valor unico vezes o nivel: os degraus sao
    // diferentes de proposito. Os tres ultimos sao menores que o terceiro
    // porque o player ja corre muito ali - somando tudo da +3,0 em cima dos
    // 3,8 de base, e o inimigo mais rapido do jogo (fora pos-vitoria) e 3,7.
    const float movementSpeedPerLevel[SKILL_MAX_NODES] =
        { 0.4f, 0.5f, 1.0f, 0.3f, 0.35f, 0.45f };

    const SkillValues skillValues = {
        .attackPerLevel = attackPowerPerLevel,
        .magicPerLevel = magicPowerPerLevel,
        .defensePerLevel = defensePerLevel,
        .speedPerLevel = movementSpeedPerLevel[0],   // trocado por no no tooltip
        .goldChancePerLevel = (int)(goldDropChancePerLevel * 100.0f),
        .goldAmountPerLevel = goldValuePerLevel,
        .healthPerLevel = healthPerVitalityLevel,
        .xpPercentPerLevel = xpPercentPerLevel,
        .revivePercent = revivePercent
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
        player.magicPower  = playerDefaults.magicPower  + player.arcaneLevel * magicPowerPerLevel;
        player.defense     = playerDefaults.defense     + player.defenseLevel * defensePerLevel;
        player.speed       = playerDefaults.speed;

        // Cada no comprado soma o SEU ganho, e nao um valor unico vezes o
        // nivel: os tres degraus do ramo de movimento sao diferentes.
        for (int i = 0; i < player.movementLevel && i < SKILL_MAX_NODES; i++)
            player.speed += movementSpeedPerLevel[i];

        // Vitalidade sobe o teto de vida. A vida ATUAL nao e mexida aqui: quem
        // enche a barra no inicio da run e o startGame, e no meio da run este
        // caminho nem roda.
        player.maxHealthPoints = playerDefaults.maxHealthPoints +
            player.vitalityLevel * healthPerVitalityLevel;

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
        player.vitalityLevel = 0;
        player.arcaneLevel = 0;
        player.experienceLevel = 0;
        player.choiceLevel = 0;
        player.reviveLevel = 0;
        applySkillLevels();   // devolve os stats para a base

        if (FileExists(saveFilePath))
            remove(saveFilePath);

        saveResetMessageTimer = 2.5f;
    };

    // ---------------- TELA DE MELHORIA DE NIVEL ----------------
    // Tres cartas lado a lado, centralizadas nos 1280x720.
    // As cartas deixaram de ser tres fixas: o ramo ESCOLHA da arvore acrescenta
    // uma quarta e uma quinta. Com mais cartas elas estreitam para caber nos
    // 1280 - por isso a posicao e calculada em vez de escrita a mao.
    Rectangle levelUpCards[levelUpMaxCards] = {};

    auto layoutLevelUpCards = [&](int count) {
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
            levelUpCards[i] = { startX + (width + gap) * i, 200.0f, width, 300.0f };
    };

    layoutLevelUpCards(levelUpBaseCards);

    // Esta aberto o quadro de status na tela de melhoria? Fica fora do
    // GameStructure porque e estado de interface, nao de jogo: fechar o jogo
    // com ele aberto nao muda nada.
    bool levelUpStatsOpen = false;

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
    auto drawRunStatsPanel = [&](Rectangle area) {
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
    };



    // Sorteia 3 melhorias DISTINTAS entre as disponiveis e abre a tela. Nao
    // mexe no worldTimeScale: o congelamento vem do proprio gameState, que e
    // como a pausa ja funciona.
    // A tela e de PODER de powerLevelInterval em powerLevelInterval niveis, e
    // de status no resto. Fica fora da lambda porque o desenho e o clique
    // tambem precisam saber de que tipo e a tela aberta.
    bool levelUpIsPower = false;

    auto openLevelUpScreen = [&]() {
        // Qual nivel esta tela esta pagando. Com dois niveis na fila, a
        // primeira tela e do nivel mais baixo - usar o run.level direto faria
        // as duas telas acharem que sao do nivel final.
        const int screenLevel = GAME.run.level - GAME.run.pendingLevelUps + 1;

        // Quantas cartas esta tela mostra: tres, mais uma por no do ramo
        // ESCOLHA ja comprado.
        const int cardCount = levelUpBaseCards + player.choiceLevel;

        GAME.run.choiceCount = cardCount < levelUpMaxCards ? cardCount : levelUpMaxCards;
        layoutLevelUpCards(GAME.run.choiceCount);

        levelUpIsPower = (powerLevelInterval > 0) &&
                         (screenLevel % powerLevelInterval == 0);

        if (levelUpIsPower) {
            // A semente vem do estado da run, entao duas telas seguidas nao
            // sorteiam a mesma coisa.
            unsigned int seed = (unsigned int)(
                GAME.run.level * 7919u + GAME.normalEnemiesKilled * 104729u +
                (unsigned int)(GAME.run.elapsed * 1000.0f) + 1u);

            if (rollPowerChoices(GAME.powers, GAME.run.choices, cardCount, seed) == 0) {
                // Slots cheios e tudo no maximo: nao ha poder a oferecer, e a
                // tela volta a ser de status em vez de abrir vazia.
                levelUpIsPower = false;
            }
        }

        if (!levelUpIsPower)
            rollUpgradeChoices(GAME.run, player, gen, GAME.run.choiceCount);

        GAME.run.selected = -1;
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
        float scaledWidth = uiTextures.skillTreeBackground.width * skillTreeZoom;
        float scaledHeight = uiTextures.skillTreeBackground.height * skillTreeZoom;
        float baseLeft = GAME.screen.Center.x - statusTreeCenter.x * skillTreeZoom;
        float baseTop = GAME.screen.Center.y - statusTreeCenter.y * skillTreeZoom;
        float minPanX = GAME.screen.Width - scaledWidth - baseLeft;
        float maxPanX = -baseLeft;
        float minPanY = GAME.screen.Height - scaledHeight - baseTop;
        float maxPanY = -baseTop;
        skillTreePan.x = Clamp(skillTreePan.x, minPanX, maxPanX);
        skillTreePan.y = Clamp(skillTreePan.y, minPanY, maxPanY);
    };


    Rectangle difficultyCards[DIFFICULTY_COUNT];

    for (int i = 0; i < DIFFICULTY_COUNT; i++)
        difficultyCards[i] = {
            difficultyFirstCardX + (difficultyCardW + difficultyCardGap) * i,
            difficultyCardY, difficultyCardW, difficultyCardH
        };


    // Cor de cada modo: verde calmo, azul neutro, vermelho de aviso.
    const Color difficultyColors[DIFFICULTY_COUNT] = {
        (Color){  60, 140,  70, 255 },
        (Color){  45,  90, 160, 255 },
        (Color){ 150,  55,  55, 255 }
    };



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
        SpriteFrame geometry = sprites.walkGeometry;

        // ---- REACAO AO DANO, PARA QUEM NAO TEM PLANILHA DE DANO ----
        // O esqueleto tem uma planilha propria e ela e usada mais abaixo. O
        // resto ganha a reacao por codigo: o sprite vai a vermelho na hora do
        // golpe e volta ao normal em fade.
        //
        // O fade sai da propria contagem do timer: cheio = vermelho, zerado =
        // normal. Verde e azul caem juntos e o vermelho fica, que e o que
        // escurece a figura puxando para o vermelho em vez de so clarear.
        Color tint = WHITE;

        if (sprites.hitFrames <= 0 && enemy.hitFlashTimer > 0.0f) {
            const float flash =
                Clamp(enemy.hitFlashTimer / enemyHitFlashTime, 0.0f, 1.0f);

            tint.g = (unsigned char)(255.0f * (1.0f - flash));
            tint.b = (unsigned char)(255.0f * (1.0f - flash));
        }

        if (enemy.enemyState == EnemyState::DYING) {
            enemyTexture = sprites.dead;
            geometry = sprites.deadGeometry;
            currentFrame = enemy.deathFrame;

            // Quem nao tem planilha de morte propria (o lobo, por enquanto)
            // congela num frame parado e some em fade.
            if (sprites.deadFrames <= 1)
                tint = Fade(tint,
                    1.0f - Clamp(enemy.deathHoldTimer / getEnemyDeathHoldTime(enemy.type),
                        0.0f, 1.0f));
        } else if (enemy.enemyState == EnemyState::ATTACKING) {
            enemyTexture = sprites.attack;
            geometry = sprites.attackGeometry;
            currentFrame = enemy.attackFrame;
        } else if (sprites.hitFrames > 0 && enemy.hitAnimTimer > 0.0f) {
            // Tomou dano ha pouco E tem planilha de dano: mostra o tranco.
            // Vem DEPOIS do ataque de proposito: trocar a planilha no meio do
            // golpe esconderia um ataque que ainda vai machucar o player.
            //
            // A duracao e fixa e nao sai do frameDuration geral - os 8 quadros
            // do esqueleto a 0,1s levariam quase um segundo, e o tranco viraria
            // uma parada no meio da caminhada.
            enemyTexture = sprites.hit;
            geometry = sprites.hitGeometry;

            const float played =
                1.0f - Clamp(enemy.hitAnimTimer / enemyHitAnimTime, 0.0f, 1.0f);

            currentFrame = (int)(played * sprites.hitFrames);

            if (currentFrame >= sprites.hitFrames)
                currentFrame = sprites.hitFrames - 1;
        } else if (enemy.enemyState == EnemyState::IDLE || !enemy.movedThisFrame) {
            // Tambem cai aqui quem ESTA em ROAMING/SEARCHING mas nao saiu do
            // lugar neste frame (espremido contra uma arvore, por exemplo).
            // Sem isso ele corre parado.
            enemyTexture = sprites.idle;
            geometry = sprites.idleGeometry;
            currentFrame = enemy.walkFrame % sprites.idleFrames;
        }

        Rectangle enemySource = {
            currentFrame * geometry.width, 0.0f,
            geometry.width, geometry.height
        };

        // ---------------- ANCORAGEM ----------------
        // O ponto (anchorX, anchorY) da planilha cai SEMPRE no mesmo lugar do
        // mundo: a coluna do corpo em cima da posicao do inimigo, e a base do
        // quadro no chao em que ele pisa. E isto, e nao o tamanho do quadro,
        // que segura o boneco no lugar quando a animacao troca para uma
        // planilha de outro tamanho.
        const float scale = sprites.drawScale;
        const float groundY = enemy.body.position.y + sprites.groundOffset;

        // Espelhado, a ancora espelha junto: o que estava a anchorX da borda
        // esquerda passa a estar a essa distancia da DIREITA. Sem esta conta o
        // esqueleto saltaria de lado toda vez que trocasse de direcao.
        float anchorX = geometry.anchorX;

        if (enemy.facingLeft) {
            enemySource.width = -enemySource.width;
            anchorX = geometry.width - geometry.anchorX;
        }

        Rectangle enemyDestination = {
            enemy.body.position.x - anchorX * scale,
            groundY - geometry.anchorY * scale,
            geometry.width * scale,
            geometry.height * scale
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

        // ---------------- DESENHO DOS PODERES ----------------
        // Tudo aqui e desenhado com formas, nao com sprite: ainda nao ha arte
        // para os poderes, e um circulo bem colocado comunica o alcance melhor
        // que um placeholder quadrado. Trocar por planilha depois e mexer so
        // neste bloco.
        {
            const PowerRuntime& powers = GAME.powers;
            const Vector2 center = {
                player.body.position.x,
                player.body.position.y + 12.0f   // na altura do corpo, nao da cabeca
            };

            // ---- AURA ----
            if (powers.level[POWER_AURA] > 0) {
                const float radius = auraRadius[powers.level[POWER_AURA] - 1];

                // O circulo fica sempre visivel (e o alcance, e o player precisa
                // saber onde ele termina) e pulsa no tique.
                const float pulse = powers.auraFlash > 0.0f ? 0.30f : 0.12f;

                DrawCircleV(center, radius, Fade((Color){ 120, 90, 255, 255 }, pulse * 0.35f));
                DrawCircleLinesV(center, radius, Fade((Color){ 170, 140, 255, 255 }, 0.5f + pulse));
            }

            // ---- ORBITA ----
            if (powers.level[POWER_ORBIT] > 0) {
                const int level = powers.level[POWER_ORBIT];
                const int orbs = orbitOrbCount[level - 1];
                const float radius = orbitRadius[level - 1];

                for (int orb = 0; orb < orbs; orb++) {
                    const float angle = powers.orbitAngle + (2.0f * PI * orb) / orbs;
                    const Vector2 spot = {
                        center.x + cosf(angle) * radius,
                        center.y + sinf(angle) * radius
                    };

                    DrawCircleV(spot, orbitOrbSize, (Color){ 255, 200, 90, 255 });
                    DrawCircleV(spot, orbitOrbSize * 0.5f, WHITE);
                }
            }

            // ---- CHICOTE ----
            if (powers.whipFlash > 0.0f && powers.level[POWER_WHIP] > 0) {
                const float length = whipLength[powers.level[POWER_WHIP] - 1];
                const float fade = powers.whipFlash / whipFlashTime;

                for (int side = 0; side < 2; side++) {
                    const float startX = side == 0 ? center.x : center.x - length;

                    DrawRectangleRec(
                        (Rectangle){ startX, center.y - whipHeight / 2.0f,
                                     length, whipHeight },
                        Fade((Color){ 255, 240, 180, 255 }, 0.45f * fade));
                }
            }

            // ---- SOPRO DE DRAGAO ----
            if (powers.dragonFlash > 0.0f && powers.level[POWER_DRAGON_BREATH] > 0) {
                const float range = dragonRange[powers.level[POWER_DRAGON_BREATH] - 1];
                const float fade = powers.dragonFlash / dragonFlashTime;

                // DrawCircleSector mede o angulo em graus a partir do eixo x,
                // que e a mesma referencia do atan2 usado para mirar.
                const float middle =
                    atan2f(powers.dragonDirection.y, powers.dragonDirection.x) * RAD2DEG;

                DrawCircleSector(center, range,
                    middle - dragonHalfAngle, middle + dragonHalfAngle, 24,
                    Fade((Color){ 255, 140, 40, 255 }, 0.45f * fade));
            }

            // ---- ESTILHACO ----
            if (powers.shrapnelFlash > 0.0f) {
                const float fade = powers.shrapnelFlash / shrapnelFlashTime;

                // Cresce enquanto some: um estouro que se abre le melhor que um
                // circulo fixo piscando.
                const float radius = powers.shrapnelRadiusDrawn * (1.3f - 0.3f * fade);

                DrawCircleV(powers.shrapnelAt, radius,
                    Fade((Color){ 255, 120, 60, 255 }, 0.35f * fade));
                DrawCircleLinesV(powers.shrapnelAt, radius,
                    Fade((Color){ 255, 200, 120, 255 }, fade));
            }

            // ---- RELAMPAGO ----
            if (powers.lightningFlash > 0.0f) {
                // O quadro sai do quanto do tempo de tela ja passou, e nao de
                // um contador proprio: a animacao termina exatamente junto com
                // o brilho, sem sobrar quadro nem faltar.
                const float played =
                    1.0f - Clamp(powers.lightningFlash / lightningFlashTime, 0.0f, 1.0f);

                int frame = (int)(played * lightningFrames);
                if (frame >= lightningFrames)
                    frame = lightningFrames - 1;

                const float frameSize = (float)effectsSprites.lightning.height;
                const float drawSize = frameSize * lightningDrawScale;

                // Base do quadro no chao do alvo: o raio DESCE, entao e o pe
                // dele que tem de marcar onde bateu. Centralizar deixaria o
                // impacto pairando acima do inimigo.
                DrawTexturePro(
                    effectsSprites.lightning,
                    (Rectangle){ frame * frameSize, 0.0f, frameSize, frameSize },
                    (Rectangle){ powers.lightningTo.x, powers.lightningTo.y + 26.0f,
                                 drawSize, drawSize },
                    (Vector2){ drawSize / 2.0f, drawSize },
                    0.0f,
                    WHITE);
            }
        }

        // Brilho de level up, por cima do player. Os 32px da planilha sao
        // ampliados ao tamanho do sprite do player, senao o efeito ficaria
        // perdido no meio dele.
        if (GAME.run.effectPlaying) {
            DrawTexturePro(
                effectsSprites.levelUp,
                (Rectangle){ GAME.run.effectFrame * 32.0f, 0.0f, 32.0f, 32.0f },
                (Rectangle){ player.body.position.x, player.body.position.y,
                             levelUpEffectSize, levelUpEffectSize },
                (Vector2){ levelUpEffectSize / 2.0f, levelUpEffectSize / 2.0f },
                0.0f,
                WHITE
            );
        }

        // Brilho de cura, por cima do player. Menor que o de level up: e um
        // aviso, nao uma comemoracao.
        if (player.healEffectPlaying) {
            const float sparkleFrameSize =
                (float)effectsSprites.healSparkle.height;

            DrawTexturePro(
                effectsSprites.healSparkle,
                (Rectangle){ player.healEffectFrame * sparkleFrameSize, 0.0f,
                             sparkleFrameSize, sparkleFrameSize },
                (Rectangle){ player.body.position.x, player.body.position.y,
                             healEffectSize, healEffectSize },
                (Vector2){ healEffectSize / 2.0f, healEffectSize / 2.0f },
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
        GAME.normalEnemiesKilled = 0;
        GAME.bossesSpawned = 0;
        GAME.bossesKilled = 0;
        GAME.bossAlive = false;
        GAME.bossScreenPending = false;
        GAME.bankedGold = 0;
        GAME.killsSinceBank = 0;
        GAME.respawnCarry = 0.0f;
        GAME.revivesLeft = player.reviveLevel;   // recarrega a cada run
        GAME.victoryLaps = 0;
        GAME.victoryElapsed = 0.0f;
        GAME.powers.reset();   // nenhum poder atravessa de uma run para a outra

        // Primeira leva so depois do intervalo cheio: a run comeca com os
        // inimigos iniciais e da um respiro antes da horda engrossar.
        GAME.spawnTimer = enemySpawnInterval(0, 0.0f);

        // Primeiro orbe de vida sorteado como todos os outros. O reset do
        // RunProgress zera a lista; o relogio e sorteado aqui, que e onde mora
        // o gerador.
        {
            uniform_real_distribution<float> ranFirstOrb(
                healthOrbSpawnMin, healthOrbSpawnMax);
            GAME.run.healthOrbTimer = ranFirstOrb(gen);
        }

        // ---------------- RESET DA PROGRESSAO DA RUN ----------------
        // Toda run comeca no nivel 1, sem xp e sem nenhuma melhoria de nivel.
        GAME.run.reset();

        // Ataque, defesa e velocidade voltam a ser SO o que a loja comprou: o
        // applySkillLevels recalcula a partir dos niveis salvos, apagando
        // qualquer ganho de nivel da run anterior.
        applySkillLevels();

        // Os demais nao passam pela loja, entao voltam ao valor de fabrica do
        // struct - tirado de um Players novo em vez de numeros repetidos aqui,
        // para nao sair de sincronia se os padroes mudarem.
        const Players playerDefaults;

        // maxHealthPoints NAO entra nesta lista: ele passou a vir da arvore
        // (ramo VITALIDADE) e quem o calcula e o applySkillLevels, logo acima.
        // Zerar aqui apagaria o ramo inteiro em silencio - a vida voltaria a
        // 100 toda run e o player nunca entenderia por que pagou por ela.
        player.attackDelay      = playerDefaults.attackDelay;
        player.dashCooldown     = playerDefaults.dashCooldown;
        player.projectileCount  = playerDefaults.projectileCount;
        player.projectilePierce = playerDefaults.projectilePierce;
        player.dashDamage       = playerDefaults.dashDamage;
        player.lifeSteal        = playerDefaults.lifeSteal;
        player.magnetScale      = playerDefaults.magnetScale;
        player.damageScale      = playerDefaults.damageScale;
        player.healthRegen      = playerDefaults.healthRegen;
        player.regenCarry       = playerDefaults.regenCarry;
        player.projectileRange  = playerDefaults.projectileRange;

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
        player.healEffectPlaying = false;   // senao a run nova comeca brilhando
        player.healEffectFrame = 0;
        player.healEffectTimer = 0.0f;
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
        // Quantos ja estao no mapa quando a run comeca: sai da dificuldade.
        // Com o spawn em anel eles nascem TODOS em volta do player, entao este
        // numero e o peso dos primeiros segundos.
        createEnemies(GAME.enemies, DIFFICULTIES[GAME.difficulty].initialEnemies);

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
        }

        // ---- ESCOLHA DE DIFICULDADE ----
        // Clicar numa carta ja comeca a run: nao tem botao de confirmar, que
        // seria um clique a mais para dizer a mesma coisa. Reiniciar pela
        // pausa nao passa por aqui e repete a dificuldade da run anterior.
        if (frameState == DIFFICULTY) {
            const Vector2 difficultyCursor = GetMousePosition();

            if (IsMouseButtonPressed(MOUSE_BUTTON_LEFT) &&
                CheckCollisionPointRec(difficultyCursor, difficultyBackButton)) {
                GAME.gameState = MENU;
            } else if (IsMouseButtonPressed(MOUSE_BUTTON_LEFT)) {
                for (int i = 0; i < DIFFICULTY_COUNT; i++) {
                    if (!CheckCollisionPointRec(difficultyCursor, difficultyCards[i]))
                        continue;

                    GAME.difficulty = (Difficulty)i;

                    // Gravada agora para vir ja marcada na proxima vez que
                    // abrir o jogo.
                    saveSettings(musicVolume, fullscreenEnabled, xpOrbMode);
                    startGame();
                    break;
                }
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

                    const float nodeRadius = statusNodeRadius * skillTreeZoom;

                    for (int b = 0; b < skillBranchCount; b++) {
                        const SkillBranchInfo& branch = skillBranches[b];

                        if (!branch.level)
                            continue;   // ramo de vitrine (armas): nao se compra

                        const int nodes = skillBranchNodes(branch);
                        const int next = *branch.level;

                        // So o PROXIMO no do ramo e clicavel: os anteriores ja
                        // sao seus e os seguintes ainda estao trancados.
                        if (next >= nodes)
                            continue;

                        const int cost = branch.costs[next];

                        if (GAME.gold < cost)
                            continue;

                        if (!CheckCollisionPointCircle(mousePosition,
                                skillTreeToScreen(skillNodePosition(branch, next)),
                                nodeRadius))
                            continue;

                        GAME.gold -= cost;
                        (*branch.level)++;
                        boughtSomething = true;

                        // Efeito imediato de cada ramo. Os que mexem em stat do
                        // player sao aplicados aqui E pelo applySkillLevels no
                        // inicio da run; os que mudam regra (cartas, revive) sao
                        // lidos direto do nivel quando a regra roda.
                        switch (branch.id) {
                            case SKILL_ATTACK:
                                player.attackPower += attackPowerPerLevel;
                                break;

                            case SKILL_DEFENSE:
                                player.defense += defensePerLevel;
                                break;

                            case SKILL_MOVEMENT:
                                player.speed += movementSpeedPerLevel[next];
                                player.body.speed = player.speed;   // e o corpo que anda
                                break;

                            case SKILL_GOLD:
                                // Os nos se alternam: chance, quantidade, e de
                                // tres em tres um que melhora as duas.
                                if (next % 3 == 0 || next % 3 == 2) player.goldDropLevel++;
                                if (next % 3 == 1 || next % 3 == 2) player.goldAmountLevel++;
                                break;

                            case SKILL_VITALITY:
                                player.maxHealthPoints += healthPerVitalityLevel;
                                player.healthPoints += healthPerVitalityLevel;
                                break;

                            case SKILL_ARCANE:
                                player.magicPower += magicPowerPerLevel;
                                break;

                            case SKILL_EXPERIENCE:
                            case SKILL_CHOICE:
                            case SKILL_REVIVE:
                            case SKILL_WEAPONS:
                            case SKILL_BRANCH_COUNT:
                                break;   // sem stat para mexer na hora
                        }

                        break;   // um clique compra no maximo um no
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
                // Reiniciar abandona a run: fecha a conta pela rampa, igual
                // a morrer. Se valesse menos, bastava andar ate um zumbi para
                // converter um no outro.
                cashOutRun();
                startGame();
            } else if (CheckCollisionPointRec(mousePosition, menuButton)) {
                StopMusicStream(gameMusic);
                PlayMusicStream(menuMusic);
                GAME.gameState = MENU;
                cashOutRun();   // idem: sair para o menu encerra a run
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
            GAME.gameState == INSTRUCTIONS || GAME.gameState == DIFFICULTY ||
            (GAME.gameState == SETTINGS && settingsReturnState == MENU);

        if (onMenuMusic)
            UpdateMusicStream(menuMusic);
        else
            UpdateMusicStream(gameMusic);

        // Relogio da run: anda so jogando, entao pausar ou abrir a tela de
        // melhoria nao faz a dificuldade subir de graca.
        if (GAME.gameState == PLAYING)
            GAME.run.elapsed += GetFrameTime();

        // Relogio de depois da vitoria: so comeca a andar quando o player
        // escolhe continuar, e e ele que faz a escalada apertar.
        if (GAME.gameState == PLAYING && GAME.victoryLaps > 0)
            GAME.victoryElapsed += GetFrameTime();

        // ---------------- LEVAS POR TEMPO ----------------
        // De onde vem a escalada da run: as levas chegam cada vez mais seguidas
        // e com mais inimigos. So em PLAYING, pelo mesmo motivo do relogio -
        // pausado, a horda nao pode engrossar sozinha.
        if (GAME.gameState == PLAYING) {
            GAME.spawnTimer -= getWorldDeltaTime();

            if (GAME.spawnTimer <= 0.0f) {
                // A leva nao tem tamanho proprio: ela preenche uma fatia do que
                // falta para a populacao-alvo da dificuldade. Horda cheia, leva
                // vazia.
                const int target = enemyTargetPopulation(
                    DIFFICULTIES[GAME.difficulty],
                    GAME.normalEnemiesKilled, GAME.run.elapsed);

                const int missing = target - countLivingEnemies(GAME.enemies);

                spawnNormalEnemies(GAME.enemies, enemyWaveSize(missing), target);

                // Conta o intervalo novo a partir de ZERO, e nao somando no
                // que sobrou: com o intervalo encurtando, um saldo negativo
                // grande (depois de uma pausa longa) soltaria varias levas
                // seguidas no mesmo instante.
                GAME.spawnTimer =
                    enemySpawnInterval(GAME.normalEnemiesKilled, GAME.run.elapsed);
            }
        }

        // ---------------- REGENERACAO PASSIVA ----------------
        // So em PLAYING, pelo mesmo motivo do relogio: ficar na pausa ou na
        // tela de melhoria nao pode ser uma forma de se curar de graca.
        //
        // healthPoints e inteiro, entao a cura do frame (0,5/s da ~0,008 por
        // frame) e guardada em regenCarry e so entra na vida quando fecha um
        // ponto inteiro - somar direto truncaria para zero todo frame.
        //
        // O teste de vida > 0 e o que impede a regeneracao de ressuscitar quem
        // acabou de morrer: entre zerar a vida e o estado virar PLAYER_DYING
        // ainda passa um frame em PLAYING.
        if (GAME.gameState == PLAYING &&
            player.healthRegen > 0.0f &&
            player.healthPoints > 0 &&
            player.healthPoints < player.maxHealthPoints) {

            player.regenCarry += player.healthRegen * getWorldDeltaTime();

            const int healed = (int)player.regenCarry;

            if (healed > 0) {
                player.regenCarry -= (float)healed;
                player.healthPoints += healed;

                if (player.healthPoints > player.maxHealthPoints)
                    player.healthPoints = player.maxHealthPoints;
            }
        }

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
            // Duas teclas para o mesmo dash: quem joga com a mao esquerda no
            // WASD costuma achar o shift mais natural que o espaco.
            if ((IsKeyPressed(KEY_SPACE) || IsKeyPressed(KEY_LEFT_SHIFT)) &&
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

                    // Escala com o ataque fisico: no attackPower de fabrica da
                    // os mesmos 25/50/75 de antes. Fora do laco porque nao
                    // muda de inimigo para inimigo.
                    const int dashDamageNow = dashHitDamage(player);

                    for (Enemy& enemy : GAME.enemies) {
                        if (enemy.enemyState == EnemyState::DYING || enemy.hitByCurrentDash)
                            continue;

                        const Rectangle enemyBox =
                            getHitbox(enemy.body.position, enemy.body.collider);

                        if (CheckCollisionRecs(dashBox, enemyBox)) {
                            enemy.healthPoints -= dashDamageNow;
                            enemy.lastHitWasShrapnel = false;
                            enemy.hitFlashTimer = enemyHitFlashTime;
                            enemy.hitAnimTimer = enemyHitAnimTime;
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
                saveSettings(musicVolume, fullscreenEnabled, xpOrbMode);
                GAME.gameState = settingsReturnState;
            }
            // LEVEL_UP nao aparece nesta cadeia de proposito: com a tela de
            // melhoria aberta o ESC nao faz nada, e o player e obrigado a
            // escolher antes de poder pausar de novo.
        }

        // ---------------- BRILHO DE CURA ----------------
        // Toca uma vez e para. Em tempo real, como o de level up, e sem travar
        // nada: e so um aviso visual de que a vida subiu.
        if (player.healEffectPlaying) {
            player.healEffectTimer += GetFrameTime();

            if (player.healEffectTimer >= healEffectFrameDuration) {
                player.healEffectTimer -= healEffectFrameDuration;
                player.healEffectFrame++;

                if (player.healEffectFrame >= effectsSprites.healSparkleFrames) {
                    player.healEffectPlaying = false;
                    player.healEffectFrame = 0;
                }
            }
        }

        // ---------------- EFEITO DE LEVEL UP ----------------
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
                    levelUpStatsOpen = !levelUpStatsOpen;
                    clickUsedByStats = true;
                } else if (levelUpStatsOpen &&
                           CheckCollisionPointRec(statsClick, levelUpStatsPanel)) {
                    clickUsedByStats = true;
                }
            }

            for (int slot = 0; slot < GAME.run.choiceCount && !clickUsedByStats; slot++) {
                if (GAME.run.choices[slot] < 0)
                    continue;

                if (CheckCollisionPointRec(cardCursor, levelUpCards[slot])) {
                    GAME.run.selected = slot;
                    break;
                }
            }

            // O botao so vale com uma carta marcada: sem isso, clicar nele
            // antes de escolher leria levelUpChoices[-1].
            if (GAME.run.selected >= 0 &&
                CheckCollisionPointRec(cardCursor, levelUpConfirmButton)) {
                const int chosenCard = GAME.run.choices[GAME.run.selected];

                levelUpStatsOpen = false;   // nao carrega aberto para a proxima tela

                if (levelUpIsPower) {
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

        // Alcance de perseguicao: a distancia dentro da qual o inimigo deixa de
        // vagar e vem atras do player. E um RAIO, e nao mais o retangulo da
        // tela, porque o inimigo passou a nascer num anel logo fora dela - com
        // o retangulo, tudo que nascesse ficaria vagando ali fora em vez de vir
        // para cima, que e justamente o contrario do que o anel serve.
        //
        // O teto no despawn fecha o unico jeito de isso dar errado: perseguir
        // de uma distancia em que ele ja seria removido.
        float chaseRadius =
            enemyChaseRadius * DIFFICULTIES[GAME.difficulty].chaseRangeScale;

        if (chaseRadius > enemyDespawnRadius - 100.0f)
            chaseRadius = enemyDespawnRadius - 100.0f;

        const float chaseRadiusSqr = chaseRadius * chaseRadius;

        if (GAME.gameState == PLAYING || GAME.gameState == PLAYER_DYING) {
            // Zera a cota de buscas de caminho deste frame. E ela que impede
            // que uma tela cheia de inimigo sem visada vire uma enxurrada de
            // A* no mesmo frame.
            pathSearchesThisFrame = 0;

            for (int i = 0; i < (int)GAME.enemies.size(); i++) {
                Enemy& enemy = GAME.enemies[i];
                EnemySprites& enemySprites = getEnemySprites(enemy.type);

                // Duracao de quadro deste inimigo JA com a dificuldade. No
                // dificil ela encurta, e com ela encurta a animacao de ataque:
                // o golpe sai antes, entao eles batem com mais frequencia.
                // Calculada aqui, e nao gravada no EnemySprites, porque aquele
                // struct e compartilhado por todos os inimigos do tipo -
                // multiplicar ele seria multiplicar de novo a cada troca de
                // dificuldade, acumulando sem parar.
                const float enemyFrameDuration =
                    enemySprites.animDuration *
                    DIFFICULTIES[GAME.difficulty].enemyAnimScale;

                // Animacao de andar, de cada inimigo e na contagem de frames
                // da planilha dele. Substitui o contador global, que com
                // planilhas de 8, 10 e 12 frames nunca batia para todos.
                enemy.walkFrameTimer += getWorldDeltaTime();
                if (enemy.walkFrameTimer >= enemyFrameDuration) {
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

                            if (enemy.deathFrameTimer >= enemyFrameDuration) {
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

                        // A animacao de ATAQUE corre mais rapido que as outras
                        // do mesmo inimigo: o golpe sai antes e acertar o
                        // player fica mais facil, sem que ele ande acelerado
                        // como se estivesse patinando.
                        if (enemy.attackFrameTimer >=
                            enemyFrameDuration * enemyAttackSpeedUp) {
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
                        } else if (Vector2DistanceSqr(enemy.body.position,
                                       player.body.position) <= chaseRadiusSqr) {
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
            // ---- SEGUNDA CHANCE ----
            // Gasta uma carga e levanta o player no lugar, em vez de ir para a
            // morte. A carga vem do ramo da arvore e e por RUN: recarrega no
            // startGame, nao aqui.
            if (GAME.revivesLeft > 0) {
                GAME.revivesLeft--;

                player.healthPoints =
                    (player.maxHealthPoints * revivePercent) / 100;

                if (player.healthPoints < 1)
                    player.healthPoints = 1;

                // Um respiro de invulnerabilidade, senao a mesma horda que
                // matou o player o mata de novo no frame seguinte e a carga
                // some sem ele perceber que existiu.
                player.invulnerableTimer = reviveInvulnerability;
                player.hitFlashTimer = reviveInvulnerability;

                player.healEffectPlaying = true;
                player.healEffectFrame = 0;
                player.healEffectTimer = 0.0f;
            } else {

            player.healthPoints = 0;           // evita vida negativa no HUD
            GAME.gameState = PLAYER_DYING;
            setPlayerAnimation(PLAYER_DEAD);   // zera currentFrame e frameTimer
            player.deathTimer = 0.0f;
            player.deathHoldTimer = 0.0f;
            gameOverFadeTimer = 0.0f;
            }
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
                    cashOutRun();   // morreu: leva o depositado + a fatia da rampa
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

        if (GAME.gameState == BOSS_DEFEATED) {
            GAME.worldTimeScale = 0.0f;   // mundo parado por baixo da tela

            if (IsMouseButtonPressed(MOUSE_BUTTON_LEFT)) {
                const Vector2 bossClick = GetMousePosition();

                if (CheckCollisionPointRec(bossClick, bossContinueButton)) {
                    GAME.worldTimeScale = 1.0f;
                    GAME.gameState = PLAYING;
                } else if (CheckCollisionPointRec(bossClick, bossMenuButton)) {
                    StopMusicStream(gameMusic);
                    PlayMusicStream(menuMusic);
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
                    StopMusicStream(gameMusic);
                    PlayMusicStream(menuMusic);
                    GAME.worldTimeScale = 1.0f;
                    GAME.gameState = MENU;
                    cashOutRun();
                }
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
                        // O damageScale e o corte do SMG. Fica aqui, e nao no
                        // attackPower, para as melhorias de dano continuarem
                        // somando no valor cheio. Minimo 1: nunca vira tiro de
                        // dano zero por arredondamento.
                        p.damage        = (int)(player.attackPower * player.damageScale);
                        if (p.damage < 1)
                            p.damage = 1;
                        // life ja era o contador de quantos inimigos a bala
                        // aguenta antes de sumir: o perfurante so soma nele.
                        p.life          = 1 + player.projectilePierce;
                        p.maxRange      = player.projectileRange;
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
                                enemy.healthPoints -= axeDamage(player);
                                enemy.lastHitWasShrapnel = false;
                                enemy.hitFlashTimer = enemyHitFlashTime;
                                enemy.hitAnimTimer = enemyHitAnimTime;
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

                    // Um acerto por inimigo, por bala. A bala que sobrevive ao
                    // primeiro alvo segue sobreposta a ele por varios frames,
                    // entao sem o alreadyHit ela consumiria a perfuracao toda
                    // no mesmo inimigo e nunca chegaria no segundo.
                    if (CheckCollisionRecs(bulletBox, enemyBox) &&
                        !bullet.alreadyHit(enemy.id)) {
                        bullet.markHit(enemy.id);
                        bullet.life--;
                        enemy.healthPoints -= bullet.damage;
                        enemy.lastHitWasShrapnel = false;
                        enemy.hitAnimTimer = enemyHitAnimTime;
                        enemy.hitFlashTimer = enemyHitFlashTime;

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

                // Fim de linha: acabou o alcance, ou ja atravessou todos os
                // inimigos que aguentava. O tempo de tela continua como rede
                // de seguranca, para nenhuma bala ficar presa no vetor caso o
                // alcance seja ajustado para um valor absurdo.
                if (bullet.travelled >= bullet.maxRange ||
                    bullet.screenTime > 10.0f || bullet.life <= 0) {
                    GAME.projectiles.erase(GAME.projectiles.begin() + i);
                    continue;
                }

                const float bulletStep = bullet.body.speed * GAME.worldTimeScale;

                Vector2 nextBulletPosition = Vector2Add(bullet.body.position,
                    Vector2Scale(bullet.direction, bulletStep));

                // A bala para na arvore/pedra em vez de atravessar. A faisca
                // sai na posicao ANTERIOR, que e a ultima fora do obstaculo -
                // na nova ela ja estaria enfiada dentro do tronco.
                if (hitsWall(nextBulletPosition, bullet.body.collider)) {
                    spawnImpact(bullet.body.position, bullet.direction);
                    GAME.projectiles.erase(GAME.projectiles.begin() + i);
                    continue;
                }

                bullet.body.position = nextBulletPosition;
                bullet.travelled += bulletStep;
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

            int normalEnemiesKilledThisFrame = 0;

            // Inimigo sem vida entra em DYING (perde a hitbox e para de agir);
            // so sai do vetor depois da animacao + o tempo caido no chao.
            for (int i = (int)GAME.enemies.size() - 1; i >= 0; i--) {
                Enemy& enemy = GAME.enemies[i];

                enemy.hitFlashTimer =
                    fmaxf(0.0f, enemy.hitFlashTimer - getWorldDeltaTime());

                enemy.hitAnimTimer =
                    fmaxf(0.0f, enemy.hitAnimTimer - getWorldDeltaTime());

                if (enemy.healthPoints <= 0 && enemy.enemyState != EnemyState::DYING) {
                    enemy.enemyState = EnemyState::DYING;
                    enemy.deathFrame = 0;
                    enemy.deathFrameTimer = 0.0f;
                    enemy.deathHoldTimer = 0.0f;
                    enemy.body.collider.size = { 0.0f, 0.0f };   // sem hitbox a partir daqui

                    // Todo inimigo normal conta; so o chefe fica de fora.
                    const bool killedBoss =
                        enemy.type == MINOTAUR_1 ||
                        enemy.type == MINOTAUR_2 ||
                        enemy.type == MINOTAUR_3;

                    if (killedBoss) {
                        GAME.bossesKilled++;

                        // O terceiro nao abre esta tela: ele abre a de vitoria,
                        // que ja tem continuar e voltar ao menu.
                        if (GAME.bossesKilled < 3)
                            GAME.bossScreenPending = true;
                    } else {
                        normalEnemiesKilledThisFrame++;
                    }

                    // ---- ESTILHACO ----
                    // Dispara na morte, e por isso mora aqui e nao no laco dos
                    // poderes: o unico instante em que ele existe e este.
                    //
                    // Os vizinhos feridos podem morrer com o estouro, mas o
                    // laco principal e que vai perceber isso no proximo frame -
                    // entao nao ha cadeia infinita, e cada morte da no maximo
                    // um estouro.
                    const int shrapnelLevel = GAME.powers.level[POWER_SHRAPNEL];

                    // Tres travas, e as tres fazem falta: a espera impede o
                    // estouro continuo numa horda, o marcador corta a reacao em
                    // cadeia, e a escala (agora magica) segurou o numero.
                    if (shrapnelLevel > 0 &&
                        GAME.powers.shrapnelTimer <= 0.0f &&
                        !enemy.lastHitWasShrapnel) {
                        GAME.powers.shrapnelTimer = shrapnelCooldown[shrapnelLevel - 1];
                        const float radius = shrapnelRadius[shrapnelLevel - 1];
                        const int damage =
                            powerDamage(shrapnelDamageScale[shrapnelLevel - 1]);

                        for (Enemy& neighbour : GAME.enemies) {
                            if (neighbour.enemyState == EnemyState::DYING)
                                continue;

                            if (neighbour.id == enemy.id)
                                continue;   // o proprio morto nao se fere

                            if (Vector2Distance(neighbour.body.position,
                                                enemy.body.position) <= radius)
                                damageEnemyFromPower(neighbour, damage, true);
                        }

                        GAME.powers.shrapnelAt = enemy.body.position;
                        GAME.powers.shrapnelRadiusDrawn = radius;
                        GAME.powers.shrapnelFlash = shrapnelFlashTime;
                    }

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
                        // A dificuldade mexe na QUANTIDADE por drop, nao na
                        // chance: no facil larga 1 a 2, no dificil 2 a 4. O
                        // piso de 1 evita que o facil chegue a largar zero
                        // moeda, que seria um drop que nao vale nada.
                        const int goldBonus =
                            DIFFICULTIES[GAME.difficulty].goldValueBonus;

                        int goldMin = goldBaseMinValue +
                            player.goldAmountLevel * goldValuePerLevel + goldBonus;
                        int goldMax = goldBaseMaxValue +
                            player.goldAmountLevel * goldValuePerLevel + goldBonus;

                        if (goldMin < 1) goldMin = 1;
                        if (goldMax < goldMin) goldMax = goldMin;

                        uniform_int_distribution<int> ranValue(goldMin, goldMax);

                        GoldDrop drop;
                        // cai nos pes do inimigo, nao no centro do sprite
                        drop.position = Vector2Add(enemy.body.position, (Vector2){ 0.0f, 25.0f });
                        drop.value = ranValue(gen);
                        GAME.goldDrops.push_back(drop);
                    }

                    // ---------------- DROP DE EXPERIENCIA ----------------
                    // Ao contrario do ouro, xp cai de TODO inimigo: e o recurso
                    // que move a progressao da run, entao nao pode depender de
                    // sorte para aparecer. Quantidade, divisao em orbes e tetos
                    // ficam em runProgression.cpp.
                    spawnXpOrbs(GAME.run, enemy.type,
                        Vector2Add(enemy.body.position, (Vector2){ 0.0f, 25.0f }),
                        xpOrbMode, gen);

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
                    continue;
                }

                // ---- DESPAWN POR DISTANCIA ----
                // Quem ficou muito para tras sai do vetor. Nao conta como
                // morte, nao larga ouro nem xp: ele simplesmente deixou de
                // existir, e some longe o bastante para ninguem ver.
                //
                // Chefe fica de fora: ele aparece em marco fixo e some do
                // gatilho se o player o deixasse para tras correndo.
                const bool despawnableBoss =
                    enemy.type == MINOTAUR_1 ||
                    enemy.type == MINOTAUR_2 ||
                    enemy.type == MINOTAUR_3;

                if (!despawnableBoss &&
                    Vector2Distance(enemy.body.position, player.body.position) >
                        enemyDespawnRadius) {
                    GAME.enemies.erase(GAME.enemies.begin() + i);
                }
            }

            // Ha chefe vivo no mapa? Refeito a cada frame, depois da limpeza
            // (que ja tirou do vetor quem terminou de morrer).
            GAME.bossAlive = false;

            for (const Enemy& enemy : GAME.enemies) {
                const bool boss =
                    enemy.type == MINOTAUR_1 ||
                    enemy.type == MINOTAUR_2 ||
                    enemy.type == MINOTAUR_3;

                if (boss && enemy.enemyState != EnemyState::DYING) {
                    GAME.bossAlive = true;
                    break;
                }
            }

            // Alvo de populacao deste frame, usado pela reposicao abaixo. Vale
            // para o trecho com chefe vivo tambem: ali as mortes nao contam,
            // mas o relogio da run continua, entao o alvo segue subindo.
            const int killTargetPopulation = enemyTargetPopulation(
                DIFFICULTIES[GAME.difficulty],
                GAME.normalEnemiesKilled, GAME.run.elapsed);

            for (int i = 0; i < normalEnemiesKilledThisFrame; i++) {
                // ---- REPOSICAO PARCIAL ----
                // So uma FRACAO das mortes volta na hora, e nunca acima do
                // alvo. Em 1 por morte (como era) a horda nunca encolhia: cada
                // morte repunha a si mesma, as levas so somavam, e limpar a
                // volta com um poder nao dava alivio porque tudo voltava no
                // mesmo frame. O resto da fracao fica guardado ate fechar um
                // inimigo inteiro.
                GAME.respawnCarry += enemyRespawnPerKill;

                const int respawn = (int)GAME.respawnCarry;

                if (respawn > 0) {
                    GAME.respawnCarry -= (float)respawn;
                    spawnNormalEnemies(GAME.enemies, respawn, killTargetPopulation);
                }

                // ---- CONTADOR CONGELADO COM CHEFE VIVO ----
                // Com chefe na tela, matar inimigo normal nao soma. Sem isto o
                // player podia fugir do minotauro, matar cem zumbis e estourar
                // o gatilho do proximo chefe - juntando dois (ou tres) de uma
                // vez na tela.
                //
                // A reposicao acima continua valendo: so a CONTAGEM para,
                // senao fugir do chefe esvaziaria o mapa.
                if (GAME.bossAlive)
                    continue;

                GAME.normalEnemiesKilled++;
                GAME.killsSinceBank++;   // alimenta a rampa do ouro

                if (GAME.bossesSpawned < 3 &&
                    GAME.normalEnemiesKilled == (GAME.bossesSpawned + 1) * 100) {
                    EnemyType bossType = (EnemyType)(MINOTAUR_1 + GAME.bossesSpawned);
                    spawnEnemy(GAME.enemies, bossType);
                    GAME.bossesSpawned++;

                    // Ja marca aqui: o chefe nasceu neste instante e as mortes
                    // do mesmo frame nao podem continuar contando.
                    GAME.bossAlive = true;
                }
            }

            // ---------------- VITORIA ----------------
            // Os tres minotauros mortos fecham a run. So dispara uma vez por
            // volta: o victoryLaps sobe junto, e quem continuar nao cai aqui de
            // novo no frame seguinte.
            if (GAME.bossScreenPending && GAME.gameState == PLAYING) {
                GAME.bossScreenPending = false;

                // Matar chefe GUARDA o ouro: dali em diante aquele trecho esta
                // garantido, e continuar passa a arriscar so o que vier depois.
                // Sem isso, continuar seria arriscar ouro ja conquistado, e
                // ninguem apertaria CONTINUAR duas vezes.
                bankRunGold();
                GAME.gameState = BOSS_DEFEATED;
            }

            if (GAME.bossesKilled >= 3 && GAME.gameState == PLAYING &&
                GAME.victoryLaps == 0) {
                GAME.gameState = VICTORY;

                // Vencer deposita: o terceiro chefe caiu, e o que estava em
                // risco passa a estar garantido mesmo se o player continuar.
                bankRunGold();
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
                        // Entra so no ouro EM RISCO. O GAME.gold (que a arvore
                        // gasta) so e creditado quando a run fecha, pelo
                        // cashOutRun - senao a rampa nao teria o que cortar.
                        GAME.runGold += drop.value;
                        GAME.goldDrops.erase(GAME.goldDrops.begin() + i);
                    }
                }

                // ---------------- ORBES DE VIDA NO CHAO ----------------
                // Mesma mecanica do ouro. A diferenca e o relogio: cada um tem
                // um tempo de vida, senao um orbe largado no meio do mato
                // travaria uma das duas vagas pelo resto da run.
                for (int i = (int)GAME.run.healthOrbs.size() - 1; i >= 0; i--) {
                    HealthOrb& orb = GAME.run.healthOrbs[i];

                    orb.bobTimer += getWorldDeltaTime();
                    orb.timeLeft -= getWorldDeltaTime();

                    orb.frameTimer += getWorldDeltaTime();
                    if (orb.frameTimer >= healthOrbFrameDuration) {
                        orb.frameTimer = 0.0f;
                        orb.frame = (orb.frame + 1) % effectsSprites.healOrbFrames;
                    }

                    float distance = Vector2Distance(orb.position, playerCenter);
                    bool collected = distance <= healthOrbPickupRadius;

                    if (!collected &&
                        distance <= healthOrbMagnetRadius * player.magnetScale) {
                        if (orb.pullSpeed < healthOrbPullSpeedStart)
                            orb.pullSpeed = healthOrbPullSpeedStart;

                        orb.pullSpeed += healthOrbPullAcceleration * getWorldDeltaTime();

                        float step = orb.pullSpeed * getWorldDeltaTime();

                        if (step >= distance) {
                            collected = true;
                        } else {
                            Vector2 toPlayer = Vector2Normalize(
                                Vector2Subtract(playerCenter, orb.position));
                            orb.position =
                                Vector2Add(orb.position, Vector2Scale(toPlayer, step));
                        }
                    } else if (!collected) {
                        orb.pullSpeed = 0.0f;
                    }

                    if (collected) {
                        // Cura uma FATIA da vida maxima: com VITALIDADE a vida
                        // cresce, e um numero fixo iria perdendo importancia.
                        // Minimo 1 para nunca virar um orbe que nao cura nada.
                        int healed =
                            (int)(player.maxHealthPoints * healthOrbHealFraction);
                        if (healed < 1)
                            healed = 1;

                        healPlayer(healed);
                        GAME.run.healthOrbs.erase(GAME.run.healthOrbs.begin() + i);
                        continue;
                    }

                    if (orb.timeLeft <= 0.0f)
                        GAME.run.healthOrbs.erase(GAME.run.healthOrbs.begin() + i);
                }

                // Relogio do proximo orbe. So conta quando ha vaga: com os dois
                // no chao o relogio congela, e o proximo so comeca a ser contado
                // depois que um deles sair.
                if ((int)GAME.run.healthOrbs.size() < healthOrbMaxActive) {
                    GAME.run.healthOrbTimer -= getWorldDeltaTime();

                    if (GAME.run.healthOrbTimer <= 0.0f) {
                        spawnHealthOrb(GAME.run);

                        uniform_real_distribution<float> ranDelay(
                            healthOrbSpawnMin, healthOrbSpawnMax);
                        GAME.run.healthOrbTimer = ranDelay(gen);
                    }
                }

                // ---------------- PODERES ----------------
                // Tudo que fere varios inimigos de uma vez mora aqui. O
                // ESTILHACO e a excecao: ele dispara na morte, entao esta no
                // laco de limpeza.
                //
                // Nenhum poder mata ninguem por conta propria: todos so tiram
                // vida, e quem percebe a morte e o laco de limpeza, mais
                // adiante. Um caminho so para morrer significa que ouro, xp,
                // contagem e estilhaco funcionam igual venha o golpe de onde
                // vier.
                if (GAME.gameState == PLAYING) {
                    PowerRuntime& powers = GAME.powers;
                    const float delta = getWorldDeltaTime();

                    // Os relogios do que ja foi disparado correm sempre, mesmo
                    // sem o poder: assim o ultimo efeito na tela termina de
                    // desenhar em vez de ficar congelado.
                    powers.auraFlash      = fmaxf(0.0f, powers.auraFlash - delta);
                    powers.lightningFlash = fmaxf(0.0f, powers.lightningFlash - delta);
                    powers.shrapnelFlash  = fmaxf(0.0f, powers.shrapnelFlash - delta);
                    powers.shrapnelTimer  = fmaxf(0.0f, powers.shrapnelTimer - delta);
                    powers.dragonFlash    = fmaxf(0.0f, powers.dragonFlash - delta);
                    powers.whipFlash      = fmaxf(0.0f, powers.whipFlash - delta);

                    for (Enemy& enemy : GAME.enemies)
                        enemy.orbitHitTimer = fmaxf(0.0f, enemy.orbitHitTimer - delta);

                    // ---- ORBITA ----
                    const int orbitLevel = powers.level[POWER_ORBIT];

                    if (orbitLevel > 0) {
                        powers.orbitAngle += orbitSpeed[orbitLevel - 1] * delta;

                        const int orbs = orbitOrbCount[orbitLevel - 1];
                        const float radius = orbitRadius[orbitLevel - 1];
                        const int damage = powerDamage(orbitDamageScale[orbitLevel - 1]);

                        for (int orb = 0; orb < orbs; orb++) {
                            const float angle =
                                powers.orbitAngle + (2.0f * PI * orb) / orbs;

                            const Vector2 orbPosition = {
                                playerCenter.x + cosf(angle) * radius,
                                playerCenter.y + sinf(angle) * radius
                            };

                            for (Enemy& enemy : GAME.enemies) {
                                if (enemy.enemyState == EnemyState::DYING)
                                    continue;

                                if (enemy.orbitHitTimer > 0.0f)
                                    continue;

                                if (Vector2Distance(orbPosition, enemy.body.position) <=
                                    orbitOrbSize + 16.0f) {
                                    damageEnemyFromPower(enemy, damage);
                                    enemy.orbitHitTimer = orbitHitCooldown;
                                }
                            }
                        }
                    }

                    // ---- AURA ----
                    const int auraLevel = powers.level[POWER_AURA];

                    if (auraLevel > 0) {
                        powers.auraTimer -= delta;

                        if (powers.auraTimer <= 0.0f) {
                            powers.auraTimer = auraTickTime[auraLevel - 1];
                            powers.auraFlash = auraTickTime[auraLevel - 1] * 0.5f;

                            const float radius = auraRadius[auraLevel - 1];
                            const int damage = powerDamage(auraDamageScale[auraLevel - 1]);

                            for (Enemy& enemy : GAME.enemies) {
                                if (enemy.enemyState == EnemyState::DYING)
                                    continue;

                                if (Vector2Distance(playerCenter, enemy.body.position) <= radius)
                                    damageEnemyFromPower(enemy, damage);
                            }
                        }
                    }

                    // ---- RELAMPAGO ----
                    const int lightningLevel = powers.level[POWER_LIGHTNING];

                    if (lightningLevel > 0) {
                        powers.lightningTimer -= delta;

                        if (powers.lightningTimer <= 0.0f) {
                            powers.lightningTimer = lightningInterval[lightningLevel - 1];

                            const int damage =
                                powerDamage(lightningDamageScale[lightningLevel - 1]);
                            const int strikes = lightningTargets[lightningLevel - 1];

                            // Sorteia entre os que estao no alcance, em vez de
                            // pegar sempre o mais perto: do contrario o raio
                            // viraria um segundo tiro, mirando sempre o mesmo.
                            int candidates[256];
                            int candidateCount = 0;

                            for (int e = 0; e < (int)GAME.enemies.size() &&
                                            candidateCount < 256; e++) {
                                const Enemy& enemy = GAME.enemies[e];

                                if (enemy.enemyState == EnemyState::DYING)
                                    continue;

                                if (Vector2Distance(playerCenter, enemy.body.position) <=
                                    lightningRange)
                                    candidates[candidateCount++] = e;
                            }

                            for (int strike = 0; strike < strikes && candidateCount > 0; strike++) {
                                uniform_int_distribution<int> ranTarget(0, candidateCount - 1);
                                const int picked = ranTarget(gen);

                                Enemy& target = GAME.enemies[candidates[picked]];
                                damageEnemyFromPower(target, damage);

                                powers.lightningTo = target.body.position;
                                powers.lightningFlash = lightningFlashTime;

                                candidates[picked] = candidates[--candidateCount];
                            }
                        }
                    }

                    // ---- SOPRO DE DRAGAO ----
                    const int dragonLevel = powers.level[POWER_DRAGON_BREATH];

                    if (dragonLevel > 0) {
                        powers.dragonTimer -= delta;

                        if (powers.dragonTimer <= 0.0f) {
                            powers.dragonTimer = dragonInterval[dragonLevel - 1];
                            powers.dragonFlash = dragonFlashTime;

                            // Direcao do mouse no mundo: e o unico poder que o
                            // player aponta.
                            const Vector2 aim = GetScreenToWorld2D(GetMousePosition(), camera);
                            Vector2 direction = Vector2Subtract(aim, playerCenter);

                            if (Vector2Length(direction) < 0.001f)
                                direction = { 1.0f, 0.0f };

                            direction = Vector2Normalize(direction);
                            powers.dragonDirection = direction;

                            const float range = dragonRange[dragonLevel - 1];
                            const int damage = powerDamage(dragonDamageScale[dragonLevel - 1]);
                            const float cosLimit = cosf(dragonHalfAngle * DEG2RAD);

                            for (Enemy& enemy : GAME.enemies) {
                                if (enemy.enemyState == EnemyState::DYING)
                                    continue;

                                const Vector2 toEnemy =
                                    Vector2Subtract(enemy.body.position, playerCenter);
                                const float distance = Vector2Length(toEnemy);

                                if (distance > range || distance < 0.001f)
                                    continue;

                                // Dentro do cone: o produto escalar entre a
                                // direcao do sopro e a direcao do inimigo da o
                                // cosseno do angulo entre os dois. Comparar
                                // cossenos evita um acos por inimigo.
                                const Vector2 toEnemyNormalized =
                                    Vector2Scale(toEnemy, 1.0f / distance);

                                if (Vector2DotProduct(direction, toEnemyNormalized) >= cosLimit)
                                    damageEnemyFromPower(enemy, damage);
                            }
                        }
                    }

                    // ---- CHICOTE ----
                    const int whipLevel = powers.level[POWER_WHIP];

                    if (whipLevel > 0) {
                        powers.whipTimer -= delta;

                        if (powers.whipTimer <= 0.0f) {
                            powers.whipTimer = whipInterval[whipLevel - 1];
                            powers.whipFlash = whipFlashTime;

                            const float length = whipLength[whipLevel - 1];
                            const int damage = powerDamage(whipDamageScale[whipLevel - 1]);

                            // Bate dos dois lados ao mesmo tempo: dois
                            // retangulos deitados, um para cada lado.
                            const Rectangle lashes[2] = {
                                { playerCenter.x, playerCenter.y - whipHeight / 2.0f,
                                  length, whipHeight },
                                { playerCenter.x - length, playerCenter.y - whipHeight / 2.0f,
                                  length, whipHeight }
                            };

                            for (Enemy& enemy : GAME.enemies) {
                                if (enemy.enemyState == EnemyState::DYING)
                                    continue;

                                const Rectangle hitbox =
                                    getHitbox(enemy.body.position, enemy.body.collider);

                                if (CheckCollisionRecs(lashes[0], hitbox) ||
                                    CheckCollisionRecs(lashes[1], hitbox))
                                    damageEnemyFromPower(enemy, damage);
                            }
                        }
                    }
                }

                // ---------------- XP NO CHAO ----------------
                // Mesma mecanica do ouro, com ima um pouco maior e puxada mais
                // forte, porque orbe de xp aparece muito mais.
                for (int i = (int)GAME.run.orbs.size() - 1; i >= 0; i--) {
                    XpOrb& orb = GAME.run.orbs[i];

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
                        // O ramo EXPERIENCIA da arvore multiplica o xp antes
                        // de entrar. Piso de 1 para que nenhum orbe chegue a
                        // valer zero por causa do arredondamento.
                        int xpGained = (int)(orb.value *
                            (1.0f + player.experienceLevel * xpPercentPerLevel / 100.0f));

                        if (xpGained < 1)
                            xpGained = 1;

                        grantXp(GAME.run, xpGained);   // sobe de nivel sozinho se encheu
                        GAME.run.orbs.erase(GAME.run.orbs.begin() + i);
                    }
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

                if (menuButtonsActive && saveResetMessageTimer > 0.0f) {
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
            } else if (GAME.gameState == DIFFICULTY) {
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
                    const Rectangle card = difficultyCards[i];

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
            } else if (GAME.gameState == INSTRUCTIONS) {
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
                    uiTextures.skillTreeBackground,
                    (Rectangle){ 0, 0, (float)uiTextures.skillTreeBackground.width, (float)uiTextures.skillTreeBackground.height },
                    (Rectangle){
                        treeTopLeft.x,
                        treeTopLeft.y,
                        uiTextures.skillTreeBackground.width * skillTreeZoom,
                        uiTextures.skillTreeBackground.height * skillTreeZoom
                    },
                    (Vector2){ 0, 0 },
                    0.0f,
                    WHITE
                );

                Vector2 screenCenter = skillTreeToScreen(statusTreeCenter);

                // Galhos: do centro ate o primeiro no, e de no a no. Um laco
                // sobre a tabela desenha todos os ramos, de qualquer tamanho.
                for (int b = 0; b < skillBranchCount; b++) {
                    const SkillBranchInfo& branch = skillBranches[b];
                    const int nodes = skillBranchNodes(branch);

                    if (nodes <= 0)
                        continue;

                    DrawLineEx(screenCenter,
                        skillTreeToScreen(skillNodePosition(branch, 0)), 3.0f, DARKBROWN);

                    for (int i = 0; i + 1 < nodes; i++)
                        DrawLineEx(
                            skillTreeToScreen(skillNodePosition(branch, i)),
                            skillTreeToScreen(skillNodePosition(branch, i + 1)),
                            3.0f, DARKBROWN);
                }

                DrawCircleV(screenCenter, 34.0f, RED);
                DrawCircleV(screenCenter, 22.0f, ORANGE);
                DrawCircleLines((int)screenCenter.x, (int)screenCenter.y, 34.0f, WHITE);

                // Nos. O ramo de armas nao tem nivel (nao se compra), entao
                // aparece sempre trancado e sem preco clicavel.
                for (int b = 0; b < skillBranchCount; b++) {
                    const SkillBranchInfo& branch = skillBranches[b];
                    const int nodes = skillBranchNodes(branch);
                    const int level = branch.level ? *branch.level : 0;

                    for (int i = 0; i < nodes; i++) {
                        const Vector2 at =
                            skillTreeToScreen(skillNodePosition(branch, i));
                        const float radius = statusNodeRadius * skillTreeZoom;

                        const bool bought = branch.level && i < level;
                        const bool buyable = branch.level && i == level &&
                                             GAME.gold >= branch.costs[i];

                        // A defesa tem desenho proprio; o resto usa o do icone,
                        // e quem nao tem icone cai no no simples.
                        if (branch.id == SKILL_DEFENSE && branch.icon)
                            drawDefenseStatusNode(at, radius, bought, buyable,
                                branch.costs[i], *branch.icon);
                        else if (branch.icon)
                            drawImageStatusNode(at, radius, bought, buyable,
                                branch.costs[i], *branch.icon);
                        else
                            drawStatusNode(at, radius, bought, buyable,
                                branch.costs[i], 0);
                    }
                }

                // ---------------- TOOLTIP DO NO SOB O CURSOR ----------------
                // Desenhado por ultimo, para ficar por cima dos nos e das linhas.
                // Some enquanto o jogador esta arrastando a arvore.
                if (!(skillTreeDragging && skillTreeDidDrag)) {
                    const Vector2 cursor = GetMousePosition();
                    const float nodeRadius = statusNodeRadius * skillTreeZoom;

                    int hoveredBranch = -1;
                    int hoveredNode = -1;

                    for (int b = 0; b < skillBranchCount && hoveredBranch < 0; b++) {
                        const int nodes = skillBranchNodes(skillBranches[b]);

                        for (int i = 0; i < nodes; i++) {
                            if (CheckCollisionPointCircle(cursor,
                                    skillTreeToScreen(skillNodePosition(skillBranches[b], i)),
                                    nodeRadius)) {
                                hoveredBranch = b;
                                hoveredNode = i;
                                break;
                            }
                        }
                    }

                    if (hoveredBranch >= 0) {
                        const SkillBranchInfo& hovered = skillBranches[hoveredBranch];

                        SkillBranch branch = hovered.id;
                        // -1 no ramo de armas, que nao e compravel: assim
                        // nenhum no dele aparece como comprado nem clicavel.
                        int branchLevel = hovered.level ? *hovered.level : -1;
                        int cost = hovered.costs[hoveredNode];

                        const char* title = getSkillName(branch, hoveredNode);
                        // O ramo de movimento tem ganho diferente por no, entao
                        // o tooltip precisa do valor DAQUELE no, nao de um fixo.
                        SkillValues hoveredValues = skillValues;
                        if (branch == SKILL_MOVEMENT)
                            hoveredValues.speedPerLevel = movementSpeedPerLevel[hoveredNode];

                        const char* description =
                            getSkillDescription(branch, hoveredNode, hoveredValues);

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
            } else {
                BeginMode2D(camera);
                    DrawTexturePro(
                        uiTextures.background,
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

                        // Um if por linha: os quatro sao independentes, e
                        // dois por linha faziam parecer que o segundo estava
                        // dentro do primeiro.
                        if (x0 < 0) x0 = 0;
                        if (y0 < 0) y0 = 0;
                        if (x1 >= GAME.MAP_W) x1 = GAME.MAP_W - 1;
                        if (y1 >= GAME.MAP_H) y1 = GAME.MAP_H - 1;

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

                    // ---- ORBES DE VIDA NO CHAO ----
                    // Desenhados junto com o chao, embaixo das entidades, para
                    // nao aparecerem por cima de quem passa na frente deles.
                    if (drawEntities) {
                        const float healOrbFrameSize =
                            (float)effectsSprites.healOrb.height;

                        for (const HealthOrb& orb : GAME.run.healthOrbs) {
                            // Balancinho vertical, igual ao do ouro.
                            const float bob = sinf(orb.bobTimer * 3.0f) * 3.0f;

                            // Pisca nos ultimos segundos, avisando que vai
                            // sumir - senao o orbe evapora sem explicacao.
                            float alpha = 1.0f;

                            if (orb.timeLeft < 5.0f) {
                                const bool visibleBlink =
                                    fmodf(orb.timeLeft, 0.5f) > 0.25f;
                                alpha = visibleBlink ? 1.0f : 0.35f;
                            }

                            // Halo amarelo por tras do orbe. O sprite e verde
                            // e pequeno, e no meio do mato verde ele some: o
                            // halo e o que faz ele saltar aos olhos de longe.
                            // Pulsa devagar, no mesmo relogio do balancinho,
                            // entao tambem chama atencao parado.
                            const float halo =
                                healthOrbHaloRadius +
                                sinf(orb.bobTimer * 3.0f) * healthOrbHaloPulse;

                            DrawCircleV((Vector2){ orb.position.x, orb.position.y + bob },
                                halo, Fade(GOLD, 0.16f * alpha));
                            DrawCircleV((Vector2){ orb.position.x, orb.position.y + bob },
                                halo * 0.68f, Fade(GOLD, 0.22f * alpha));
                            DrawCircleLinesV((Vector2){ orb.position.x, orb.position.y + bob },
                                halo, Fade(GOLD, 0.75f * alpha));

                            DrawTexturePro(
                                effectsSprites.healOrb,
                                (Rectangle){ orb.frame * healOrbFrameSize, 0.0f,
                                             healOrbFrameSize, healOrbFrameSize },
                                (Rectangle){ orb.position.x, orb.position.y + bob,
                                             healthOrbDrawSize, healthOrbDrawSize },
                                (Vector2){ healthOrbDrawSize / 2.0f,
                                           healthOrbDrawSize / 2.0f },
                                0.0f,
                                Fade(WHITE, alpha));
                        }
                    }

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
                        for (const XpOrb& orb : GAME.run.orbs) {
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
                        // O risco do sprite nao esta no meio do quadro: ele
                        // ocupa as colunas 12 a 27 e as linhas 14 a 17, entao o
                        // centro dele cai em (20, 16). E esse ponto, e nao o
                        // canto do quadro, que tem de ficar em cima da posicao
                        // da bala - e tambem e por ele que o quadro gira.
                        const float tracerFrameSize =
                            (float)effectsSprites.projectile.height;

                        // O destino e a ancora crescem JUNTOS pelo mesmo fator.
                        // Ampliar so o destino faria o risco inchar e sair de
                        // cima da bala, porque a ancora continuaria medida nos
                        // pixels da planilha.
                        const float tracerDrawSize =
                            tracerFrameSize * projectileDrawScale;
                        const Vector2 tracerAnchor = {
                            20.0f * projectileDrawScale,
                            16.0f * projectileDrawScale
                        };

                        for (const auto& bullet : GAME.projectiles) {
                            // O quadro sai do proprio tempo de voo: a bala ja
                            // conta isso, entao a animacao nao precisa de mais
                            // nenhum contador dentro dela.
                            const int tracerFrame =
                                (int)(bullet.screenTime / projectileFrameDuration) %
                                effectsSprites.projectileFrames;

                            DrawTexturePro(
                                effectsSprites.projectile,
                                (Rectangle){ tracerFrame * tracerFrameSize, 0.0f,
                                             tracerFrameSize, tracerFrameSize },
                                (Rectangle){ bullet.body.position.x,
                                             bullet.body.position.y,
                                             tracerDrawSize, tracerDrawSize },
                                tracerAnchor,
                                atan2f(bullet.direction.y, bullet.direction.x) * RAD2DEG,
                                WHITE);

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

                const char* levelText = TextFormat("NIVEL %d", GAME.run.level);
                DrawText(levelText,
                    (int)GAME.screen.Center.x - MeasureText(levelText, 54) / 2,
                    90, 54, SKYBLUE);

                // A tela de poder se anuncia: ela e rara (de cinco em cinco
                // niveis) e as cartas nela valem um slot, entao nao pode
                // parecer com a de status.
                const char* subtitle = levelUpIsPower ? "ESCOLHA UM PODER"
                                                      : "ESCOLHA UMA MELHORIA";
                DrawText(subtitle,
                    (int)GAME.screen.Center.x - MeasureText(subtitle, 24) / 2,
                    160, 24, levelUpIsPower ? (Color){ 190, 130, 255, 255 } : WHITE);

                if (levelUpIsPower) {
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

                    const Rectangle card = levelUpCards[slot];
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
                    const char* name = levelUpIsPower ? POWERS[choice].name
                                                      : UPGRADES[choice].name;
                    DrawText(name,
                        (int)(card.x + card.width / 2.0f) - MeasureText(name, 26) / 2,
                        (int)card.y + 40, 26,
                        levelUpIsPower ? (Color){ 200, 150, 255, 255 } : GOLD);

                    // A descricao e quebrada em duas linhas no espaco: carta de
                    // 300px nao cabe as frases maiores numa linha so.
                    const char* description = levelUpIsPower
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

                    const bool hasStatus = levelUpIsPower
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
                        levelUpStatsOpen ? "FECHAR STATUS" : "VER STATUS";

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
                if (levelUpStatsOpen) {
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

            if (GAME.gameState == GAME_OVER) {
                // escurecimento e menu entram juntos, em fade, sobre o mundo congelado
                float fade = Clamp(gameOverFadeTimer / gameOverFadeDuration, 0.0f, 1.0f);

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
            if (GAME.gameState == BOSS_DEFEATED) {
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

            if (GAME.gameState == VICTORY) {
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
    // Fechar no X tambem encerra a run: credita pela rampa, como abandonar.
    // Nao creditar aqui faria do X um jeito de nao perder nada - e portanto a
    // jogada otima para quem estivesse com a rampa baixa.
    cashOutRun();

    UnloadRenderTexture(screenTarget);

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

    UnloadMusicStream(menuMusic);
    UnloadMusicStream(gameMusic);
    CloseAudioDevice();
    CloseWindow();        // Close window and OpenGL context
    //--------------------------------------------------------------------------------------

    return 0;
}