// ---------------------------------------------------------------------------
// AJUSTES DE SENSACAO
// ---------------------------------------------------------------------------
// Os numeros que decidem como o jogo SE SENTE: quanto dura cada quadro de
// animacao, o tamanho de um efeito na tela, o quanto o ouro atrai, o alcance e
// a espera do machado, quanto tempo a camera fica lenta depois da morte.
//
// Separado de proposito dos outros tres lugares onde ha numero de ajuste, que
// tratam de coisas diferentes:
//
//   tuning.h             - sensacao: tempo de animacao, tamanho, coleta
//   runProgression.h     - BALANCEAMENTO: vida, dano, custo, dificuldade, ouro
//   uiLayout.h           - POSICAO de janela, painel e botao na tela
//   powers.h             - os seis poderes e as escalas de cada nivel
//
// Mexer aqui muda a textura do jogo sem mexer no equilibrio. Mexer no
// runProgression.h muda o equilibrio.

#ifndef TUNING_H
#define TUNING_H

// ---- ANIMACAO E EFEITO ----
// O contador global de frame dos inimigos saiu daqui: agora cada Enemy tem
// o seu walkFrame, porque as planilhas tem 8, 10 e 12 frames e um contador
// unico nunca batia para todos.

// attackDistance virou triggerRange/hitRange em getAttackProfile(): cada
// tipo de inimigo tem o seu alcance.
inline constexpr float enemyAttackIdleTime = 0.20f;
// enemyDeathHoldTime virou getEnemyDeathHoldTime(type): o lobo some mais
// rapido que os outros, porque ele desvanece em vez de cair.
inline constexpr float frameDuration = 0.1f;             // duracao de quadro geral: player andando, ouro no chao
inline constexpr float playerDeathFrameDuration = 0.15f; // morte do player: mais lenta que os 0,1s do resto
inline constexpr float impactFrameDuration = 0.04f;      // faisca: 4 frames em ~0,16s (tem que ser rapida)
inline constexpr float impactSize = 32.0f;               // 16px da planilha desenhados em 32 (dobro exato)
inline constexpr float dashTrailFrameDuration = 0.035f;  // 8 frames em ~0,28s
inline constexpr float dashTrailSize = 110.0f;           // um pouco maior que o player (96)
inline constexpr float dashBarWidth = 34.0f;             // barrinha de dash acima da cabeca
inline constexpr float dashBarHeight = 4.0f;
inline constexpr float dashBarOffsetY = 46.0f;           // altura acima do centro do player
// ---- MACHADO (o item que o primeiro chefe larga) ----
inline constexpr float axeAttackRange = 78.0f;
inline constexpr float axeAttackCooldown = 0.45f;
inline constexpr float axeSwingDuration = 0.18f;
inline constexpr float axeAttackAngle = 75.0f;           // alcance lateral de +/- 75 graus

// ---- MORTE DO PLAYER E GAME OVER ----
inline constexpr float gameOverDelay = 2.0f;             // tempo travado no ultimo frame antes do menu
inline constexpr float slowMotionStart = 0.35f;          // velocidade do mundo no instante da morte
inline constexpr float slowMotionDuration = 2.0f;        // tempo ate o mundo congelar de vez
inline constexpr float gameOverFadeDuration = 0.5f;      // duracao do escurecimento da tela
// ---- ouro ----
inline constexpr float goldBaseDropChance = 0.40f;       // 40% dos inimigos dropam
inline constexpr int goldBaseMinValue = 1;               // quantidade minima dropada
inline constexpr int goldBaseMaxValue = 3;               // quantidade maxima dropada
inline constexpr float goldDropChancePerLevel = 0.10f;   // skill futura: +10 pontos percentuais por nivel
inline constexpr int goldValuePerLevel = 1;              // skill futura: +1 no minimo e no maximo
inline constexpr float goldMagnetRadius = 90.0f;         // distancia em que o ouro comeca a ser puxado
inline constexpr float goldPickupRadius = 16.0f;         // distancia em que o ouro e coletado
inline constexpr float goldPullSpeedStart = 60.0f;       // px/s no inicio da atracao
inline constexpr float goldPullAcceleration = 900.0f;    // px/s^2 enquanto esta sendo puxado
inline constexpr float goldSize = 20.0f;                 // PLACEHOLDER: lado do quadrado amarelo
// Os ajustes de xp e de nivel NAO ficam aqui: estao no runProgression.h,
// junto do resto do balanceamento.

inline constexpr float axePickupRadius = 32.0f;

#endif   // TUNING_H
