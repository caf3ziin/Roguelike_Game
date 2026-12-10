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

#include "gameTypes.h"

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

// O QUADRO DE STATUS DA RUN: a lista de atributos com o valor de agora, usada
// em duas telas - na PAUSA e na tela de MELHORIA DE NIVEL.
//
// Era uma lambda do main() que capturava tudo por referencia, e nao usava nada
// disso: le so o GAME e o player. Por isso saiu como funcao livre.
//
// E a aritmetica mais delicada da interface. Duas razoes:
//
// 1. O `tools/dev/layout_status.py` REPETE esta conta em Python, porque
//    enquanto ela morava no main() a suite em C++ nao alcancava. Mudar um
//    passo aqui obriga a mudar la - ou o script passa a desenhar uma maquete
//    que nao corresponde a tela. Agora que esta em modulo, da para cobrir com
//    teste de verdade e aposentar essa duplicacao.
//
// 2. E a tela do bug do TextFormat (secao 5 do ARQUITETURA.md): sao 14 linhas
//    de status, e montar as quatro primeiras antes de desenhar faz as quatro
//    apontarem para o mesmo buffer. Formate e desenhe na mesma linha, uma por
//    vez.
//
// area - o retangulo onde o quadro cabe. Vem de fora porque as duas telas
//        chamam com retangulos diferentes (pauseStatsPanel e
//        levelUpStatsPanel), e e o que permite a mesma conta servir as duas.
void drawRunStatsPanel(Rectangle area);

// A TELA DE MELHORIA DE NIVEL: as cartas sorteadas, e o quadro de status
// quando o jogador o abre.
//
// Le tudo do UI: quais retangulos as cartas ocupam (levelUpCards), se a tela
// e de poder ou de status (levelUpIsPower) e se o quadro esta aberto
// (levelUpStatsOpen). Quem sorteia as cartas e abre a tela continua no
// main(); aqui so se desenha o que ja foi decidido.
void drawLevelUpScreen();

// O HUD: barra de vida, ouro, contagem de mortes, nivel e barra de xp, os
// relogios dos poderes, e no modo debug a seed e a linha de mira.
//
// Aparece em PLAYING, PAUSED e PLAYER_DYING - continua na tela na pausa e
// durante a morte, porque sumir no momento em que o jogador mais quer olhar os
// numeros seria o contrario do que ele serve.
void drawHud();

// A PAUSA e as CONFIGURACOES, que dividem o mesmo bloco porque a segunda abre
// por cima da primeira.
//
// xpOrbMode - a configuracao de orbes de xp, que a tela mostra e o clique
//             altera. Vem por parametro, e nao do UI, porque e a unica das
//             tres configuracoes que mexe no jogo: ela muda quantos orbes cada
//             morte solta. As outras duas (volume e tela cheia) moram no UI.
void drawPauseAndSettings(XpOrbMode xpOrbMode);

// O clique na tela COMO JOGAR: virar pagina e voltar. Fica junto do desenho
// dela pelo motivo da secao 4 do ARQUITETURA.md - com a resolucao virtual, o
// mesmo retangulo serve para desenhar e para testar clique.
void handleInstructionsInput();

// O clique no menu principal.
//
// Devolve true se o jogador pediu para SAIR. O booleano volta em vez de a
// funcao encerrar o laco porque quem controla o laco e o main() - e encerrar
// no meio do frame deixaria metade do frame por fazer, com o settings.txt
// gravado pela metade.
bool handleMenuInput();

// ---- ESCOLHA DE DIFICULDADE ----
// Clicar numa carta ja comeca a run: nao tem botao de confirmar, que
// seria um clique a mais para dizer a mesma coisa. Reiniciar pela
// pausa nao passa por aqui e repete a dificuldade da run anterior.
//
// xpOrbMode - so para repassar ao saveSettings: comecar a run grava as
//             configuracoes, e as tres vao juntas para o disco.
void handleDifficultyInput(XpOrbMode& xpOrbMode);

// O clique na pausa e nas configuracoes: voltar, reiniciar, sair para o menu,
// tela cheia, modo dos orbes de xp e o slider de volume.
//
// xpOrbMode - por REFERENCIA, porque o clique altera a configuracao. Ela nao
//             mora no UI, ao contrario do volume e da tela cheia, porque muda
//             quantos orbes cada morte solta - ou seja, mexe no jogo. Ver a
//             secao 2 do ARQUITETURA.md.
// frameState - o estado no COMECO do frame. Sao cinco testes de estado la
//              dentro, e todos tem que ver o mesmo instantaneo: o botao
//              CONFIGURACOES da pausa fica em cima do VOLTAR das
//              configuracoes, e sem o instantaneo o mesmo clique abre e fecha
//              a tela. Ver a secao 3 do ARQUITETURA.md.
void handlePauseAndSettingsInput(GameState frameState, XpOrbMode& xpOrbMode);

// ---- O CLIQUE DAS TRES TELAS DE FIM DE RUN ----
// Game over, chefe derrotado e vitoria. Os tres botoes de voltar ao menu
// passam pelo cashOutRun(); os dois de CONTINUAR nao mexem em ouro nenhum,
// porque o deposito ja aconteceu no checkRunVictory(), no instante em que a
// tela abriu.
//
// Cada uma congela o mundo por baixo de si (worldTimeScale em zero) e o
// devolve na saida. Sem isso o mundo seguiria rodando atras do menu, e a
// horda que matou o player continuaria andando sobre o corpo dele.
//
// NAO RECEBE O frameState, ao contrario das outras telas: os tres estados sao
// exclusivos entre si e nenhum deles leva a outro dos tres. O game over vai
// para o MENU, as outras duas para PLAYING ou MENU. Nao existe o clique que
// atravessa duas destas telas no mesmo frame, que e o problema que o
// instantaneo resolve nas outras.
void handleEndOfRunInput();

// ---- AS TECLAS DE TELA: M E ESC ----
// O lado do teclado da navegacao entre telas, irmao dos tratadores de clique
// acima. O M abre e fecha o mapa; o ESC e uma cadeia de else-if que, de cada
// tela, diz para onde voltar.
//
// O LEVEL_UP nao aparece nessa cadeia de proposito: com a tela de melhoria
// aberta o ESC nao faz nada, e o jogador e obrigado a escolher uma carta antes
// de poder pausar de novo.
//
// LE O ESTADO ATUAL, e nao um instantaneo, ao contrario dos cliques. Duas
// teclas diferentes nao podem ser apertadas no mesmo frame com a mesma
// consequencia de um clique que atravessa duas telas: cada IsKeyPressed e por
// borda, e a cadeia do ESC testa estados que o M nao produz. Mudar isto para
// frameState mudaria comportamento, nao conserta nada.
//
// xpOrbMode - por VALOR: a unica coisa feita com ele e repassar ao
//             saveSettings, quando o ESC fecha as configuracoes. Esta funcao
//             nao altera configuracao nenhuma, e a assinatura diz isso.
void handleScreenKeys(XpOrbMode xpOrbMode);

// ---- O ENCAIXE DA JANELA ----
// Par que faz a resolucao virtual funcionar. Ver o ViewportFit, no gameTypes.h.
//
// O fitViewportToWindow() faz duas coisas, e as duas tem que acontecer no TOPO
// do frame: calcula o encaixe e desfaz a escala no mouse, com SetMouseOffset e
// SetMouseScale. E por causa da segunda que o GetMousePosition() do resto do
// frame devolve coordenada de 1280x720, e e por isso que um retangulo do
// uiLayout.h serve para desenhar E para testar clique, sem conversao nenhuma.
// Chamada depois do primeiro clique do frame ja seria tarde.
ViewportFit fitViewportToWindow();

// Joga a textura do jogo na janela, centralizada e no maior tamanho que
// couber. Unico desenho em coordenada de janela de verdade em todo o projeto.
// Nao abre nem fecha o frame: BeginDrawing, ClearBackground e EndDrawing
// continuam no main(), porque o frame e dele.
void drawGameTexture(RenderTexture2D target, ViewportFit fit);

#endif   // USER_INTERFACE_H