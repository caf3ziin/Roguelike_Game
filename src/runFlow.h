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

#endif   // RUN_FLOW_H
