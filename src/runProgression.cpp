#include "runProgression.h"

#include "raymath.h"   // Clamp
#include <math.h>      // powf, fmaxf, roundf
#include <stdio.h>     // snprintf, para montar a linha de estado da carta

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
    { "FORCA",        "+4 de dano fisico (tiro)",           0 },
    { "VITALIDADE",   "+20 de vida maxima e atual",         0 },
    { "+ARMADURA",    "+3 de defesa",                       0 },
    { "AGILIDADE",    "+1 de velocidade de movimento",      5 },
    { "GATILHO LEVE", "dispara 15% mais rapido",            6 },
    { "+FOLEGO",      "-0.6s no cooldown do dash",          5 },
    { "COBICA",       "+40% no raio de coleta",             4 },
    { "CURATIVO",     "recupera 40 de vida",                0 },
    { "ESCOPETA",     "+1 projetil por disparo",            4, UP_SMG },
    { "PERFURANTE",   "a bala atravessa mais inimigos",     4 },
    { "INVESTIDA",    "o dash fere quem for atravessado",   3 },
    { "VAMPIRISMO",   "+2 de vida por inimigo morto",       5 },
    { "SMG",          "dispara 2x mais rapido",             1, UP_MULTISHOT },
    { "REGENERACAO",  "+0.5 de vida por segundo",           4 },
    { "+ALCANCE",     "o tiro vai 25% mais longe",          4 },
    { "ARCANO",       "+4 de dano magico (poderes)",        0 },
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
        -1,      // ouro: larga 1 a 2 em vez de 1 a 3
        6,       // inimigos no comeco da run
        25       // horda no fim da run: da para limpar a volta e respirar
    },
    {
        "NORMAL",
        "o jogo como foi pensado",
        "equilibrio padrao de vida, velocidade e ouro",
        1.00f,
        1.00f,
        1.00f,
        1.00f,
        0,
        10,
        45       // cerco de verdade, mas que um build montado segura
    },
    {
        "DIFICIL",
        "para quem ja conhece a run",
        "horda sem tregua, +40% de vida e inimigos mais rapidos",
        1.40f,
        1.15f,   // andar
        0.85f,   // animacao mais curta: o golpe sai antes
        1.30f,   // comecam a perseguir de fora da tela
        +1,      // ouro: larga 2 a 4
        18,
        // 150 e o que os TRES modos faziam antes: a populacao batia no teto
        // tecnico por volta dos 4 minutos e ficava la. Aqui isso deixa de ser
        // acidente e passa a ser a identidade do modo - fugir e parte do plano.
        150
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

float runGoldKeepRatio(int killsSinceBank, bool bossPending) {
    if (killsSinceBank < 0)
        killsSinceBank = 0;

    // Com chefe pela frente a rampa para em runGoldBossKeep: o resto se ganha
    // matando ele, nao contando cadaver de zumbi.
    const float ceiling = bossPending ? runGoldBossKeep : 1.0f;

    const float ratio = runGoldBaseKeep + runGoldKeepPerKill * (float)killsSinceBank;

    return ratio > ceiling ? ceiling : ratio;
}

int axeDamage(const PlayerRunStats& stats) {
    const int damage = stats.attackPower * axeDamagePerPhysical;
    return damage < 1 ? 1 : damage;
}

int dashHitDamage(const PlayerRunStats& stats) {
    // Sem a carta, o dash nao fere. Zero aqui e informacao, nao piso.
    if (stats.dashDamage <= 0)
        return 0;

    // Os valores de fabrica, para medir a partir deles sem repetir o 10 aqui:
    // mexer no attackPower inicial conserta esta conta junto.
    const PlayerRunStats base;

    const int damage = (int)((float)stats.dashDamage *
        (float)stats.attackPower / (float)base.attackPower);

    // Com a carta pega, a investida sempre fere pelo menos 1.
    return damage < 1 ? 1 : damage;
}

float postVictoryScale(float secondsSinceVictory) {
    if (secondsSinceVictory <= 0.0f || postVictoryStep <= 0.0f)
        return 1.0f;

    const float steps = secondsSinceVictory / postVictoryStep;
    const float scale = powf(postVictoryGrowth, steps);

    return scale > postVictoryMaxScale ? postVictoryMaxScale : scale;
}

float enemySpawnInterval(int enemiesKilled, float runSeconds) {
    const float progress = runProgressFraction(enemiesKilled, runSeconds);

    return enemySpawnIntervalStart +
           (enemySpawnIntervalMin - enemySpawnIntervalStart) * progress;
}

int enemyTargetPopulation(const DifficultySettings& rules,
                          int enemiesKilled, float runSeconds) {
    const float progress = runProgressFraction(enemiesKilled, runSeconds);

    const float target = (float)rules.initialEnemies +
        (float)(rules.peakEnemies - rules.initialEnemies) * progress;

    // Arredonda para baixo: no comeco da run o alvo e exatamente o
    // initialEnemies, entao a horda nasce JA no tamanho certo e a primeira leva
    // nao tem nada a acrescentar.
    int rounded = (int)target;

    // O teto tecnico ainda manda: uma dificuldade com peakEnemies acima dele
    // seria um alvo que o motor nao entrega, e o jogo passaria a run inteira
    // tentando preencher uma falta que nunca fecha.
    if (rounded > enemyPopulationCap)
        rounded = enemyPopulationCap;

    return rounded;
}

int enemyWaveSize(int missing) {
    if (missing <= 0)
        return 0;

    // Um quarto da falta, arredondado para CIMA: sem isso, uma falta de 1 a 3
    // inimigos daria leva zero e a horda ficaria eternamente alguns abaixo do
    // alvo.
    const int wave = (int)ceilf((float)missing * enemySpawnFillFraction);

    // Nunca mais que a falta: a leva preenche, nao estoura.
    return wave < missing ? wave : missing;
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

void rollUpgradeChoices(RunProgress& run, const PlayerRunStats& stats,
                        mt19937& gen, int cardCount) {
    if (cardCount < 1) cardCount = 1;
    if (cardCount > levelUpMaxCards) cardCount = levelUpMaxCards;

    run.choiceCount = cardCount;

    int pool[UPGRADE_COUNT];
    int poolSize = 0;

    for (int id = 0; id < UPGRADE_COUNT; id++) {
        if (isUpgradeAvailable(id, stats, run))
            pool[poolSize++] = id;
    }

    for (int slot = 0; slot < levelUpMaxCards; slot++) {
        // Alem das cartas pedidas, o resto fica vazio.
        if (slot >= cardCount) {
            run.choices[slot] = -1;
            continue;
        }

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

bool upgradeStatusLine(int id, const PlayerRunStats& stats,
                       const RunProgress& run, char* out, int outSize) {
    if (!out || outSize <= 0)
        return false;

    out[0] = '\0';

    if (id < 0 || id >= UPGRADE_COUNT)
        return false;

    const int taken = run.upgradeTaken[id];

    // Os valores de fabrica, para medir o quanto ja se andou a partir deles.
    // Tirados de um struct novo em vez de numeros repetidos aqui: mexer no
    // padrao conserta esta conta junto.
    const PlayerRunStats base;

    // A vida maxima e a unica que aparece desde a PRIMEIRA vez que a carta sai:
    // ali o numero nao e "o que ja rendeu", e o patamar em que o player esta, e
    // ele serve para decidir mesmo antes de pegar a primeira.
    if (id == UP_MAX_HEALTH) {
        snprintf(out, outSize, "vida maxima: %d", stats.maxHealthPoints);
        return true;
    }

    // Daqui para baixo, carta nunca pega nao tem o que mostrar.
    if (taken <= 0)
        return false;

    switch (id) {
        case UP_DAMAGE:
            snprintf(out, outSize, "+%d de dano fisico", stats.attackPower - base.attackPower);
            break;

        case UP_MAGIC:
            snprintf(out, outSize, "+%d de dano magico", stats.magicPower - base.magicPower);
            break;

        case UP_DEFENSE:
            // A defesa nasce em zero, entao o valor atual JA e o adicional.
            snprintf(out, outSize, "defesa atual: %d", stats.defense);
            break;

        case UP_SPEED:
            snprintf(out, outSize, "+%.1f de velocidade", stats.speed - base.speed);
            break;

        case UP_FIRE_RATE: {
            // Cada carta corta 15% do intervalo, e os cortes se compoem: duas
            // nao dao 30%, dao 27,75%. A conta sai do numero de cartas, e nao
            // do attackDelay atual, porque o SMG tambem mexe nele - misturar os
            // dois faria a carta levar credito pelo corte do outro.
            const float remaining = powf(0.85f, (float)taken);
            snprintf(out, outSize, "ja dispara %d%% mais rapido",
                     (int)roundf((1.0f - remaining) * 100.0f));
            break;
        }

        case UP_DASH_COOLDOWN:
            snprintf(out, outSize, "-%.1fs no cooldown do dash",
                     base.dashCooldown - stats.dashCooldown);
            break;

        case UP_MAGNET:
            snprintf(out, outSize, "+%d%% de raio de coleta",
                     (int)roundf((stats.magnetScale - base.magnetScale) * 100.0f));
            break;

        case UP_DASH_DAMAGE:
            // A unica que olha para FRENTE: quanto a PROXIMA carta acrescenta
            // em cima do que o dash ja da. Como esta linha so aparece depois da
            // primeira, o dano atual nunca e zero e a divisao e sempre valida.
            if (stats.dashDamage > 0)
                snprintf(out, outSize, "pegar de novo: +%d%% de dano",
                         (int)roundf(25.0f / (float)stats.dashDamage * 100.0f));
            else
                snprintf(out, outSize, "o dash passa a ferir");
            break;

        case UP_PIERCE:
            // Com os ganhos escalonados, "ja pego 2x" nao diz mais nada: o que
            // importa e quantos inimigos a bala atravessa agora.
            snprintf(out, outSize, "a bala atravessa %d", stats.projectilePierce);
            break;

        case UP_LIFESTEAL:
            // No codigo a cura e por inimigo MORTO, e nao por acerto: assim o
            // perfurante nao multiplicaria a cura num tiro so.
            snprintf(out, outSize, "+%d de vida por morte", stats.lifeSteal);
            break;

        case UP_REGEN:
            snprintf(out, outSize, "+%.1f de vida por segundo", stats.healthRegen);
            break;

        case UP_RANGE:
            snprintf(out, outSize, "+%d%% de alcance",
                     (int)roundf((stats.projectileRange / base.projectileRange - 1.0f)
                                 * 100.0f));
            break;

        default:
            // Melhoria sem numero que valha a pena (CURATIVO, ESCOPETA,
            // PERFURANTE, SMG): volta a contagem de sempre.
            snprintf(out, outSize, "ja pego %dx", taken);
            break;
    }

    return out[0] != '\0';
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

        case UP_PIERCE: {
            // O ganho depende de QUANTAS ja foram pegas: a tabela e lida pelo
            // numero de cartas anteriores. O run.upgradeTaken[] so e somado no
            // fim desta funcao, entao aqui ele ainda vale a contagem de antes.
            const int previous = run.upgradeTaken[UP_PIERCE];

            stats.projectilePierce +=
                (previous < pierceCardCount) ? pierceGainPerCard[previous]
                                             : pierceGainPerCard[pierceCardCount - 1];
            break;
        }

        case UP_DASH_DAMAGE:
            stats.dashDamage += 25;
            break;

        case UP_LIFESTEAL:
            stats.lifeSteal += 2;
            break;

        case UP_SMG:
            // Metade do intervalo = dobro da cadencia. O piso vale aqui
            // tambem, para o SMG nao furar o teto pratico de tiros por segundo.
            //
            // Sem penalidade de dano, igual a ESCOPETA: as duas sao a mesma
            // aposta (dobrar o dano por segundo) por caminhos diferentes, e a
            // exclusao mutua entre elas ja e o preco. Com a penalidade, o SMG
            // era a mesma escolha com um imposto - ninguem pegava.
            stats.attackDelay = fmaxf(attackDelayFloor, stats.attackDelay * 0.5f);
            break;

        case UP_REGEN:
            stats.healthRegen += healthRegenPerStack;
            break;

        case UP_RANGE:
            stats.projectileRange *= projectileRangeGrowth;
            break;

        case UP_MAGIC:
            // Irma da FORCA, do outro lado da moeda: uma alimenta o tiro, a
            // outra os poderes. Sem teto, pelo mesmo motivo que a FORCA nao
            // tem - e a carta que mantem a build viva a run inteira.
            stats.magicPower += 4;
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
    healthOrbs.clear();

    // Sorteado no main (que tem o gerador): aqui so marca que ainda nao foi
    // definido, para a run nova nao herdar o relogio da anterior.
    healthOrbTimer = 0.0f;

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