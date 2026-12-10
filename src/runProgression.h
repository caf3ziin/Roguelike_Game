#pragma once

// ============================================================================
//  PROGRESSAO DA RUN: EXPERIENCIA, NIVEL E MELHORIAS
// ============================================================================
// Tudo aqui vale SO pela partida atual. O que o player compra na arvore de
// status e progressao permanente e fica no main.cpp / save.txt.
//
// Para acrescentar uma melhoria nova sao tres passos, todos neste par de
// arquivos:
//   1. um nome novo no enum UpgradeId, antes de UPGRADE_COUNT;
//   2. a linha correspondente em UPGRADES (runProgression.cpp), NA MESMA ORDEM;
//   3. o case dela em applyUpgrade (runProgression.cpp).
// Se ela so fizer sentido em certas condicoes, acrescente tambem a regra em
// isUpgradeAvailable.
// ============================================================================

#include "raylib.h"
#include "skillTreeDescriptions.h"   // SKILL_MAX_NODES
#include <random>
#include <vector>

// ---------------------------------------------------------------------------
// GANHO DE CADA NO DA ARVORE
// ---------------------------------------------------------------------------
// Vieram do main.cpp, onde eram locais. O lugar deles e aqui: sao numeros de
// BALANCEAMENTO, que e exatamente o assunto deste arquivo.
//
// Sao lidos por dois lados que tem que concordar: o applySkillLevels, que
// aplica o ganho no player, e os tooltips da arvore, que dizem ao jogador
// quanto cada no vale. Enquanto moravam no main() o desenho da arvore
// precisava recebe-los por parametro para poder falar o numero certo.

// Ganho de cada nivel. Estao nomeados porque as descricoes do tooltip leem
// daqui: mudando o balanceamento, o texto muda junto sozinho.
inline constexpr int attackPowerPerLevel = 5;
inline constexpr int defensePerLevel = 5;

// Ramos novos. Vitalidade e o buraco mais obvio que a arvore tinha: sem
// ela a vida base de 100 era o teto de erro do player a run inteira.
inline constexpr int healthPerVitalityLevel = 15;
inline constexpr int magicPowerPerLevel = 5;   // irmao do attackPowerPerLevel
inline constexpr int xpPercentPerLevel = 12;
inline constexpr int revivePercent = 40;

// Folego depois de levantar. Sem ele a mesma horda que matou o player o
// mata de novo no frame seguinte, e a carga some sem ele ver que existiu.
inline constexpr float reviveInvulnerability = 2.0f;
// Ganho de velocidade de CADA no do ramo de movimento, em ordem. Virou
// tabela porque os nos deixaram de valer todos a mesma coisa: o ultimo e
// o salto grande, os dois primeiros sao degraus curtos.
// Um ganho por NO, e nao um valor unico vezes o nivel: os degraus sao
// diferentes de proposito. Os tres ultimos sao menores que o terceiro
// porque o player ja corre muito ali - somando tudo da +3,0 em cima dos
// 3,8 de base, e o inimigo mais rapido do jogo (fora pos-vitoria) e 3,7.
inline constexpr float movementSpeedPerLevel[SKILL_MAX_NODES] =
    { 0.4f, 0.5f, 1.0f, 0.3f, 0.35f, 0.45f };

// Tipos de inimigo. Mora aqui porque a tabela de xp e indexada por eles, e
// tanto o main quanto esta progressao precisam do enum.
// CUIDADO: MINOTAUR_1..3 precisam ficar nesta ordem e grudados, porque o
// gatilho de chefe calcula o tipo com (EnemyType)(MINOTAUR_1 + bossesSpawned).
// Tipo normal novo entra ANTES deles.
enum EnemyType { ZOMBIE, WOLF, SKELETON, MINOTAUR_1, MINOTAUR_2, MINOTAUR_3 };

// ---------------------------------------------------------------------------
//  DIFICULDADE
// ---------------------------------------------------------------------------
// Escolhida no inicio de cada run e valida para ela inteira. O NORMAL e o jogo
// como ele e: todos os multiplicadores valem 1, entao mexer nos numeros base
// dos inimigos continua sendo mexer no normal, e os outros dois modos andam
// junto sozinhos.
//
// A dificuldade NAO mexe no dano dos inimigos - so em vida, agilidade e ouro.
// Dano e o numero que o player aprende a respeitar; mudar isso junto faria o
// facil virar outro jogo em vez de uma barra de vida mais curta.
enum Difficulty { DIFFICULTY_EASY, DIFFICULTY_NORMAL, DIFFICULTY_HARD,
                  DIFFICULTY_COUNT };

struct DifficultySettings {
    const char* name;
    const char* summary;       // uma linha, para a tela de escolha
    const char* detail;        // o que muda, em miudos

    float enemyHealthScale;    // vale para TODO inimigo, chefe incluso
    float enemySpeedScale;     // velocidade de andar
    float enemyAnimScale;      // <1 = animacao mais rapida, o golpe sai antes
    float chaseRangeScale;     // o quanto alem da tela ele ja vem atras

    int goldValueBonus;        // soma no minimo e no maximo de cada drop

    // Quantos inimigos ja estao no mapa quando a run comeca. Com o spawn em
    // anel eles nascem TODOS em volta do player, entao este numero e o peso da
    // primeira meia duzia de segundos - e por isso que ele e por dificuldade.
    int initialEnemies;

    // Quantos inimigos o jogo MIRA ter vivos no fim da run. E o numero que
    // define a dificuldade de verdade, porque e ele que o player sente: a
    // densidade da horda em volta dele.
    //
    // Antes nao existia: as levas por tempo soltavam inimigo num ritmo que
    // passava o que qualquer build conseguia matar, entao a populacao subia ate
    // o teto tecnico de 150 e ficava la - identica para build fraco, medio ou
    // maximo. O fim de run nao respondia mais ao player, e sobrar uma saida so
    // (correr) era consequencia disso, nao escolha de design.
    //
    // O DIFICIL herda 150, que e exatamente o que os tres modos faziam antes.
    int peakEnemies;
};

extern const DifficultySettings DIFFICULTIES[DIFFICULTY_COUNT];

// Teto de velocidade de inimigo normal. O player comeca com 3,8: sem este
// teto, o lobo (3,5) no dificil passaria para 4,0 e ficaria mais rapido que
// ele, e fugir deixaria de ser uma opcao em vez de ficar dificil.
inline constexpr float enemySpeedCap = 3.7f;

// Como o xp cai do inimigo. O player escolhe nas configuracoes: muitos orbes
// de 1 xp ficam melhor de ver, mas pesam quando a tela enche.
enum XpOrbMode { XP_ORBS_MANY, XP_ORBS_SINGLE };

// Melhorias que podem ser sorteadas ao subir de nivel. A ordem aqui e a mesma
// da tabela UPGRADES: as duas sao indexadas pelo mesmo numero, entao mexer
// numa exige mexer na outra.
enum UpgradeId {
    UP_DAMAGE, UP_MAX_HEALTH, UP_DEFENSE, UP_SPEED,
    UP_FIRE_RATE, UP_DASH_COOLDOWN, UP_MAGNET, UP_HEAL,
    UP_MULTISHOT, UP_PIERCE, UP_DASH_DAMAGE, UP_LIFESTEAL,
    UP_SMG, UP_REGEN, UP_RANGE, UP_MAGIC,
    UPGRADE_COUNT
};

// Orbe de experiencia largado por um inimigo morto. Usa a mesma mecanica do
// ouro: fica parado ate o player entrar no raio do ima, e dai e puxado
// acelerando ate encostar.
struct XpOrb {
    Vector2 position = { 0, 0 };
    int value = 1;
    float bobTimer = 0.0f;    // balancinho vertical, puramente visual
    float pullSpeed = 0.0f;   // velocidade atual da atracao
};

struct XpReward { int min; int max; };

// ---------------------------------------------------------------------------
//  ORBE DE VIDA
// ---------------------------------------------------------------------------
// Cura largada no mapa de tempos em tempos. Nasce FORA DA TELA, no mesmo anel
// dos inimigos: assim ela nunca aparece do nada na frente do player, mas fica
// perto o bastante para ser achada andando - num mapa de 5024px, um orbe solto
// em qualquer canto seria um orbe que ninguem acha.
struct HealthOrb {
    Vector2 position = { 0, 0 };
    float bobTimer = 0.0f;     // balancinho vertical, puramente visual
    float pullSpeed = 0.0f;    // velocidade da atracao, como no ouro e no xp
    float timeLeft = 0.0f;     // some sozinho: senao um orbe no mato travaria
    int frame = 0;             // uma das duas vagas para sempre
    float frameTimer = 0.0f;
};

struct Upgrade {
    const char* name;
    const char* description;
    int maxTimes;   // 0 = sem limite

    // Melhoria que esta trava: pegando uma, a outra some do sorteio pelo resto
    // da run. -1 = nao trava nada. Para valer dos dois lados, as duas linhas
    // precisam apontar uma para a outra.
    int excludes = -1;
};

// ---------------------------------------------------------------------------
//  STATS DO PLAYER QUE AS MELHORIAS MEXEM
// ---------------------------------------------------------------------------
// O struct Players do main herda deste, entao continua se escrevendo
// player.attackPower, player.dashCooldown e por ai vai. A vantagem e que o
// applyUpgrade pode receber so esta parte, sem conhecer o Players inteiro
// (que depende de camera, sprites, animacao e do resto do jogo).
struct PlayerRunStats {
    int healthPoints = 100;
    int maxHealthPoints = 100;   // vida cheia, usada para restaurar no inicio de cada run
    // Agora em float e bem mais perto do zumbi (2,0) que antes: o dash deixou
    // de ser luxo e virou a saida de cerco. Ainda um pouco acima do lobo (3,5),
    // entao da para escapar dele raspando.
    float speed = 3.8f;
    // Dano FISICO: bala, machado e a investida do dash. Sobe pelo ramo de
    // ataque da arvore e pela carta FORCA.
    int attackPower = 10;

    // Dano MAGICO: tudo que vem dos poderes. Comeca no mesmo 10 de proposito -
    // os poderes sao dados de graca a cada cinco niveis, e se eles dependessem
    // de um investimento que o player ainda nao fez, chegariam causando zero e
    // pareceriam quebrados. Sobe pelo ramo ARCANO e pela carta ARCANO.
    //
    // Separar os dois e o que cria build: antes um numero so alimentava o tiro
    // E os seis poderes, entao nao havia escolha nenhuma a fazer.
    int magicPower = 10;
    int defense = 0;

    // Cadencia de tiro: attackDelay e o intervalo minimo entre dois disparos.
    float attackDelay = 1.0f;
    float dashCooldown = 5.0f;   // espera entre um dash e o proximo

    // Estes nascem e morrem na run: nenhum deles passa pela arvore de status.
    int projectileCount = 1;     // balas por disparo (leque)
    int projectilePierce = 0;    // inimigos a mais que a bala atravessa
    int dashDamage = 0;          // dano ao atravessar um inimigo dashando (0 = desligado)
    int lifeSteal = 0;           // vida recuperada por inimigo morto
    float magnetScale = 1.0f;    // multiplicador do raio do ima de coleta

    // Regeneracao passiva, em vida por SEGUNDO. Como healthPoints e inteiro, a
    // cura nao pode ser somada direto todo frame (0,008 de vida por frame
    // truncaria para zero e nunca curaria nada): o que sobra fica guardado em
    // regenCarry ate fechar 1 de vida.
    float healthRegen = 0.0f;
    float regenCarry  = 0.0f;

    // Alcance do tiro, em PIXELS percorridos antes da bala sumir. Era um tempo
    // de tela fixo de 5s que, na velocidade da bala, dava 3000px - quase cinco
    // vezes a metade da tela, ou seja, alcance nenhum na pratica.
    float projectileRange = 420.0f;

    // Multiplicador do dano de CADA projetil, aplicado na hora do disparo.
    // Fica separado do attackPower de proposito: assim as melhorias de dano
    // continuam somando no valor cheio e o corte do SMG vale sempre metade,
    // em vez de cortar a base e distorcer tudo que vier depois.
    float damageScale = 1.0f;
};

// ---------------------------------------------------------------------------
//  ESTADO DE XP E NIVEL DA RUN
// ---------------------------------------------------------------------------
// Quantas cartas a tela de melhoria mostra sem o ramo ESCOLHA, e o teto com
// ele todo comprado. Mais que cinco nao cabe em 1280 de largura com texto
// legivel dentro de cada carta.
inline constexpr int levelUpBaseCards = 3;
inline constexpr int levelUpMaxCards  = 5;

struct RunProgress {
    std::vector<XpOrb> orbs;

    // Orbes de vida no chao, no maximo healthOrbMaxActive ao mesmo tempo, e o
    // relogio ate o proximo nascer.
    std::vector<HealthOrb> healthOrbs;
    float healthOrbTimer = 0.0f;

    int level = 1;
    int xp = 0;                // xp acumulado rumo ao proximo nivel
    float elapsed = 0.0f;      // tempo de jogo desta run, em segundos
    int pendingLevelUps = 0;   // niveis subidos ainda sem melhoria escolhida

    // Brilho de level up tocando sobre o player. Enquanto toca, o jogo segue
    // rodando; a tela de melhoria so abre quando a animacao termina.
    bool effectPlaying = false;
    int effectFrame = 0;
    float effectTimer = 0.0f;

    // As 3 opcoes sorteadas, como indices da tabela UPGRADES. -1 = vazio.
    // Cartas da tela de melhoria. Cabem ate levelUpMaxCards porque o ramo
    // ESCOLHA da arvore acrescenta cartas; quantas valem de verdade esta em
    // choiceCount, e as sobrando ficam em -1.
    int choices[levelUpMaxCards] = { -1, -1, -1, -1, -1 };
    int choiceCount = 3;

    // Qual das 3 cartas esta marcada (0..2), ou -1 se nenhuma. O clique na
    // carta so marca; quem aplica a melhoria e o botao de confirmar.
    int selected = -1;

    // Quantas vezes cada melhoria ja foi pega NESTA run, para respeitar o teto
    // de cada uma no sorteio.
    int upgradeTaken[UPGRADE_COUNT] = { 0 };

    void reset();
};

// ---------------------------------------------------------------------------
//  AJUSTES DE BALANCEAMENTO
// ---------------------------------------------------------------------------
// Pisos: abaixo disto a melhoria deixaria de ter efeito util, entao ela para
// de ser oferecida em vez de virar uma carta morta no sorteio.
inline constexpr float attackDelayFloor  = 0.08f;   // teto pratico de cadencia de tiro
inline constexpr float dashCooldownFloor = 1.2f;

// Curva de nivel: o xp pedido cresce ~28% a cada nivel. Com o zumbi valendo de
// 3 a 6, o nivel 2 sai com ~5 zumbis e o 10 com ~213 acumulados - rapido no
// comeco da run e cada vez mais espacado.
// Foi afrouxada quando os poderes entraram: com 25 e 1,28 o player chegava no
// primeiro chefe (100 mortes) por volta do nivel 8, e como a tela de poder sai
// de 5 em 5 niveis, isso dava uma carta de poder so a run inteira ate ali. Com
// 15 e 1,18 o mesmo ponto cai por volta do nivel 12, que ja rende duas.
inline constexpr float xpBaseRequirement   = 15.0f;
inline constexpr float xpRequirementGrowth = 1.18f;

// Coleta dos orbes. O ima e maior e puxa mais forte que o do ouro, porque orbe
// de xp aparece muito mais.
inline constexpr float xpMagnetRadius     = 130.0f;
inline constexpr float xpPickupRadius     = 18.0f;
inline constexpr float xpPullSpeedStart   = 80.0f;
inline constexpr float xpPullAcceleration = 1100.0f;
inline constexpr float xpOrbSize          = 7.0f;   // PLACEHOLDER: lado do quadradinho ciano

// Tetos de custo do modo "muitos orbes": um por inimigo e um global. Acima do
// global ate o chefe larga orbe unico, senao matar tres minotauros encheria a
// tela de uma vez.
inline constexpr int xpOrbsPerDropCap = 12;
inline constexpr int xpOrbsActiveCap  = 400;

// ---- PROGRESSAO DE DIFICULDADE ----
// O lobo e bem mais perigoso que o zumbi, entao a run comeca sem nenhum. Ele
// so entra depois de wolfUnlockKills mortes, e com uma fatia pequena que vai
// crescendo ate o teto em wolfRampKills.
inline constexpr int   wolfUnlockKills     = 50;
inline constexpr int   wolfRampKills       = 250;
inline constexpr float wolfChanceAtUnlock  = 0.10f;
inline constexpr float wolfChanceMax       = 0.45f;

// O esqueleto e o oposto do lobo: fraco, entao ja aparece desde o primeiro
// minuto. O que cresce e a QUANTIDADE - a fatia dele sobe de forma continua
// ate o teto em skeletonRampKills, e o que sobra continua saindo zumbi.
// O teto somado ao do lobo tem que deixar sobra: 0,45 + 0,40 ainda guarda 15%
// de zumbi no fim da run.
inline constexpr int   skeletonRampKills    = 250;
inline constexpr float skeletonChanceStart  = 0.20f;
inline constexpr float skeletonChanceMax    = 0.40f;

// Cura por segundo que cada carta de REGENERACAO acrescenta. Com o teto de 4
// cartas da 2 de vida por segundo - forte, mas ainda longe do vampirismo no
// talo, que com a tela cheia de inimigo cura muito mais que isso.
inline constexpr float healthRegenPerStack = 0.5f;

// Quanto cada carta de PERFURANTE acrescenta, na ordem em que sao pegas: a
// primeira vale 1 inimigo a mais, a segunda 2, a terceira 2 e a quarta 5.
// Carta que escala assim premia quem aposta no ramo em vez de dar sempre o
// mesmo pouquinho - e o salto da ultima e o que faz valer chegar la.
inline constexpr int pierceGainPerCard[] = { 1, 2, 2, 5 };
inline constexpr int pierceCardCount =
    (int)(sizeof(pierceGainPerCard) / sizeof(pierceGainPerCard[0]));

// Soma de todos os ganhos: e o teto de inimigos que UMA bala atravessa.
inline constexpr int pierceTotalMax = 1 + 2 + 2 + 5;

// Quanto cada carta de +ALCANCE multiplica o alcance do tiro. Composto, entao
// as quatro cartas juntas levam os 420px base para ~1025 - mais que o dobro,
// e ainda bem abaixo dos 3000 de antes.
inline constexpr float projectileRangeGrowth = 1.25f;

// ---- ONDE O INIMIGO NASCE E ATE ONDE ELE EXISTE ----
// Antes o inimigo nascia em qualquer canto de um mapa de 5024px: a maioria
// passava a run inteira longe, vagando onde ninguem via, e o que chegava perto
// chegava por acaso. Agora ele nasce num ANEL em volta do player e some se
// ficar para tras - o que existe, existe perto, e a pressao e constante.
//
// O minimo do anel e o numero mais importante daqui: a tela tem 1280x720 com o
// player no centro, entao do centro ate o canto vai raiz(640^2 + 360^2) = 734.
// Qualquer raio acima disso cai FORA da tela em qualquer direcao, e por isso
// inimigo nenhum aparece do nada na frente do player.
inline constexpr float enemySpawnRingMin = 780.0f;   // 46px de folga alem do canto da tela
inline constexpr float enemySpawnRingMax = 1000.0f;

// Dentro deste raio o inimigo persegue; fora dele, vaga. Tem que ser MAIOR que
// o anel de spawn, senao o que nasce fica vagando em vez de vir para cima.
inline constexpr float enemyChaseRadius = 1150.0f;

// Alem disto o inimigo e removido. Tem que ser maior que o raio de perseguicao
// (inclusive depois do multiplicador da dificuldade), senao ele sumiria ainda
// perseguindo. Chefe nunca e removido.
inline constexpr float enemyDespawnRadius = 1600.0f;

// Teto TECNICO de inimigos vivos ao mesmo tempo. A separacao entre eles compara
// cada um com todos os outros, que e custo ao quadrado: com 150 sao 22 mil
// comparacoes por frame, e o dobro disso ja apareceria no fps.
//
// Isto NAO e mais o numero que define a dificuldade: quem faz isso e o
// peakEnemies da tabela DIFFICULTIES. Aqui e so o limite que o motor aguenta,
// e por isso ele tem que ser >= o maior peakEnemies dos modos.
inline constexpr int enemyPopulationCap = 150;

// Quantos nascem quando a run comeca: agora sai da dificuldade escolhida
// (campo initialEnemies da tabela DIFFICULTIES).

// ---------------------------------------------------------------------------
//  QUANTO DO OURO DA RUN O PLAYER LEVA EMBORA
// ---------------------------------------------------------------------------
// Antes, sair a qualquer momento levava 100% - e sem custo nenhum para parar, a
// jogada otima era farmar ate ficar perigoso e cair fora. Decisao que nao
// custa nada nao e decisao.
//
// Agora a porcentagem SOBE com as mortes, de runGoldBaseKeep ate 100%. Rampa e
// nao paredao, de proposito: num paredao ("50% ate 100 mortes, 100% depois")
// existe um instante em que morrer de proposito e a jogada certa, e qualquer
// regra que se vence com uma acao chata ensina o jogador a ser chato.
//
// Abandonar vale o mesmo que morrer, pelo mesmo motivo: se abandonar valesse
// menos, bastava andar ate um zumbi para converter um no outro.
inline constexpr float runGoldBaseKeep = 0.50f;

// Onde a rampa PARA enquanto ainda houver chefe para matar. Abaixo de 100% de
// proposito: antes ela fechava em 100% com 100 mortes, que e exatamente o
// numero em que o primeiro chefe NASCE. Ou seja, o player chegava nos 100% no
// instante em que o chefe aparecia e podia dar as costas para ele sem perder um
// ouro - o chefe nao tinha nada a oferecer no eixo do dinheiro.
//
// Os ultimos pontos agora sao do chefe: matar um chefe deposita (bankRunGold),
// e deposito e 100% por definicao. Quem nao quiser encarar leva 90% e esta tudo
// certo - a diferenca e premio por enfrentar, nunca castigo por desistir.
//
// Morrer para o chefe tambem paga os 90%: a rampa nao sabe COMO a run acabou,
// entao tentar nunca vale menos que fugir.
inline constexpr float runGoldBossKeep    = 0.90f;
inline constexpr int   runGoldFullAtKills = 100;   // mortes para a rampa encher

// Derivado, e nao um literal, para os tres numeros nunca sairem de sincronia:
// a rampa tem que chegar no topo exatamente nas runGoldFullAtKills mortes.
inline constexpr float runGoldKeepPerKill =
    (runGoldBossKeep - runGoldBaseKeep) / (float)runGoldFullAtKills;

// A conta usa as mortes DESDE O ULTIMO DEPOSITO, e nao as da run inteira:
// matar um chefe guarda o que ja foi juntado e a rampa recomeca, entao
// continuar arrisca so o ouro novo.
//
// bossPending diz se ainda ha chefe vivo ou por vir nesta run. Sem nenhum - os
// tres ja mortos, run em modo sobrevivencia - nao existe mais chefe de quem
// ganhar os ultimos 10%, entao a rampa volta a fechar em 100%. Deixar os 90%
// ali viraria um imposto permanente em cima de quem venceu o jogo.
float runGoldKeepRatio(int killsSinceBank, bool bossPending);

// ---- DEPOIS DA VITORIA ----
// Quem vence os tres chefes pode seguir jogando, e dali em diante a corda vai
// apertando sozinha: a cada postVictoryStep segundos os inimigos ficam
// postVictoryGrowth mais rapidos e mais fortes, COMPOSTO - entao a curva sobe
// cada vez mais rapido, e a pergunta deixa de ser "da para vencer" e passa a
// ser "quanto tempo voce aguenta".
//
// Vida fica de fora: ela ja cresce ate 3x com a run, e empilhar os dois
// transformaria cada zumbi numa esponja sem deixar a luta mais perigosa.
inline constexpr float postVictoryStep     = 30.0f;
inline constexpr float postVictoryGrowth   = 1.15f;
inline constexpr float postVictoryMaxScale = 6.0f;

// Teto de velocidade depois da vitoria. Maior que o enemySpeedCap de proposito:
// ali o teto existia para o player sempre poder fugir, e aqui perder essa saida
// e justamente o ponto.
inline constexpr float postVictorySpeedCap = 6.5f;

float postVictoryScale(float secondsSinceVictory);

// ---- LEVAS POR TEMPO ----
// As levas vem cada vez mais seguidas conforme a run avanca. O que elas NAO
// fazem mais e definir o tamanho da horda: isso agora e o peakEnemies da
// dificuldade. A leva so preenche o que esta faltando para chegar nele.
inline constexpr float enemySpawnIntervalStart = 2.4f;
inline constexpr float enemySpawnIntervalMin   = 0.7f;

// Que fatia da FALTA cada leva traz. Proporcional, e nao um numero fixo, por
// dois motivos:
//
// 1. O numero fixo era um degrau - (int)(1 + 3*progresso) travava em 1 inimigo
//    por leva ate os dois minutos de run. Nesse trecho a reposicao ficava
//    abaixo do que o player matava e o mapa esvaziava no meio da run.
// 2. Proporcional da alivio na medida do estrago: limpar a volta com um poder
//    traz um quarto de volta na primeira leva, menos na seguinte, menos na
//    outra. Quem limpou muito sente que limpou.
inline constexpr float enemySpawnFillFraction = 0.25f;

// Que FRACAO das mortes volta na hora, fora das levas. Menos de 1 de proposito:
// em 1 (como era) matar nunca diminuia a horda, porque cada morte repunha a si
// mesma - a populacao so sabia subir, e nenhum poder ou rajada dava alivio
// nenhum porque tudo voltava no mesmo frame. Em 0 o mapa esvazia: nas levas
// sozinhas, um build forte passava 85% da run sem inimigo na tela.
//
// Como morte e inteira e a fracao nao, o resto fica guardado em respawnCarry
// ate fechar um inimigo - a mesma solucao do regenCarry da vida.
inline constexpr float enemyRespawnPerKill = 0.5f;

// ---- ORBE DE VIDA ----
// No maximo dois no chao ao mesmo tempo, nascendo em intervalos sorteados.
inline constexpr int   healthOrbMaxActive   = 2;
inline constexpr float healthOrbSpawnMin    = 12.0f;   // segundos entre um e o proximo
inline constexpr float healthOrbSpawnMax    = 25.0f;
inline constexpr float healthOrbLifetime    = 40.0f;   // depois disso some sozinho

// Cura uma FATIA da vida maxima, e nao um numero fixo: com VITALIDADE a vida
// maxima cresce, e um valor fixo iria encolhendo de importancia ate virar nada.
inline constexpr float healthOrbHealFraction = 0.25f;

inline constexpr float healthOrbMagnetRadius = 110.0f;
inline constexpr float healthOrbPickupRadius = 22.0f;
inline constexpr float healthOrbPullSpeedStart   = 70.0f;
inline constexpr float healthOrbPullAcceleration = 900.0f;
inline constexpr float healthOrbFrameDuration    = 0.12f;
inline constexpr float healthOrbDrawSize         = 32.0f;

// Halo amarelo em volta do orbe. O sprite e verde e pequeno, e o chao tambem e
// verde: sem o halo ele passa despercebido a dois passos de distancia.
inline constexpr float healthOrbHaloRadius = 26.0f;
inline constexpr float healthOrbHaloPulse  = 3.5f;

// Brilho de cura sobre o player. Aparece na cura PONTUAL (orbe e CURATIVO) e
// nao na regeneracao passiva: aquela cura um pouquinho todo frame, e o brilho
// ficaria aceso o tempo todo em vez de avisar alguma coisa.
inline constexpr float healEffectFrameDuration = 0.07f;
inline constexpr float healEffectSize          = 72.0f;

// Quanto a animacao de ATAQUE e acelerada em relacao as outras do mesmo
// inimigo. Abaixo de 1 o golpe sai antes, e acertar o player fica mais facil.
inline constexpr float enemyAttackSpeedUp = 0.55f;

// Vida e dano dos inimigos normais crescem com a run. Os DOIS medidores
// contam e vale o que estiver mais adiantado: so por mortes, dava para segurar
// a dificuldade fugindo sem matar; so por tempo, castigava quem joga rapido.
inline constexpr int   enemyScaleKillsToMax   = 300;
inline constexpr float enemyScaleSecondsToMax = 420.0f;   // 7 minutos
inline constexpr float enemyScaleMax          = 3.0f;     // teto: 3x a vida e o dano base

inline constexpr float levelUpFrameDuration = 0.07f;   // 8 frames em ~0,56s
inline constexpr float levelUpEffectSize    = 128.0f;  // 32px da planilha no tamanho do player

// ---- O QUE O ATAQUE FISICO DE FATO MULTIPLICA ----
// Por muito tempo, so a bala. O machado batia 30 fixo e a investida do dash
// 25 por carta, nenhum dos dois olhando para o attackPower - enquanto a vida
// do inimigo multiplica por enemyScaleMax (3x) ao longo da run e por mais 1,4
// no dificil.
//
// O resultado era um presente que estragava: o machado que o PRIMEIRO chefe
// larga chegava no segundo sem furar nada, e a INVESTIDA (3 cartas de
// investimento) virava carta morta depois do terceiro minuto. E tornava o ramo
// ARCANO estritamente melhor que o de ataque para quem tivesse o machado.
//
// Agora os dois escalam com o ataque fisico. Os fatores estao calibrados para
// que, no attackPower de fabrica (10), o dano saia IDENTICO ao de antes: 30 no
// machado e 25/50/75 na investida. Quem quiser os numeros fixos de volta troca
// as duas funcoes por um return constante.
inline constexpr int axeDamagePerPhysical = 3;   // 3 x 10 = os 30 de sempre

// Dano de uma machadada, dado o ataque fisico atual.
int axeDamage(const PlayerRunStats& stats);

// Dano de atravessar um inimigo dashando. Devolve 0 quando a INVESTIDA ainda
// nao foi pega - ali o dash nao fere, e nao e para ferir 1.
int dashHitDamage(const PlayerRunStats& stats);

// A tabela mora no .cpp: e la que se mexe para acrescentar melhoria.
extern const Upgrade UPGRADES[UPGRADE_COUNT];

// ---------------------------------------------------------------------------
//  FUNCOES
// ---------------------------------------------------------------------------

// Quanto a vida e o dano de um inimigo NORMAL sao multiplicados ao nascer,
// conforme a run avanca. Chefe nao passa por aqui: ele ja nasce grande e em
// marcos fixos. Devolve 1.0 no comeco da run e nunca passa de enemyScaleMax.
float enemyStatScale(int enemiesKilled, float runSeconds);

// O quanto a run ja avancou, de 0 a 1. Os DOIS medidores contam e vale o mais
// adiantado: so por mortes, dava para segurar a dificuldade fugindo sem matar;
// so por tempo, castigava quem joga rapido. E a mesma conta que move a vida
// dos inimigos e o ritmo das levas, de proposito - as duas coisas sobem juntas.
float runProgressFraction(int enemiesKilled, float runSeconds);

// Quanto tempo entre uma leva de inimigos e a proxima. Comecam espacadas e
// terminam seguidas.
float enemySpawnInterval(int enemiesKilled, float runSeconds);

// Quantos inimigos o jogo MIRA ter vivos agora, dada a dificuldade e o quanto a
// run avancou: vai do initialEnemies ao peakEnemies pelo mesmo medidor de
// progresso que move a vida dos inimigos. E o teto da horda - nunca passa daqui
// por leva nem por reposicao.
int enemyTargetPopulation(const DifficultySettings& rules,
                          int enemiesKilled, float runSeconds);

// Quantos inimigos UMA leva traz, dado quantos estao faltando para o alvo.
// Devolve 0 quando a horda ja esta cheia: leva vazia e timer girando de graca.
int enemyWaveSize(int missing);

// Fatia dos inimigos novos que nasce lobo, conforme a run avanca. Devolve 0
// antes da trava, entao o inicio da run sai so com zumbi sem nenhum caso
// especial: a mesma funcao serve para o spawn inicial e para o respawn.
float wolfSpawnChance(int enemiesKilled);

// Fatia dos inimigos novos que nasce esqueleto. Comeca ja em
// skeletonChanceStart (ele existe desde o primeiro spawn) e cresce ate o teto.
float skeletonSpawnChance(int enemiesKilled);

// Sorteia o tipo de UM inimigo normal, dado um numero ja sorteado em [0,1).
// Concentrar o sorteio aqui e o que mantem o spawn inicial e o respawn com a
// mesma composicao: os dois chamam esta funcao, e nao cada um a sua regra.
EnemyType rollNormalEnemy(int enemiesKilled, float roll);

// Quanto xp este tipo de inimigo larga (faixa sorteavel).
XpReward getEnemyXpReward(EnemyType type);

// Xp necessario para sair do nivel informado.
int xpToNextLevel(int level);

// Monta os orbes que um inimigo morto larga em `origin`, no modo escolhido.
void spawnXpOrbs(RunProgress& run, EnemyType type, Vector2 origin,
                 XpOrbMode mode, std::mt19937& gen);

// Soma xp e sobe quantos niveis couberem (um orbe de chefe pode valer mais de
// um de uma vez). Cada nivel vira uma escolha de melhoria na fila. Devolve
// quantos niveis subiu.
int grantXp(RunProgress& run, int amount);

// Uma melhoria so entra no sorteio se ainda fizer diferenca: curar com a vida
// cheia ou reduzir uma cadencia que ja bateu o piso seria carta desperdicada.
bool isUpgradeAvailable(int id, const PlayerRunStats& stats, const RunProgress& run);

// Sorteia 3 melhorias DISTINTAS entre as disponiveis e zera a marcacao.
void rollUpgradeChoices(RunProgress& run, const PlayerRunStats& stats,
                        std::mt19937& gen, int cardCount);

// Linha de estado da carta, mostrada no rodape dela no lugar do antigo
// "ja pego Nx". Em vez de contar quantas vezes a melhoria foi pega, mostra o
// que ela ja rendeu - que e a pergunta que o player realmente faz na hora de
// escolher: "quanto eu ja tenho disso?".
//
// Escreve em `out` em vez de devolver um ponteiro porque o TextFormat da raylib
// gira um anel de buffers internos: o texto de uma chamada some depois de umas
// poucas chamadas seguintes, e sao tres cartas desenhadas no mesmo frame.
//
// Devolve false quando nao ha nada a mostrar (melhoria ainda nao pega, ou sem
// numero que valha a pena); nesse caso `out` recebe string vazia.
bool upgradeStatusLine(int id, const PlayerRunStats& stats,
                       const RunProgress& run, char* out, int outSize);

// Aplica a melhoria e conta que ela foi pega.
// Nao mexe em body.speed: quem chama sincroniza, porque o corpo que anda e do
// Players e nao desta parte.
void applyUpgrade(int id, PlayerRunStats& stats, RunProgress& run);