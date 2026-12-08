// O machado e a investida passaram a escalar com o ataque fisico. Este teste
// guarda as duas coisas que isso nao pode quebrar:
//
//   1. no attackPower de fabrica os numeros tem que ser EXATAMENTE os de
//      antes (30 no machado, 25/50/75 na investida), senao a mudanca nao e
//      "o stat passou a valer" e sim um buff silencioso;
//   2. o dano tem que acompanhar a vida do inimigo, que multiplica por 3 ao
//      longo da run - o problema que originou tudo isto.
//
// Cobre tambem o powerHitDamage, que o quadro de status usa para mostrar o
// dano de cada poder: ele TEM que dar o mesmo numero que o powerDamage do
// main, senao o quadro mente.
#include "runProgression.h"
#include "powers.h"
#include <cstdio>
#include <cmath>

int fails = 0;
static void check(bool ok, const char* m) {
    printf("  %-62s %s\n", m, ok ? "ok" : "FALHOU");
    if (!ok) fails++;
}

// Copia do powerDamage() do main.cpp, para comparar as duas contas.
static int powerDamageDoMain(int magicPower, float scale) {
    const int d = (int)(magicPower * scale);
    return d < 1 ? 1 : d;
}

int main() {
    PlayerRunStats base;

    printf("-- machado: antes era 30 fixo para sempre --\n");
    printf("  %-16s %s\n", "ataque fisico", "dano da machadada");
    for (int ap : { 10, 20, 40, 60, 80 }) {
        PlayerRunStats s; s.attackPower = ap;
        printf("  %-16d %d\n", ap, axeDamage(s));
    }
    check(axeDamage(base) == 30, "no ataque fisico de fabrica da os 30 de sempre");
    {
        PlayerRunStats s; s.attackPower = base.attackPower * 2;
        check(axeDamage(s) == 60, "dobrar o ataque fisico dobra a machadada");
    }
    {
        bool sobe = true; int prev = -1;
        for (int ap = 1; ap <= 300; ap++) {
            PlayerRunStats s; s.attackPower = ap;
            const int d = axeDamage(s);
            if (d < prev) sobe = false;
            if (d < 1) { check(false, "machadada sem dano"); break; }
            prev = d;
        }
        check(sobe, "nunca desce quando o ataque fisico sobe");
    }

    printf("\n-- investida: antes era 25/50/75 fixo --\n");
    printf("  %-8s %-14s %s\n", "cartas", "no fisico 10", "no fisico 40");
    for (int cartas = 0; cartas <= 3; cartas++) {
        PlayerRunStats a; a.dashDamage = cartas * 25;
        PlayerRunStats b; b.dashDamage = cartas * 25; b.attackPower = 40;
        printf("  %-8d %-14d %d\n", cartas, dashHitDamage(a), dashHitDamage(b));
    }
    for (int cartas = 1; cartas <= 3; cartas++) {
        PlayerRunStats s; s.dashDamage = cartas * 25;
        char m[90];
        snprintf(m, 90, "%d carta(s) no fisico de fabrica: os %d de sempre",
                 cartas, cartas * 25);
        check(dashHitDamage(s) == cartas * 25, m);
    }
    check(dashHitDamage(base) == 0,
          "sem a carta INVESTIDA o dash nao fere (0, e nao o piso de 1)");
    {
        PlayerRunStats s; s.dashDamage = 25; s.attackPower = 1;
        check(dashHitDamage(s) >= 1,
              "com a carta pega, a investida sempre fere pelo menos 1");
    }

    printf("\n-- acompanha a vida do inimigo? (o problema de origem) --\n");
    // Zumbi: 35 de vida base, ate enemyScaleMax (3x) na run, x1.4 no dificil.
    {
        const float vidaZumbiFim = 35.0f * enemyScaleMax *
            DIFFICULTIES[DIFFICULTY_HARD].enemyHealthScale;

        PlayerRunStats inicio;
        PlayerRunStats fim; fim.attackPower = 40;   // arvore cheia

        const float golpesInicio = 35.0f / axeDamage(inicio);
        const float golpesFimAntes = vidaZumbiFim / 30.0f;          // regra velha
        const float golpesFimAgora = vidaZumbiFim / axeDamage(fim);

        printf("  zumbi no comeco (35 de vida):        %.1f machadadas\n", golpesInicio);
        printf("  zumbi no fim, dificil (%.0f de vida):\n", vidaZumbiFim);
        printf("    com o machado fixo de antes:       %.1f machadadas\n", golpesFimAntes);
        printf("    com o machado escalando:           %.1f machadadas\n", golpesFimAgora);

        check(golpesFimAntes > golpesInicio * 3.0f,
              "o machado fixo ficava 3x pior ate o fim da run");
        check(golpesFimAgora <= golpesInicio * 1.5f,
              "escalando, ele continua servindo no fim da run");
    }

    printf("\n-- powerHitDamage bate com o powerDamage do main? --\n");
    {
        bool bate = true;

        for (int magia = 1; magia <= 200; magia += 7) {
            for (int lvl = 1; lvl <= powerMaxLevel; lvl++) {
                const float escalas[POWER_COUNT] = {
                    orbitDamageScale[lvl - 1], auraDamageScale[lvl - 1],
                    lightningDamageScale[lvl - 1], shrapnelDamageScale[lvl - 1],
                    dragonDamageScale[lvl - 1], whipDamageScale[lvl - 1]
                };

                for (int id = 0; id < POWER_COUNT; id++)
                    if (powerHitDamage(id, lvl, magia) !=
                        powerDamageDoMain(magia, escalas[id]))
                        bate = false;
            }
        }

        check(bate, "as duas contas dao o mesmo numero em toda combinacao");
        check(powerHitDamage(POWER_SHRAPNEL, 0, 100) == 0, "poder nao pego devolve 0");
        check(powerHitDamage(-1, 1, 100) == 0, "id invalido devolve 0");
        check(powerHitDamage(POWER_WHIP, powerMaxLevel + 1, 100) == 0,
              "nivel acima do maximo devolve 0 em vez de ler fora da tabela");

        printf("  com ataque magico 35:\n");
        for (int id = 0; id < POWER_COUNT; id++)
            printf("    %-12s nivel 1: %-4d nivel %d: %d\n", POWERS[id].name,
                   powerHitDamage(id, 1, 35), powerMaxLevel,
                   powerHitDamage(id, powerMaxLevel, 35));
    }

    printf("\n%s\n", fails ? "=== FALHAS ===" : "=== TUDO OK ===");
    return fails;
}
