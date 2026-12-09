// ---------------------------------------------------------------------------
// O DESENHO DAS TELAS
// ---------------------------------------------------------------------------
// Uma funcao por tela. Comeca pelas telas de MENU, que sao as mais
// independentes: elas nao desenham o mundo, so interface, entao nao precisam
// da camera nem da textura de render.
//
// NENHUMA RECEBE PARAMETRO. Tudo que elas leem esta em global: o estado da
// partida no GAME, o estado da interface no UI (uiState.h), os retangulos no
// uiLayout.h e as texturas no sprites.h. E a mesma escolha do updatePlayer()
// e do updateEffects(), e e como este projeto ja funcionava antes da
// refatoracao comecar.
//
// ESTAS FUNCOES SO DESENHAM. O clique nao esta aqui: ele mora na metade do
// update do main(), onde sempre esteve. O que elas fazem com o mouse e so
// perguntar se o cursor esta POR CIMA de um botao, para acende-lo - ler a
// posicao do cursor nao muda nada.
//
// Isso vale enquanto for possivel. A resolucao virtual faz um retangulo do
// uiLayout.h servir para desenhar E para testar clique (secao 4 do
// ARQUITETURA.md), entao desenho e clique de uma tela sao o mesmo assunto, e
// as telas que ainda faltam vao trazer o clique junto.
//
// As funcoes chamam ClearBackground? Nao. Quem limpa o fundo e o main(), uma
// vez, antes de escolher a tela.

#ifndef USER_INTERFACE_H
#define USER_INTERFACE_H

// O menu principal, com os cinco botoes empilhados. Tambem e desenhado por
// tras das configuracoes abertas pelo menu - senao o fundo cairia no desenho
// do mundo, com os inimigos de alguma run velha aparecendo atras da janela.
//
// Com as configuracoes por cima os botoes nao respondem mais, e por isso
// tambem nao acendem com o cursor.
void drawMenuScreen();

// A tela de escolha de dificuldade, que abre ao clicar JOGAR.
void drawDifficultyScreen();

// A tela COMO JOGAR. A pagina aberta vem do UI.instructionPage, e o texto do
// instructionsContent.h.
void drawInstructionsScreen();

// O MAPA (tecla M): o mundo inteiro reduzido numa planta, com o terreno, os
// inimigos como pontinhos, os orbes de vida como cruzes e o player como um
// quadrado. Nao usa a camera: desenha tudo em escala propria, porque o ponto
// dele e justamente mostrar o que esta FORA da tela.
void drawMapScreen();

// As tres telas de fim de run. Todas desenhadas por CIMA do mundo, que
// continua la atras - por isso cada uma comeca escurecendo a tela inteira em
// vez de limpar o fundo.
void drawGameOverScreen();
void drawBossDefeatedScreen();
void drawVictoryScreen();

#endif   // USER_INTERFACE_H
