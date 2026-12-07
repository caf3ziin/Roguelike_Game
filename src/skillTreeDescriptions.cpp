#include "skillTreeDescriptions.h"
#include "raylib.h"   // TextFormat

// -----------------------------------------------------------------------------
// Tabelas de texto. Para editar uma descricao, mexa so aqui.
// Lembrete: nada de acento (fonte padrao da raylib = so ASCII).
// O %d das descricoes e preenchido com as constantes de balanceamento do main.
//
// As tabelas tem SKILL_MAX_NODES linhas, mas cada ramo so usa as primeiras
// getSkillNodeCount(ramo) - as linhas sobrando ficam como nullptr e nunca sao
// lidas, porque toda leitura passa pela checagem de tamanho.
// -----------------------------------------------------------------------------

// Quantos nos cada ramo tem. A ordem bate com o enum SkillBranch.
static const int branchNodeCount[SKILL_BRANCH_COUNT] = {
    6,   // ataque
    6,   // defesa
    6,   // movimento
    3,   // armas (ainda placeholder, nao compravel)
    6,   // ouro
    6,   // vitalidade
    6,   // arcano
    4,   // experiencia
    2,   // escolha
    1    // segunda chance
};

int getSkillNodeCount(SkillBranch branch) {
    if (branch < 0 || branch >= SKILL_BRANCH_COUNT)
        return 0;

    return branchNodeCount[branch];
}

static const char* attackNames[SKILL_MAX_NODES] = {
    "ATAQUE I", "ATAQUE II", "ATAQUE III", "ATAQUE IV", "ATAQUE V", "ATAQUE VI"
};

static const char* defenseNames[SKILL_MAX_NODES] = {
    "DEFESA I", "DEFESA II", "DEFESA III", "DEFESA IV", "DEFESA V", "DEFESA VI"
};

static const char* movementNames[SKILL_MAX_NODES] = {
    "VELOCIDADE I", "VELOCIDADE II", "VELOCIDADE III",
    "VELOCIDADE IV", "VELOCIDADE V", "VELOCIDADE VI"
};

static const char* weaponsNames[SKILL_MAX_NODES] = {
    "ARMA I", "ARMA II", "ARMA III", nullptr, nullptr, nullptr
};

static const char* goldNames[SKILL_MAX_NODES] = {
    "SORTE", "GANANCIA", "FORTUNA", "COBICA", "USURA", "TESOURO"
};

static const char* vitalityNames[SKILL_MAX_NODES] = {
    "VIGOR I", "VIGOR II", "VIGOR III", "VIGOR IV", "VIGOR V", "VIGOR VI"
};

static const char* arcaneNames[SKILL_MAX_NODES] = {
    "ARCANO I", "ARCANO II", "ARCANO III", "ARCANO IV", "ARCANO V", "ARCANO VI"
};

static const char* experienceNames[SKILL_MAX_NODES] = {
    "APRENDIZ", "VETERANO", "MESTRE", "LENDA", nullptr, nullptr
};

static const char* choiceNames[SKILL_MAX_NODES] = {
    "VISAO", "CLARIVIDENCIA", nullptr, nullptr, nullptr, nullptr
};

static const char* reviveNames[SKILL_MAX_NODES] = {
    "SEGUNDA CHANCE", nullptr, nullptr, nullptr, nullptr, nullptr
};

// -----------------------------------------------------------------------------

const char* getSkillName(SkillBranch branch, int level) {
    if (level < 0 || level >= getSkillNodeCount(branch))
        return "???";

    switch (branch) {
        case SKILL_ATTACK:     return attackNames[level];
        case SKILL_DEFENSE:    return defenseNames[level];
        case SKILL_MOVEMENT:   return movementNames[level];
        case SKILL_WEAPONS:    return weaponsNames[level];
        case SKILL_GOLD:       return goldNames[level];
        case SKILL_VITALITY:   return vitalityNames[level];
        case SKILL_ARCANE:     return arcaneNames[level];
        case SKILL_EXPERIENCE: return experienceNames[level];
        case SKILL_CHOICE:     return choiceNames[level];
        case SKILL_REVIVE:     return reviveNames[level];
        case SKILL_BRANCH_COUNT: break;
    }

    // Sem default no switch de proposito: assim o -Wswitch avisa se um ramo
    // novo entrar no enum e esquecerem de tratar aqui.
    return "???";
}

const char* getSkillDescription(SkillBranch branch, int level, const SkillValues& values) {
    if (level < 0 || level >= getSkillNodeCount(branch))
        return "Descricao indisponivel";

    switch (branch) {
        case SKILL_ATTACK:
            return TextFormat("+%d de dano fisico (tiro e machado)", values.attackPerLevel);

        case SKILL_DEFENSE:
            return TextFormat("-%d%% do dano que voce recebe", values.defensePerLevel);

        case SKILL_MOVEMENT:
            return TextFormat("+%.1f de velocidade de movimento", values.speedPerLevel);

        case SKILL_WEAPONS:
            return "Novas armas ainda nao foram implementadas";

        case SKILL_GOLD:
            // Os nos se alternam: chance, quantidade, e de tres em tres um que
            // melhora as duas coisas de uma vez.
            if (level % 3 == 0)
                return TextFormat("+%d%% de chance do inimigo largar ouro",
                    values.goldChancePerLevel);
            if (level % 3 == 1)
                return TextFormat("+%d de ouro em cada drop", values.goldAmountPerLevel);

            return TextFormat("+%d%% de chance e +%d de ouro em cada drop",
                values.goldChancePerLevel, values.goldAmountPerLevel);

        case SKILL_VITALITY:
            return TextFormat("+%d de vida maxima", values.healthPerLevel);

        case SKILL_ARCANE:
            return TextFormat("+%d de dano magico (poderes)", values.magicPerLevel);

        case SKILL_EXPERIENCE:
            return TextFormat("+%d%% de experiencia ganha", values.xpPercentPerLevel);

        case SKILL_CHOICE:
            // Nao te deixa mais forte: te deixa menos refem do sorteio.
            if (level == 0)
                return "uma 4a carta em cada tela de melhoria";

            return "uma 5a carta em cada tela de melhoria";

        case SKILL_REVIVE:
            return TextFormat("ao morrer, levanta uma vez com %d%% da vida",
                values.revivePercent);

        case SKILL_BRANCH_COUNT:
            break;
    }

    return "Descricao indisponivel";
}
