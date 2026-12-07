// ---------------------------------------------------------------------------
// TEXTO DA TELA DE INSTRUCOES
// ---------------------------------------------------------------------------
// Puro conteudo, sem logica nenhuma: as paginas do COMO JOGAR.
//
// As linhas sao quebradas A MAO porque o DrawText da raylib nao quebra linha
// sozinho e a fonte padrao e larga. Mantenha cada linha abaixo de ~50
// caracteres, ou ela passa da borda do painel.
//
// Para acrescentar uma pagina: monte o array de InstructionLine dela no .cpp,
// ponha a entrada no instructionPages e AJUSTE o instructionPageCount. A
// contagem de linhas de cada pagina tambem e escrita na mao na tabela - e o
// jeito que o codigo sempre fez, e errar nela corta texto sem dar erro.

#ifndef INSTRUCTIONS_CONTENT_H
#define INSTRUCTIONS_CONTENT_H

// Uma linha da tela de instrucoes. key = nullptr significa linha corrida, sem
// a coluna da esquerda.
struct InstructionLine {
    const char* key;
    const char* text;
};

struct InstructionPage {
    const char* title;
    const InstructionLine* lines;
    int lineCount;
};

extern const InstructionPage instructionPages[];
extern const int instructionPageCount;

#endif   // INSTRUCTIONS_CONTENT_H
