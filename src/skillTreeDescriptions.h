#pragma once

// -----------------------------------------------------------------------------
// Textos da arvore de status.
//
// Fica separado do main.cpp porque e conteudo, nao logica: cresce a cada ramo
// novo e e editado sozinho, sem precisar rolar mil linhas de jogo.
//
// Nao use acento aqui dentro: a fonte padrao da raylib so desenha ASCII, e por
// isso o resto do jogo tambem escreve "CONFIGURACOES", "ARVORE DE STATUS", etc.
// -----------------------------------------------------------------------------

// Cada ramo da arvore. SKILL_BRANCH_COUNT fecha a lista e e usado para
// dimensionar tabelas - ramo novo entra ANTES dele.
enum SkillBranch {
    SKILL_ATTACK,
    SKILL_DEFENSE,
    SKILL_MOVEMENT,
    SKILL_WEAPONS,
    SKILL_GOLD,
    SKILL_VITALITY,
    SKILL_ARCANE,
    SKILL_EXPERIENCE,
    SKILL_CHOICE,
    SKILL_REVIVE,
    SKILL_BRANCH_COUNT
};

// O ramo mais longo. Serve de tamanho para as tabelas de texto; ramos menores
// simplesmente deixam o resto da linha sem uso.
const int SKILL_MAX_NODES = 6;

// Quantos nos este ramo tem de verdade. Os ramos deixaram de ter todos o mesmo
// tamanho: nao faz sentido "reviver seis vezes", nem parar o ataque em tres.
int getSkillNodeCount(SkillBranch branch);

// Valores de balanceamento que aparecem escritos dentro das descricoes.
// O main preenche isso com as constantes de verdade do jogo, entao o texto
// nunca fica mentindo quando o balanceamento mudar.
struct SkillValues {
    int attackPerLevel = 0;      // dano fisico a mais por nivel
    int magicPerLevel = 0;       // dano magico a mais por nivel
    int defensePerLevel = 0;     // pontos percentuais de reducao de dano por nivel
    float speedPerLevel = 0.0f;  // velocidade a mais NESTE nivel (varia por no)
    int goldChancePerLevel = 0;  // pontos percentuais de chance de drop por nivel
    int goldAmountPerLevel = 0;  // ouro a mais em cada drop por nivel
    int healthPerLevel = 0;      // vida maxima a mais por nivel
    int xpPercentPerLevel = 0;   // por cento de xp a mais por nivel
    int revivePercent = 0;       // com quanta vida o revive levanta o player
};

// Nome curto do no, usado como titulo do tooltip.
const char* getSkillName(SkillBranch branch, int level);

// Frase explicando o efeito, ja com os numeros preenchidos.
//
// ATENCAO: o retorno sai do TextFormat da raylib, que trabalha com um punhado
// de buffers rotativos internos. Desenhe o texto logo em seguida; nao guarde o
// ponteiro para usar varios frames depois.
const char* getSkillDescription(SkillBranch branch, int level, const SkillValues& values);
