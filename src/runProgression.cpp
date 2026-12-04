#include "runProgression.h"

#include "raymath.h"   // Clamp
#include <math.h>      // powf, fmaxf

using namespace std;

// ---------------------------------------------------------------------------
//  TABELA DE MELHORIAS
// ---------------------------------------------------------------------------
// A ordem tem que bater com o enum UpgradeId do .h, linha por linha.
//
// As TRES PRIMEIRAS sao sem teto de proposito: e isso que garante que sempre
// existam pelo menos 3 melhorias disponiveis para sortear, por mais longa que
// a run seja. Sem elas a tela poderia abrir com menos de 3 cartas.
const Upgrade UPGRADES[UPGRADE_COUNT] = {
    { "FORCA",        "+4 de dano por tiro",                0 },
    { "VITALIDADE",   "+20 de vida maxima e atual",         0 },
    { "+ARMADURA",    "+3 de defesa",                       0 },
    { "AGILIDADE",    "+1 de velocidade de movimento",      5 },
    { "GATILHO LEVE", "dispara 15% mais rapido",            6 },
    { "+FOLEGO",      "-0.6s no cooldown do dash",          5 },
    { "COBICA",       "+40% no raio de coleta",             4 },
    { "CURATIVO",     "recupera 40 de vida",                0 },
    { "ESCOPETA",     "+1 projetil por disparo",            4, UP_SMG },
    { "PERFURANTE",   "a bala atravessa +1 inimigo",        4 },
    { "INVESTIDA",    "o dash fere quem for atravessado",   3 },
    { "VAMPIRISMO",   "+2 de vida por inimigo morto",       5 },
    { "SMG",          "dispara 2x mais rapido, metade do dano", 1, UP_MULTISHOT },
    { "REGENERACAO",  "+0.5 de vida por segundo",           4 },
    { "+ALCANCE",     "o tiro vai 25% mais longe",          4 },
};

// ---------------------------------------------------------------------------
//  DIFICULDADE
// ---------------------------------------------------------------------------
// A ordem tem que bater com o enum Difficulty. O NORMAL e a linha neutra: todo
// multiplicador dele e 1, de proposito. Assim o balanceamento continua morando
// nos numeros base dos inimigos, e os outros dois modos sao so um desvio em
// cima deles - mexeu no zumbi, os tres modos acompanham.
const DifficultySettings DIFFICULTIES[DIFFICULTY_COUNT] = {
    {
        "FACIL",
        "para aprender o jogo",
        "inimigos com 30% menos vida e menos ouro por drop",
        0.70f,   // vida
        1.00f,   // velocidade
        1.00f,   // animacao
        1.00f,   // alcance de perseguicao
        -1       // ouro: larga 1 a 2 em vez de 1 a 3
    },
    {
        "NORMAL",
        "o jogo como foi pensado",
        "equilibrio padrao de vida, velocidade e ouro",
        1.00f,
        1.00f,
        1.00f,
        1.00f,
        0
    },
    {
        "DIFICIL",
        "para quem ja conhece a run",
        "inimigos com +40% de vida, mais rapidos e mais ouro",
        1.40f,
        1.15f,   // andar
        0.85f,   // animacao mais curta: o golpe sai antes
        1.30f,   // comecam a perseguir de fora da tela
        +1       // ouro: larga 2 a 4
    },
};

// ---------------------------------------------------------------------------
//  EXPERIENCIA
// ---------------------------------------------------------------------------

// Acompanha o quanto cada inimigo custa para matar: o lobo tem menos vida que
// o zumbi, mas e bem mais rapido e perigoso, entao vale um pouco mais.
XpReward getEnemyXpReward(EnemyType type) {
    switch (type) {
        case WOLF:       return {   5,   9 };
        // Esqueleto morre mais facil que o zumbi, entao vale um pouco menos:
        // o que ele acrescenta de xp por minuto vem da quantidade.
        case SKELETON:   return {   2,   4 };
        case MINOTAUR_1: return {  60,  90 };
        case MINOTAUR_2: return { 100, 140 };
        case MINOTAUR_3: return { 150, 200 };
        case ZOMBIE:
        default:         return {   3,   6 };
    }
}

// ---------------------------------------------------------------------------
//  PROGRESSAO DE DIFICULDADE
// ---------------------------------------------------------------------------
float runProgressFraction(int enemiesKilled, float runSeconds) {
    const float byKills = enemyScaleKillsToMax > 0
        ? (float)enemiesKilled / (float)enemyScaleKillsToMax
        : 1.0f;
    const float byTime = enemyScaleSecondsToMax > 0.0f
        ? runSeconds / enemyScaleSecondsToMax
        : 1.0f;

    // Vale o medidor mais adiantado dos dois.
    return Clamp(fmaxf(byKills, byTime), 0.0f, 1.0f);
}

float enemyStatScale(int enemiesKilled, float runSeconds) {
    const float progress = runProgressFraction(enemiesKilled, runSeconds);

    return 1.0f + (enemyScaleMax - 1.0f) * progress;
}

float enemySpawnInterval(int enemiesKilled, float runSeconds) {
    const float progress = runProgressFraction(enemiesKilled, runSeconds);

    return enemySpawnIntervalStart +
           (enemySpawnIntervalMin - enemySpawnIntervalStart) * progress;
}

int enemySpawnBatch(int enemiesKilled, float runSeconds) {
    const float progress = runProgressFraction(enemiesKilled, runSeconds);

    const float batch = (float)enemySpawnBatchStart +
        (float)(enemySpawnBatchMax - enemySpawnBatchStart) * progress;

    // Arredonda para baixo e garante pelo menos um: uma leva vazia seria um
    // timer girando sem efeito nenhum.
    int rounded = (int)batch;
    if (rounded < 1)
        rounded = 1;

    return rounded;
}

float wolfSpawnChance(int enemiesKilled) {
    if (enemiesKilled < wolfUnlockKills)
        return 0.0f;   // inicio da run: so zumbi

    const float span = (float)(wolfRampKills - wolfUnlockKills);
    const float progress = span > 0.0f
        ? Clamp((float)(enemiesKilled - wolfUnlockKills) / span, 0.0f, 1.0f)
        : 1.0f;

    return wolfChanceAtUnlock + (wolfChanceMax - wolfChanceAtUnlock) * progress;
}

float skeletonSpawnChance(int enemiesKilled) {
    const float progress = skeletonRampKills > 0
        ? Clamp((float)enemiesKilled / (float)skeletonRampKills, 0.0f, 1.0f)
        : 1.0f;

    return skeletonChanceStart +
           (skeletonChanceMax - skeletonChanceStart) * progress;
}

EnemyType rollNormalEnemy(int enemiesKilled, float roll) {
    // Faixas acumuladas na MESMA sorteada: lobo primeiro, esqueleto depois, e o
    // que sobrar e zumbi. Com uma sorteada so, as fatias nunca se somam acima
    // de 1 por acidente - o maximo que acontece e sobrar menos zumbi.
    const float wolfChance     = wolfSpawnChance(enemiesKilled);
    const float skeletonChance = skeletonSpawnChance(enemiesKilled);

    if (roll < wolfChance)
        return WOLF;

    if (roll < wolfChance + skeletonChance)
        return SKELETON;

    return ZOMBIE;
}

int xpToNextLevel(int level) {
    return (int)(xpBaseRequirement * powf(xpRequirementGrowth, (float)(level - 1)));
}

void spawnXpOrbs(RunProgress& run, EnemyType type, Vector2 origin,
                 XpOrbMode mode, mt19937& gen) {
    const XpReward reward = getEnemyXpReward(type);
    uniform_int_distribution<int> ranXp(reward.min, reward.max);
    const int xpDropped = ranXp(gen);

    // O teto global derruba o modo "muitos" quando a tela ja esta cheia.
    const bool asManyOrbs =
        mode == XP_ORBS_MANY && (int)run.orbs.size() < xpOrbsActiveCap;

    if (!asManyOrbs) {
        XpOrb orb;
        orb.position = origin;
        orb.value = xpDropped;
        run.orbs.push_back(orb);
        return;
    }

    int orbCount = xpDropped;
    if (orbCount > xpOrbsPerDropCap)
        orbCount = xpOrbsPerDropCap;
    if (orbCount < 1)
        orbCount = 1;   // guarda a divisao abaixo se o xp for ajustado para 0

    uniform_real_distribution<float> ranSpread(-18.0f, 18.0f);

    for (int i = 0; i < orbCount; i++) {
        XpOrb orb;
        orb.position = Vector2Add(origin, (Vector2){ ranSpread(gen), ranSpread(gen) });

        // O valor total e dividido entre os orbes, com o resto nos primeiros:
        // assim a soma bate exatamente com o sorteado, mesmo batendo no teto.
        orb.value = xpDropped / orbCount + (i < xpDropped % orbCount ? 1 : 0);
        run.orbs.push_back(orb);
    }
}

int grantXp(RunProgress& run, int amount) {
    run.xp += amount;

    int levelsGained = 0;

    // while e nao if: um orbe de chefe pode valer mais de um nivel de uma vez,
    // e nenhuma escolha de melhoria pode se perder no caminho.
    while (run.xp >= xpToNextLevel(run.level)) {
        run.xp -= xpToNextLevel(run.level);
        run.level++;
        run.pendingLevelUps++;
        levelsGained++;
    }

    if (levelsGained > 0) {
        // Reinicia o brilho do zero. Subir dois niveis junto toca a animacao
        // uma vez so, e nao duas sobrepostas.
        run.effectPlaying = true;
        run.effectFrame = 0;
        run.effectTimer = 0.0f;
    }

    return levelsGained;
}

// ---------------------------------------------------------------------------
//  MELHORIAS
// ---------------------------------------------------------------------------

bool isUpgradeAvailable(int id, const PlayerRunStats& stats, const RunProgress& run) {
    if (UPGRADES[id].maxTimes > 0 && run.upgradeTaken[id] >= UPGRADES[id].maxTimes)
        return false;

    // Escolha que fecha porta: pegou a rival, esta some do sorteio pelo resto
    // da run (SMG x ESCOPETA, por exemplo).
    const int rival = UPGRADES[id].excludes;
    if (rival >= 0 && run.upgradeTaken[rival] > 0)
        return false;

    if (id == UP_HEAL)
        return stats.healthPoints < stats.maxHealthPoints;

    if (id == UP_FIRE_RATE)
        return stats.attackDelay > attackDelayFloor;

    if (id == UP_DASH_COOLDOWN)
        return stats.dashCooldown > dashCooldownFloor;

    return true;
}

void rollUpgradeChoices(RunProgress& run, const PlayerRunStats& stats, mt19937& gen) {
    int pool[UPGRADE_COUNT];
    int poolSize = 0;

    for (int id = 0; id < UPGRADE_COUNT; id++) {
        if (isUpgradeAvailable(id, stats, run))
            pool[poolSize++] = id;
    }

    for (int slot = 0; slot < 3; slot++) {
        // As tres melhorias sem teto garantem poolSize >= 3. A guarda fica de
        // pe mesmo assim: se um dia alguem puser teto nelas, a tela mostra
        // menos cartas em vez de ler lixo do vetor.
        if (poolSize == 0) {
            run.choices[slot] = -1;
            continue;
        }

        uniform_int_distribution<int> ranPick(0, poolSize - 1);
        const int picked = ranPick(gen);

        run.choices[slot] = pool[picked];
        pool[picked] = pool[--poolSize];   // tira do pool: nao repete carta
    }

    run.selected = -1;   // cada tela comeca sem nada marcado
}

void applyUpgrade(int id, PlayerRunStats& stats, RunProgress& run) {
    switch (id) {
        case UP_DAMAGE:
            stats.attackPower += 4;
            break;

        case UP_MAX_HEALTH:
            stats.maxHealthPoints += 20;
            stats.healthPoints += 20;   // senao a vida nova nasce vazia
            break;

        case UP_DEFENSE:
            stats.defense += 3;
            break;

        case UP_SPEED:
            // Mesmo passo do primeiro no da loja. Com a base em 3,8 um +1
            // inteiro seria um salto de 26% por carta, e a AGILIDADE empilha
            // ate cinco vezes.
            stats.speed += 0.4f;
            break;

        case UP_FIRE_RATE:
            stats.attackDelay = fmaxf(attackDelayFloor, stats.attackDelay * 0.85f);
            break;

        case UP_DASH_COOLDOWN:
            stats.dashCooldown = fmaxf(dashCooldownFloor, stats.dashCooldown - 0.6f);
            break;

        case UP_MAGNET:
            stats.magnetScale += 0.4f;
            break;

        case UP_HEAL:
            stats.healthPoints += 40;
            if (stats.healthPoints > stats.maxHealthPoints)
                stats.healthPoints = stats.maxHealthPoints;
            break;

        case UP_MULTISHOT:
            stats.projectileCount++;
            break;

        case UP_PIERCE:
            stats.projectilePierce++;
            break;

        case UP_DASH_DAMAGE:
            stats.dashDamage += 25;
            break;

        case UP_LIFESTEAL:
            stats.lifeSteal += 2;
            break;

        case UP_SMG:
            // Metade do intervalo = dobro da cadencia. O piso vale aqui
            // tambem, para o SMG nao furar o teto pratico de tiros por segundo.
            stats.attackDelay = fmaxf(attackDelayFloor, stats.attackDelay * 0.5f);
            stats.damageScale *= 0.5f;
            break;

        case UP_REGEN:
            stats.healthRegen += healthRegenPerStack;
            break;

        case UP_RANGE:
            stats.projectileRange *= projectileRangeGrowth;
            break;

        default:
            break;
    }

    run.upgradeTaken[id]++;
}

// ---------------------------------------------------------------------------
//  RESET
// ---------------------------------------------------------------------------
// Chamado pelo startGame: toda run comeca no nivel 1, sem xp e sem nenhuma
// melhoria. Os stats do player sao remontados la, porque parte deles vem da
// arvore de status (progressao permanente) e parte dos padroes de fabrica.
void RunProgress::reset() {
    orbs.clear();

    level = 1;
    xp = 0;
    pendingLevelUps = 0;

    effectPlaying = false;
    effectFrame = 0;
    effectTimer = 0.0f;

    elapsed = 0.0f;

    choices[0] = choices[1] = choices[2] = -1;
    selected = -1;

    for (int id = 0; id < UPGRADE_COUNT; id++)
        upgradeTaken[id] = 0;
}