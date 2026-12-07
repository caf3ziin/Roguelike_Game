// Implementacao de instructionsContent.h - ver a documentacao dele.

#include "instructionsContent.h"

    // ---------------- CONTEUDO DAS INSTRUCOES ----------------
    // Dividido em paginas: antes era tudo empilhado numa tela so, e as ultimas
    // linhas acabavam escondidas atras do botao VOLTAR. Com paginas, cada tema
    // cabe com folga e da para acrescentar texto sem quebrar o layout de novo.
    //
    // Quebradas na mao: o DrawText da raylib nao quebra linha sozinho, e a
    // fonte padrao e larga. Mantenha cada linha abaixo de ~50 caracteres.


const InstructionLine controlLines[] = {
        { "WASD",            "Mover o personagem" },
        { "Mouse",           "Mirar" },
        { "Clique esquerdo", "Atirar (pode segurar)" },
        { "Clique direito",  "Machado (depois de pegar)" },
        { "ESPACO ou SHIFT", "Dash (atravessa ataques sem dano)" },
        { "M",               "Mapa" },
        { "ESC",             "Pausar" },
        { "F1",              "Modo debug" },
        { "F2",              "Trocar a aparencia do personagem" },
        { "CTRL + F10",      "Apagar o save (so no menu)" }
    };

const InstructionLine howToPlayLines[] = {
        { nullptr, "Ao clicar em JOGAR voce escolhe a dificuldade." },
        { nullptr, "Ela vale pela run inteira e muda a vida dos" },
        { nullptr, "inimigos, a agilidade deles e o ouro que largam." },
        { nullptr, "" },
        { nullptr, "Derrote inimigos para coletar ouro. O ouro NAO" },
        { nullptr, "se perde ao morrer: gaste na arvore de status" },
        { nullptr, "para comecar a proxima run mais forte." },
        { nullptr, "" },
        { nullptr, "Os inimigos nascem em volta de voce, sempre fora" },
        { nullptr, "da tela, e chegam cada vez mais rapido." }
    };

const InstructionLine enemyLines[] = {
        { "Zumbi",     "Lento e comum. Bate parado." },
        { "Esqueleto", "Fraco e rapido. Vem em quantidade." },
        { "Lobo",      "So depois de 50 mortes. Derrapa e salta." },
        { "Minotauro", "Chefe, a cada 100 mortes. Nao despawna." },
        { nullptr, "" },
        { nullptr, "A freada do lobo e o aviso do bote: use o dash" },
        { nullptr, "para atravessar o salto sem tomar dano." },
        { nullptr, "" },
        { nullptr, "O primeiro minotauro larga o machado, que fica" },
        { nullptr, "no clique direito pelo resto da run." }
    };

const InstructionLine progressionLines[] = {
        { nullptr, "Todo inimigo morto larga orbes de experiencia." },
        { nullptr, "Chegue perto para atrair e coletar." },
        { nullptr, "" },
        { nullptr, "Ao encher a barra da base da tela voce sobe de" },
        { nullptr, "nivel e escolhe UMA de tres melhorias. O rodape" },
        { nullptr, "da carta mostra o que ela ja rendeu nesta run." },
        { nullptr, "" },
        { nullptr, "Algumas se excluem: pegando SMG some a ESCOPETA," },
        { nullptr, "e vice-versa. As melhorias valem so para a run;" },
        { nullptr, "o ouro e a arvore de status ficam salvos." }
    };

const InstructionLine itemLines[] = {
        { nullptr, "De tempos em tempos nasce um ORBE DE VIDA no" },
        { nullptr, "mapa, sempre fora da tela. Ele cura um quarto da" },
        { nullptr, "sua vida maxima e pisca antes de sumir." },
        { nullptr, "" },
        { nullptr, "No maximo dois ficam no chao ao mesmo tempo, e o" },
        { nullptr, "proximo so comeca a ser contado quando um sai." },
        { nullptr, "" },
        { nullptr, "Nas configuracoes da para desligar os orbes de xp" },
        { nullptr, "divididos, se o fps cair com muito inimigo na" },
        { nullptr, "tela." }
    };

const InstructionPage instructionPages[] = {
        { "CONTROLES",  controlLines,     10 },
        { "COMO JOGAR", howToPlayLines,   10 },
        { "INIMIGOS",   enemyLines,       10 },
        { "PROGRESSAO", progressionLines, 10 },
        { "ITENS",      itemLines,        10 }
    };
const int instructionPageCount = 5;
