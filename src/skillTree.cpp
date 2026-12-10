// Implementacao de skillTree.h - ver a documentacao dele.

#include "skillTree.h"
#include "gameState.h"
#include "uiState.h"
#include "uiLayout.h"
#include "uiWidgets.h"
#include "sprites.h"
#include "runProgression.h"
#include "skillTreeDescriptions.h"
#include "economy.h"
#include "tuning.h"

using namespace std;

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

static const int attackCosts[]     = { 10, 20, 30, 50, 80, 120 };
static const int defenseCosts[]    = { 10, 20, 30, 50, 80, 120 };
static const int movementCosts[]   = { 10, 20, 30, 50, 80, 120 };
static const int weaponsCosts[]    = { 10, 20, 30 };
static const int goldCosts[]       = { 5, 15, 25, 40, 65, 100 };   // sempre o mais barato
static const int vitalityCosts[]   = { 10, 20, 30, 50, 80, 120 };
static const int arcaneCosts[]     = { 10, 20, 30, 50, 80, 120 };
static const int experienceCosts[] = { 40, 70, 110, 160 };
static const int choiceCosts[]     = { 120, 260 };
static const int reviveCosts[]     = { 200 };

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

int skillBranchNodes(const SkillBranchInfo& branch) {
    const int declared = getSkillNodeCount(branch.id);
    return declared < branch.costCount ? declared : branch.costCount;
}

Vector2 skillNodePosition(const SkillBranchInfo& branch, int node) {
    const float radians = branch.angleDegrees * DEG2RAD;
    const float distance = branch.firstRadius + skillNodeSpacing * node;

    return Vector2{
        statusTreeCenter.x + cosf(radians) * distance,
        statusTreeCenter.y + sinf(radians) * distance
    };
}

Vector2 skillTreeToScreen(Vector2 point) {
    return Vector2{
        GAME.screen.Center.x + (point.x - statusTreeCenter.x) * skillTreeZoom + UI.skillTreePan.x,
        GAME.screen.Center.y + (point.y - statusTreeCenter.y) * skillTreeZoom + UI.skillTreePan.y
    };
}

void clampSkillTreePan() {
    float scaledWidth = uiTextures.skillTreeBackground.width * skillTreeZoom;
    float scaledHeight = uiTextures.skillTreeBackground.height * skillTreeZoom;
    float baseLeft = GAME.screen.Center.x - statusTreeCenter.x * skillTreeZoom;
    float baseTop = GAME.screen.Center.y - statusTreeCenter.y * skillTreeZoom;
    float minPanX = GAME.screen.Width - scaledWidth - baseLeft;
    float maxPanX = -baseLeft;
    float minPanY = GAME.screen.Height - scaledHeight - baseTop;
    float maxPanY = -baseTop;
    UI.skillTreePan.x = Clamp(UI.skillTreePan.x, minPanX, maxPanX);
    UI.skillTreePan.y = Clamp(UI.skillTreePan.y, minPanY, maxPanY);
}

// Quanto cada nivel da de ganho, para o tooltip dizer o numero em vez de uma
// descricao vaga. Montado a partir das constantes do runProgression.h, que e
// de onde o applySkillLevels tambem le - as duas pontas nao tem como divergir.
static const SkillValues skillValues = {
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

void drawSkillTree() {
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
    if (!(UI.skillTreeDragging && UI.skillTreeDidDrag)) {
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
}
