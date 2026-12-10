// ---------------------------------------------------------------------------
// O COMECO DE UMA RUN
// ---------------------------------------------------------------------------
// Era a ultima lambda do main(). Saiu porque tres telas a chamam - o menu, a
// escolha de dificuldade e o reiniciar da pausa - e enquanto ela fosse local
// do main() o clique dessas tres nao tinha como sair de la.
//
// O FIM da run nao esta aqui: ele mora no cashOutRun(), no economy.cpp, e
// continua la. Sao seis caminhos de fim (morte, pausa para menu, pausa para
// reiniciar, tela de chefe, vitoria, fechar a janela) e todos passam por
// aquela funcao - ver a secao 3 do ARQUITETURA.md.

#ifndef RUN_FLOW_H
#define RUN_FLOW_H

// Comeca uma run: sorteia a seed, gera o mundo, esvazia todos os vetores de
// entidade, repoe o player no centro com a vida cheia, cria a leva inicial de
// inimigos conforme a dificuldade, troca para a musica do jogo e poe o
// gameState em PLAYING.
//
// ESVAZIAR OS VETORES E O TRABALHO DE VERDADE desta funcao. Cada vetor que
// ficasse para tras apareceria na run nova: inimigos de outra partida,
// faiscas penduradas no ar, ouro no chao que o jogador nao derrubou.
//
// Nao mexe nos niveis da arvore nem no ouro guardado, que sao progresso
// permanente: ela chama o applySkillLevels() para os stats da run saírem dos
// niveis ja comprados.
void startGame();

// ---------------------------------------------------------------------------
// A MORTE DO PLAYER
// ---------------------------------------------------------------------------
// Um frame do fim da run pelo lado ruim: a vida zerada, a segunda chance, a
// animacao de morte e a passagem para o GAME_OVER.
//
// A SEGUNDA CHANCE VEM PRIMEIRO. Ela gasta uma carga do ramo da arvore e
// levanta o player no lugar, com um respiro de invulnerabilidade; a carga e
// por RUN e recarrega no startGame, nao aqui. So quando nao sobra carga e que
// a morte acontece de verdade.
//
// A ORDEM NO FRAME IMPORTA: isto roda DEPOIS dos inimigos, porque e la que o
// dano deste frame foi aplicado. Chamado antes, o player morreria sempre um
// frame atrasado - e o golpe que o matou apareceria na tela antes de a vida
// chegar a zero.
//
// Nao mora no playerUpdate.cpp de proposito: aquele modulo e o player VIVO
// (movimento, dash, regeneracao, animacao de andar). Aqui o assunto nao e o
// player, e o fim da run.
void updatePlayerDeath();

// ---------------------------------------------------------------------------
// AS DUAS VITORIAS
// ---------------------------------------------------------------------------
// Os dois gatilhos de ganhar: um chefe caido, que abre a tela de chefe, e o
// terceiro, que abre a de vitoria.
//
// OS DOIS DEPOSITAM O OURO no instante em que a tela abre, e nao quando o
// jogador escolhe. E o que faz do CONTINUAR uma escolha de verdade: dali em
// diante o que foi conquistado esta garantido, e seguir arrisca so o que vier
// depois. Depositar no clique faria de continuar duas vezes uma aposta do
// total, e ninguem apertaria.
//
// TEM QUE SER CHAMADA DEPOIS DO updateEnemyLifecycle(), no mesmo frame: e
// aquela funcao que incrementa o bossesKilled e liga o bossScreenPending,
// quando o chefe sai do vetor. Por isso esta funcao e separada da
// updatePlayerDeath() em vez de as duas virem juntas - entre elas, no main(),
// roda o fim de vida dos inimigos.
void checkRunVictory();

// ---------------------------------------------------------------------------
// OS RELOGIOS DA RUN
// ---------------------------------------------------------------------------
// Dois, e os dois so andam em PLAYING:
//
//   GAME.run.elapsed      o tempo da run. E uma das duas entradas da escalada
//                         (a outra e a contagem de mortes), entao pausar ou
//                         abrir a tela de melhoria NAO pode faze-lo andar - a
//                         dificuldade subiria de graca, com o jogo parado.
//
//   GAME.victoryElapsed   o tempo DEPOIS da vitoria. So comeca a contar
//                         quando o jogador aperta CONTINUAR (victoryLaps > 0),
//                         e e ele que faz a escalada de depois apertar.
//
// Os dois usam GetFrameTime() e nao o getWorldDeltaTime(): a camera lenta da
// morte nao deve desacelerar a dificuldade. Quem morreu nao esta mais subindo
// de dificuldade de qualquer jeito, mas o numero ficaria errado no resumo.
//
// Vem ANTES das levas: a leva le o GAME.run.elapsed deste frame.
void updateRunClocks();

#endif   // RUN_FLOW_H
