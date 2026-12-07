// ---------------------------------------------------------------------------
// PODERES, O LADO DO JOGO
// ---------------------------------------------------------------------------
// Os relogios, os alvos e o dano dos seis poderes, um frame por vez. Este
// bloco morava dentro do main(); saiu inteiro, sem mudanca de comportamento.
//
// Por que NAO foi para dentro do Powers.cpp: aquele modulo e puro. Ele conhece
// as tabelas e as escalas de cada nivel, e nao conhece GAME nem player - zero
// referencia a qualquer um dos dois. Quatro testes da suite linkam o
// Powers.cpp sozinho (test_arvore, test_escala, test_powers, test_split), e se
// ele passasse a precisar do gameState.cpp os quatro passariam a arrastar o
// jogo inteiro atras; o laco de dependencias do runtests.sh nem cobre esses
// modulos. Powers.cpp puro e o que mantem esses testes baratos.
//
// E o mesmo par que o projeto ja usa em outro canto: Pathfinding.cpp e o A*
// puro e enemies.cpp e quem o usa sabendo do jogo. Aqui, Powers.h/.cpp sao a
// tabela e a conta, e este modulo e quem roda isso contra os inimigos de
// verdade.
//
// O ESTILHACO ainda NAO esta aqui: ele dispara na morte do inimigo, de dentro
// do laco de limpeza do main(), e e o proximo pedaco previsto para este
// modulo.

#ifndef POWERS_RUNTIME_H
#define POWERS_RUNTIME_H

#include "gameTypes.h"

// Roda um frame dos poderes: adianta os relogios, procura alvo e aplica dano.
//
// Nenhum poder mata ninguem aqui: todos so tiram vida, e quem percebe a morte
// e o laco de limpeza, no main(). Um caminho so para morrer significa que
// ouro, xp, contagem e estilhaco funcionam igual venha o golpe de onde vier.
//
// playerCenter - o centro do player no mundo, o MESMO valor que o ima do ouro
//                e o dos orbes de vida usam. Vem de fora em vez de ser
//                recalculado aqui para que os tres concordem sempre, mesmo que
//                algo mexa na posicao do player no meio do frame.
//
// aimWorld     - para onde o mouse aponta, em coordenada de MUNDO. So o sopro
//                de dragao usa. Vem de fora porque converter tela para mundo
//                exige a camera, e camera e desenho: este modulo nao precisa
//                saber que existe uma. Quem chama calcula todo frame, e nao
//                so quando o sopro sai; GetMousePosition() e leitura pura e o
//                main ja a faz todo frame para o tiro, entao nao custa nada.
//
// A funcao se protege sozinha: fora do estado PLAYING ela volta sem fazer
// nada, entao chamar de qualquer lugar do laco e seguro.
void updatePowers(Vector2 playerCenter, Vector2 aimWorld);

#endif   // POWERS_RUNTIME_H