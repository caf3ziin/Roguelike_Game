#include "runProgression.h"
#include <cstdio>
#include <random>
#include <cmath>

int main() {
    std::mt19937 gen(12345);
    std::uniform_real_distribution<float> r(0.0f, 1.0f);
    const int N = 200000;
    int fails = 0;

    printf("%-8s | %-9s %-9s %-9s | lobo<50?\n", "mortes", "zumbi", "lobo", "esqueleto");
    printf("---------|-------------------------------|---------\n");

    for (int kills : { 0, 10, 25, 49, 50, 51, 100, 150, 250, 400, 1000 }) {
        int c[6] = {0};
        for (int i = 0; i < N; i++) c[(int)rollNormalEnemy(kills, r(gen))]++;

        double z = 100.0*c[ZOMBIE]/N, w = 100.0*c[WOLF]/N, s = 100.0*c[SKELETON]/N;
        printf("%-8d | %7.2f%% %7.2f%% %7.2f%%   | %s\n", kills, z, w, s,
               (kills < wolfUnlockKills) ? (c[WOLF]==0 ? "ok" : "FALHOU") : "-");

        if (kills < wolfUnlockKills && c[WOLF] != 0) { fails++; }
        // nunca pode sair chefe do sorteio de inimigo normal
        if (c[MINOTAUR_1] || c[MINOTAUR_2] || c[MINOTAUR_3]) { printf("  FALHOU: chefe no sorteio normal\n"); fails++; }
        // zumbi nunca pode desaparecer por completo
        if (c[ZOMBIE] == 0) { printf("  FALHOU: zumbi sumiu\n"); fails++; }
        // esqueleto tem de existir desde o primeiro spawn
        if (c[SKELETON] == 0) { printf("  FALHOU: esqueleto ausente\n"); fails++; }
    }

    printf("\n-- a fatia do esqueleto so cresce? --\n");
    float prev = -1.0f;
    for (int k = 0; k <= 400; k += 10) {
        float v = skeletonSpawnChance(k);
        if (v < prev - 1e-6f) { printf("  FALHOU: caiu em %d (%f < %f)\n", k, v, prev); fails++; }
        prev = v;
    }
    printf("  inicio=%.3f  em 125=%.3f  em 250=%.3f  em 1000=%.3f (teto %.2f)\n",
        skeletonSpawnChance(0), skeletonSpawnChance(125), skeletonSpawnChance(250),
        skeletonSpawnChance(1000), skeletonChanceMax);
    if (fabsf(skeletonSpawnChance(0) - skeletonChanceStart) > 1e-6f) { printf("  FALHOU: inicio errado\n"); fails++; }
    if (fabsf(skeletonSpawnChance(99999) - skeletonChanceMax) > 1e-6f) { printf("  FALHOU: teto furado\n"); fails++; }

    printf("\n-- lobo + esqueleto nunca passa de 100%% --\n");
    for (int k = 0; k <= 2000; k += 5) {
        float t = wolfSpawnChance(k) + skeletonSpawnChance(k);
        if (t >= 1.0f) { printf("  FALHOU em %d: soma %.3f\n", k, t); fails++; break; }
    }
    printf("  soma maxima = %.3f (sobra %.1f%% de zumbi)\n",
        wolfSpawnChance(99999) + skeletonSpawnChance(99999),
        100.0f * (1.0f - wolfSpawnChance(99999) - skeletonSpawnChance(99999)));

    printf("\n%s\n", fails ? "=== FALHAS ===" : "=== TUDO OK ===");
    return fails;
}
