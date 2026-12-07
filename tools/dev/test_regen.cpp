#include "runProgression.h"
#include <cstdio>
#include <cmath>

// Reproduz exatamente o bloco do main.cpp, para medir a cura real por segundo.
static void regenFrame(PlayerRunStats& p, float dt) {
    if (p.healthRegen > 0.0f && p.healthPoints > 0 &&
        p.healthPoints < p.maxHealthPoints) {
        p.regenCarry += p.healthRegen * dt;
        const int healed = (int)p.regenCarry;
        if (healed > 0) {
            p.regenCarry -= (float)healed;
            p.healthPoints += healed;
            if (p.healthPoints > p.maxHealthPoints) p.healthPoints = p.maxHealthPoints;
        }
    }
}

int main() {
    int fails = 0;
    const float dt = 1.0f/60.0f;

    printf("-- cura por segundo, por numero de cartas --\n");
    for (int stacks = 1; stacks <= 4; stacks++) {
        PlayerRunStats p; RunProgress run;
        for (int i = 0; i < stacks; i++) applyUpgrade(UP_REGEN, p, run);
        p.maxHealthPoints = 100000; p.healthPoints = 1;   // teto alto: mede a taxa pura
        for (int f = 0; f < 60*60; f++) regenFrame(p, dt);  // 60 s
        float perSec = (p.healthPoints - 1) / 60.0f;
        float esperado = stacks * healthRegenPerStack;
        printf("  %d carta(s): healthRegen=%.2f -> %.3f vida/s (esperado %.2f) %s\n",
            stacks, p.healthRegen, perSec, esperado,
            fabsf(perSec - esperado) < 0.02f ? "ok" : "FALHOU");
        if (fabsf(perSec - esperado) >= 0.02f) fails++;
        if (run.upgradeTaken[UP_REGEN] != stacks) { printf("  FALHOU: contagem\n"); fails++; }
    }

    printf("\n-- teto de cartas respeitado no sorteio --\n");
    {
        PlayerRunStats p; RunProgress run;
        int taken = 0;
        for (int i = 0; i < 20; i++) {
            if (!isUpgradeAvailable(UP_REGEN, p, run)) break;
            applyUpgrade(UP_REGEN, p, run); taken++;
        }
        printf("  pegou %d vezes (teto da tabela: %d) %s\n",
            taken, UPGRADES[UP_REGEN].maxTimes,
            taken == UPGRADES[UP_REGEN].maxTimes ? "ok" : "FALHOU");
        if (taken != UPGRADES[UP_REGEN].maxTimes) fails++;
        printf("  cura total no talo: %.1f vida/s\n", p.healthRegen);
    }

    printf("\n-- nunca passa da vida maxima --\n");
    {
        PlayerRunStats p; RunProgress run;
        applyUpgrade(UP_REGEN, p, run); applyUpgrade(UP_REGEN, p, run);
        p.healthPoints = 95;
        for (int f = 0; f < 60*60; f++) regenFrame(p, dt);
        printf("  vida=%d / max=%d %s\n", p.healthPoints, p.maxHealthPoints,
            p.healthPoints == p.maxHealthPoints ? "ok" : "FALHOU");
        if (p.healthPoints != p.maxHealthPoints) fails++;
    }

    printf("\n-- nao ressuscita quem morreu --\n");
    {
        PlayerRunStats p; RunProgress run;
        for (int i = 0; i < 4; i++) applyUpgrade(UP_REGEN, p, run);
        p.healthPoints = 0;
        for (int f = 0; f < 60*30; f++) regenFrame(p, dt);
        printf("  vida=%d %s\n", p.healthPoints, p.healthPoints == 0 ? "ok" : "FALHOU");
        if (p.healthPoints != 0) fails++;
        p.healthPoints = -17;
        for (int f = 0; f < 60*30; f++) regenFrame(p, dt);
        printf("  vida negativa=%d %s\n", p.healthPoints, p.healthPoints == -17 ? "ok" : "FALHOU");
        if (p.healthPoints != -17) fails++;
    }

    printf("\n-- nao vaza para a run seguinte (defaults do struct) --\n");
    {
        const PlayerRunStats defaults;
        printf("  healthRegen padrao=%.2f  regenCarry padrao=%.2f %s\n",
            defaults.healthRegen, defaults.regenCarry,
            (defaults.healthRegen == 0.0f && defaults.regenCarry == 0.0f) ? "ok" : "FALHOU");
        if (defaults.healthRegen != 0.0f || defaults.regenCarry != 0.0f) fails++;
    }

    printf("\n-- a tabela UPGRADES bate com o enum --\n");
    printf("  UPGRADE_COUNT=%d, ultima linha='%s' (%s)\n", UPGRADE_COUNT,
        UPGRADES[UPGRADE_COUNT-1].name, UPGRADES[UP_REGEN].name);
    if (UPGRADES[UP_REGEN].name[0] != 'R') { printf("  FALHOU: UP_REGEN aponta para outra linha\n"); fails++; }
    for (int i = 0; i < UPGRADE_COUNT; i++)
        if (!UPGRADES[i].name || !UPGRADES[i].description) { printf("  FALHOU: linha %d vazia\n", i); fails++; }

    printf("\n%s\n", fails ? "=== FALHAS ===" : "=== TUDO OK ===");
    return fails;
}
