// ---------------------------------------------------------------------------
// EFEITOS VISUAIS DE VIDA CURTA
// ---------------------------------------------------------------------------
// Tres vetores de coisa que nasce, conta o tempo e some, sem influir em nada
// do jogo: as faiscas de impacto, os rastros de vento do dash e as silhuetas.
//
// Nenhum deles causa dano, bloqueia passagem ou muda estado. E justamente por
// isso que podem viver juntos num modulo so: o que eles tem em comum nao e o
// assunto (tiro, dash, movimento), e o ciclo de vida.
//
// Quem CRIA cada um deles continua sendo quem tem o motivo: o combat.cpp
// solta a faisca ao acertar, o playerUpdate.cpp solta rastro e silhueta no
// dash. Aqui so se conta o tempo e se apaga.

#ifndef EFFECTS_H
#define EFFECTS_H

// Roda um frame dos tres vetores: adianta a animacao das faiscas e desconta a
// vida de rastros e silhuetas, tirando do vetor quem acabou.
void updateEffects();

#endif   // EFFECTS_H
