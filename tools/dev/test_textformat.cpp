// Reproduz o bug do quadro de status: TextFormat() do raylib tem 4 buffers
// estaticos rotativos, e o quadro guardava 14 resultados num array antes de
// desenhar o primeiro. Quando o desenho acontece, 10 dos 14 ponteiros apontam
// para buffer que ja foi reescrito por uma chamada posterior.
//
// A funcao abaixo e copia fiel do rtext.c do raylib (4 buffers, indice
// rotativo, memset antes de usar).
//
// g++ -std=c++17 -O0 -g -fsanitize=address,undefined test_textformat.cpp
#include <stdio.h>
#include <string.h>
#include <stdarg.h>

#define MAX_TEXTFORMAT_BUFFERS 4
#define MAX_TEXT_BUFFER_LENGTH 1024

static const char* TextFormat(const char* text, ...) {
    static char buffers[MAX_TEXTFORMAT_BUFFERS][MAX_TEXT_BUFFER_LENGTH] = { { 0 } };
    static int index = 0;

    char* currentBuffer = buffers[index];
    memset(currentBuffer, 0, MAX_TEXT_BUFFER_LENGTH);

    if (text != NULL) {
        va_list args;
        va_start(args, text);
        vsnprintf(currentBuffer, MAX_TEXT_BUFFER_LENGTH, text, args);
        va_end(args);

        index += 1;
        if (index >= MAX_TEXTFORMAT_BUFFERS) index = 0;
    }

    return currentBuffer;
}

struct StatLine { const char* label; const char* value; };

static int falhas = 0;

int main() {
    // Valores de um player de exemplo, para dar para conferir a olho qual
    // numero pertence a qual linha.
    const int fisico = 24, magico = 18, vida = 73, vidaMax = 140, defesa = 12;
    const float velocidade = 5.8f, delay = 0.42f;
    const int projeteis = 3, perfuracao = 5;
    const float alcance = 656.0f;
    const int danoDash = 50;
    const float dashCd = 2.6f, regen = 1.5f;
    const int vampirismo = 6;
    const float ima = 1.8f;

    // ---- O JEITO ERRADO: montar tudo num array e desenhar depois ----
    const StatLine ruim[] = {
        { "ataque fisico", TextFormat("%d", fisico) },
        { "ataque magico", TextFormat("%d", magico) },
        { "vida",          TextFormat("%d / %d", vida, vidaMax) },
        { "defesa",        TextFormat("%d%%", defesa) },
        { "velocidade",    TextFormat("%.1f", velocidade) },
        { "tiros por seg", TextFormat("%.2f", 1.0f / delay) },
        { "projeteis",     TextFormat("%d", projeteis) },
        { "perfuracao",    TextFormat("%d", perfuracao) },
        { "alcance",       TextFormat("%.0f", alcance) },
        { "dano do dash",  TextFormat("%d", danoDash) },
        { "dash a cada",   TextFormat("%.1fs", dashCd) },
        { "regeneracao",   TextFormat("%.1f/s", regen) },
        { "vampirismo",    TextFormat("%d", vampirismo) },
        { "raio de coleta",TextFormat("%.0f%%", ima * 100.0f) },
    };
    const int total = (int)(sizeof(ruim) / sizeof(ruim[0]));

    // O que CADA linha deveria mostrar.
    const char* esperado[] = {
        "24", "18", "73 / 140", "12%", "5.8", "2.38", "3", "5",
        "656", "50", "2.6s", "1.5/s", "6", "180%"
    };

    printf("COMO O QUADRO DESENHA HOJE (array montado antes do desenho)\n");
    printf("  %-16s %-12s %-12s\n", "linha", "mostra", "deveria");
    printf("  %s\n", "---------------------------------------------");

    int errados = 0;

    for (int i = 0; i < total; i++) {
        const bool ok = strcmp(ruim[i].value, esperado[i]) == 0;
        if (!ok) errados++;

        printf("  %-16s %-12s %-12s %s\n", ruim[i].label, ruim[i].value,
               esperado[i], ok ? "" : "<-- ERRADO");
    }

    printf("\n  %d das %d linhas mostram o numero de outra linha\n",
           errados, total);

    // So as 4 ultimas sobrevivem, porque sao as 4 que ainda ocupam os 4
    // buffers no momento em que alguem le.
    if (errados != total - MAX_TEXTFORMAT_BUFFERS) {
        printf("  FALHOU: esperava exatamente %d errados\n",
               total - MAX_TEXTFORMAT_BUFFERS);
        falhas++;
    }

    // ---- O JEITO CERTO: formatar e consumir uma linha por vez ----
    printf("\nCOMO PASSA A SER (formata e desenha a mesma linha, uma por vez)\n");
    printf("  %-16s %-12s %-12s\n", "linha", "mostra", "deveria");
    printf("  %s\n", "---------------------------------------------");

    // "Desenhar" aqui e copiar para fora na hora, que e o que o DrawText faz:
    // ele le o ponteiro durante a chamada e nao guarda nada.
    auto desenha = [&](const char* label, const char* value, const char* quer) {
        char copia[64];
        snprintf(copia, sizeof(copia), "%s", value);

        const bool ok = strcmp(copia, quer) == 0;
        if (!ok) falhas++;

        printf("  %-16s %-12s %-12s %s\n", label, copia, quer,
               ok ? "" : "<-- ERRADO");
    };

    desenha("dano por bala",  TextFormat("%d", fisico),            "24");
    desenha("ataque magico",  TextFormat("%d", magico),            "18");
    desenha("vida",           TextFormat("%d / %d", vida, vidaMax),"73 / 140");
    desenha("dano recebido",  TextFormat("-%d%%", defesa),         "-12%");
    desenha("velocidade",     TextFormat("%.1f", velocidade),      "5.8");
    desenha("cadencia",       TextFormat("%.2f", 1.0f / delay),    "2.38");
    desenha("balas",          TextFormat("%d", projeteis),         "3");
    desenha("atravessa",      TextFormat("%d", perfuracao),        "5");
    desenha("alcance",        TextFormat("%.0f", alcance),         "656");
    desenha("investida",      TextFormat("%d", danoDash),          "50");
    desenha("dash a cada",    TextFormat("%.1fs", dashCd),         "2.6s");
    desenha("regeneracao",    TextFormat("%.1f/s", regen),         "1.5/s");
    desenha("vida por morte", TextFormat("%d", vampirismo),        "6");
    desenha("raio de coleta", TextFormat("%.0f%%", ima * 100.0f),  "180%");

    printf("\n%s (%d falhas)\n", falhas == 0 ? "TUDO OK" : "ERRO", falhas);
    return falhas != 0;
}
