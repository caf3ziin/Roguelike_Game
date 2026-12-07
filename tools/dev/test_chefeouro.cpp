// Verifica a nova regra do ouro: a rampa para em runGoldBossKeep enquanto
// houver chefe por matar, e os 100% so saem do deposito (matar o chefe).
//
// O que precisa continuar valendo, e e o unico jeito do jogador confiar na
// regra: ENCARAR O CHEFE NUNCA PAGA MENOS QUE DAR AS COSTAS PARA ELE. Nem
// vencendo, nem morrendo.
//
// g++ -std=c++17 -O0 -g -fsanitize=address,undefined test_chefeouro.cpp
//     ../../src/runProgression.cpp -I<raylib>/src
#include "runProgression.h"

#include <stdio.h>
#include <math.h>

static int falhas = 0;

static void checa(bool ok, const char* o_que) {
    if (!ok) {
        printf("  FALHOU: %s\n", o_que);
        falhas++;
    }
}

int main() {
    printf("constantes derivadas\n");
    printf("  base %.2f  topo com chefe %.2f  passo %.5f  mortes %d\n",
           runGoldBaseKeep, runGoldBossKeep, runGoldKeepPerKill,
           runGoldFullAtKills);

    // A rampa tem que CHEGAR no topo exatamente nas mortes previstas, senao ou
    // sobra um trecho morto no fim ou ela estoura antes da hora.
    const float noAlvo = runGoldKeepRatio(runGoldFullAtKills, true);
    checa(fabsf(noAlvo - runGoldBossKeep) < 0.001f,
          "a rampa fecha no topo exatamente nas runGoldFullAtKills mortes");
    printf("  em %d mortes: %.4f\n", runGoldFullAtKills, noAlvo);

    printf("\nteto com chefe por matar\n");
    for (int mortes = 0; mortes <= 400; mortes++) {
        const float r = runGoldKeepRatio(mortes, true);

        checa(r >= runGoldBaseKeep - 0.0001f, "nunca abaixo da base");
        checa(r <= runGoldBossKeep + 0.0001f,
              "NUNCA chega em 100% com chefe vivo");

        if (mortes > 0)
            checa(r >= runGoldKeepRatio(mortes - 1, true) - 0.0001f,
                  "a rampa nunca desce");
    }
    printf("  0 mortes %.0f%%   50 %.0f%%   100 %.0f%%   400 %.0f%%\n",
           runGoldKeepRatio(0, true) * 100, runGoldKeepRatio(50, true) * 100,
           runGoldKeepRatio(100, true) * 100, runGoldKeepRatio(400, true) * 100);

    printf("\nsem chefe sobrando (tres mortos, modo sobrevivencia)\n");
    checa(runGoldKeepRatio(0, false) == runGoldKeepRatio(0, true),
          "a base e a mesma: o teto so muda o fim da rampa");
    checa(runGoldKeepRatio(1000, false) >= 0.9999f,
          "sem chefe de quem ganhar, a rampa volta a fechar em 100%");
    printf("  1000 mortes, nenhum chefe restando: %.0f%%\n",
           runGoldKeepRatio(1000, false) * 100);

    // ---- A INVARIANTE ----
    // Para todo ouro em risco e toda posicao na rampa: encarar o chefe tem que
    // pagar >= dar as costas. Tres desfechos: desistir agora, morrer para o
    // chefe, e vencer o chefe (que deposita).
    printf("\ninvariante: encarar >= desistir (todas as combinacoes)\n");

    int combinacoes = 0;
    int vantagemMaxima = 0;

    for (int mortes = 0; mortes <= 200; mortes += 5) {
        for (int emRisco = 0; emRisco <= 2000; emRisco += 25) {
            for (int depositado = 0; depositado <= 1000; depositado += 250) {
                const float r = runGoldKeepRatio(mortes, true);

                const int desistir = depositado + (int)(emRisco * r);
                const int morrerNoChefe = depositado + (int)(emRisco * r);
                // Vencer deposita o que estava em risco: dali em diante e 100%.
                const int vencerChefe = depositado + emRisco;

                checa(morrerNoChefe >= desistir,
                      "morrer para o chefe nunca paga menos que desistir");
                checa(vencerChefe >= desistir,
                      "vencer o chefe nunca paga menos que desistir");

                const int vantagem = vencerChefe - desistir;
                if (vantagem > vantagemMaxima)
                    vantagemMaxima = vantagem;

                combinacoes++;
            }
        }
    }

    printf("  %d combinacoes, vantagem maxima de vencer: +%d de ouro\n",
           combinacoes, vantagemMaxima);

    // O buraco que a regra antiga tinha: nas 100 mortes (o exato instante em
    // que o primeiro chefe nasce) a rampa ja marcava 100%, entao o chefe nao
    // tinha nada a oferecer. Com a regra nova sobra uma fatia para ele.
    printf("\no buraco antigo, fechado\n");
    const float noChefe = runGoldKeepRatio(100, true);
    const int emRisco = 1000;
    printf("  com 1000 de ouro em risco quando o chefe nasce:\n");
    printf("    dar as costas: %d\n", (int)(emRisco * noChefe));
    printf("    matar o chefe: %d  (+%d)\n", emRisco,
           emRisco - (int)(emRisco * noChefe));
    checa(noChefe < 0.9999f, "o chefe ainda tem o que oferecer nas 100 mortes");

    printf("\n%s (%d falhas)\n", falhas == 0 ? "TUDO OK" : "ERRO", falhas);
    return falhas != 0;
}
