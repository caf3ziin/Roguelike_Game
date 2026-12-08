#pragma once

// ============================================================================
//  PODERES DA RUN
// ============================================================================
// As melhorias de status fazem o tiro doer mais. O problema que elas NAO
// resolvem e a tela cheia de inimigo: por mais dano que a bala tenha, ela
// acerta um por vez, e a cadencia nao acompanha a horda.
//
// Poder e o outro eixo. Ele fere VARIOS ao mesmo tempo e, quase sempre, sem o
// player precisar mirar. Sao poucos e sao escolha: cabem powerSlotCount
// poderes diferentes por run, entao pegar um e desistir dos outros.
//
// Cada poder sobe ate powerMaxLevel. Subir de nivel NAO gasta slot novo, e e
// ai que mora a decisao real da run: espalhar em quatro poderes de nivel 1 ou
// concentrar em dois no nivel 3.
//
// Todo dano daqui sai de uma FATIA do attackPower do player. Assim o poder
// pego no nivel 5 continua valendo alguma coisa no nivel 30, em vez de virar
// cosmetico - e as melhorias de dano passam a valer para o build inteiro.
//
// ---- COMO ACRESCENTAR UM PODER ----
//   1. uma entrada no enum PowerId, antes de POWER_COUNT
//   2. uma linha em POWERS (powers.cpp), NA MESMA ORDEM do enum
//   3. uma faixa em cada tabela de ajuste que o poder usar
//   4. o efeito em si, no laco do main.cpp
// ============================================================================

#include "raylib.h"

enum PowerId {
    POWER_ORBIT,           // orbes girando em volta do player
    POWER_AURA,            // circulo de dano continuo
    POWER_LIGHTNING,       // raio num inimigo proximo, de tempos em tempos
    POWER_SHRAPNEL,        // inimigo morto explode e fere os vizinhos
    POWER_DRAGON_BREATH,   // sopro em cone na direcao do mouse
    POWER_WHIP,            // chicotada em linha, dos dois lados do player
    POWER_COUNT
};

struct PowerInfo {
    const char* name;
    const char* description;
};

extern const PowerInfo POWERS[POWER_COUNT];

// Quantos poderes DIFERENTES cabem numa run, e ate que nivel cada um sobe.
inline constexpr int powerSlotCount = 4;
inline constexpr int powerMaxLevel  = 3;

// De quantos em quantos niveis a tela de melhoria vem so com cartas de poder.
// Nos outros niveis ela continua sendo de status, como sempre foi.
inline constexpr int powerLevelInterval = 5;

// ---------------------------------------------------------------------------
//  AJUSTES DE CADA PODER, POR NIVEL
// ---------------------------------------------------------------------------
// As tabelas tem powerMaxLevel entradas e sao lidas por (nivel - 1). Deixar
// tudo junto aqui e o que permite rebalancear sem abrir o main.cpp.

// ---- ORBITA ----
// Dano constante em quem chega perto, sem o player fazer nada. O intervalo por
// inimigo evita que um orbe atravessando um zumbi parado o mate em dois frames.
inline constexpr int   orbitOrbCount[powerMaxLevel]   = { 2, 3, 4 };
inline constexpr float orbitDamageScale[powerMaxLevel]= { 0.55f, 0.70f, 0.90f };
inline constexpr float orbitRadius[powerMaxLevel]     = { 72.0f, 82.0f, 92.0f };
inline constexpr float orbitSpeed[powerMaxLevel]      = { 2.2f, 2.6f, 3.0f };
inline constexpr float orbitOrbSize = 11.0f;
inline constexpr float orbitHitCooldown = 0.45f;   // por inimigo, nao global

// ---- AURA ----
// O que mais resolve aglomeracao: fere TODOS os que estiverem dentro do raio,
// a cada tique. Dano baixo por tique de proposito, porque ele nunca erra.
inline constexpr float auraRadius[powerMaxLevel]      = { 92.0f, 116.0f, 142.0f };
inline constexpr float auraDamageScale[powerMaxLevel] = { 0.35f, 0.45f, 0.55f };
inline constexpr float auraTickTime[powerMaxLevel]    = { 0.50f, 0.45f, 0.40f };

// ---- RELAMPAGO ----
// Alcanca longe e nao precisa de mira. Dano alto por acerto, poucos acertos.
inline constexpr float lightningInterval[powerMaxLevel] = { 2.4f, 1.8f, 1.3f };
inline constexpr float lightningDamageScale[powerMaxLevel] = { 1.40f, 1.60f, 1.80f };
inline constexpr int   lightningTargets[powerMaxLevel]  = { 1, 1, 2 };
inline constexpr float lightningRange = 430.0f;

// lightning_strike.png: 80x16 = 5 quadros de 16x16. Desenhado em 4x (64x64),
// com a base do quadro no chao do alvo - o raio desce, entao e o pe dele que
// marca onde bateu.
inline constexpr int   lightningFrames = 5;
inline constexpr float lightningDrawScale = 4.0f;
// Dobrado: em 0,18s o raio aparecia e sumia antes de o olho pegar.
inline constexpr float lightningFlashTime = 0.36f;

// ---- ESTILHACO ----
// Passivo puro, e o unico que fica MELHOR quanto mais inimigo junta: cada
// morte fere os vizinhos, e em horda isso vira reacao em cadeia.
inline constexpr float shrapnelRadius[powerMaxLevel]      = { 62.0f, 82.0f, 104.0f };
// Metade do que era (0,60/0,80/1,00), e nao um quarto: quem estava quebrando o
// poder nao era o numero, era a CADEIA e a falta de espera - cada morte
// disparava um estouro que matava mais gente que disparava mais estouros.
// Com a cadeia cortada e a espera abaixo, o teto de dano por segundo esta
// travado, e derrubar o numero tambem deixaria o poder sem funcao nenhuma.
// O papel dele agora e amolecer a aglomeracao para a bala terminar, e nao
// matar sozinho.
inline constexpr float shrapnelDamageScale[powerMaxLevel] = { 0.35f, 0.48f, 0.62f };

// Espera entre um estouro e o proximo. Sem ela o poder disparava em TODA morte
// e, numa aglomeracao, virava uma parede de dano continua.
inline constexpr float shrapnelCooldown[powerMaxLevel]    = { 2.0f, 1.5f, 1.0f };
inline constexpr float shrapnelFlashTime = 0.25f;

// ---- SOPRO DE DRAGAO ----
// O unico que o player aponta: sai na direcao do mouse. Cone largo e dano bom,
// mas com espera entre um sopro e outro.
inline constexpr float dragonInterval[powerMaxLevel]    = { 3.0f, 2.4f, 1.8f };
inline constexpr float dragonRange[powerMaxLevel]       = { 190.0f, 225.0f, 265.0f };
inline constexpr float dragonDamageScale[powerMaxLevel] = { 0.90f, 1.10f, 1.30f };
inline constexpr float dragonHalfAngle = 32.0f;        // graus para cada lado
inline constexpr float dragonFlashTime = 0.30f;

// ---- CHICOTE ----
// Bate em linha dos DOIS lados ao mesmo tempo, na horizontal. Premia quem
// mantem a horda nas laterais em vez de deixar cercar.
inline constexpr float whipInterval[powerMaxLevel]    = { 1.4f, 1.1f, 0.8f };
inline constexpr float whipLength[powerMaxLevel]      = { 155.0f, 190.0f, 225.0f };
inline constexpr float whipDamageScale[powerMaxLevel] = { 0.70f, 0.85f, 1.00f };
inline constexpr float whipHeight = 44.0f;
// Dobrado pelo mesmo motivo do raio.
inline constexpr float whipFlashTime = 0.36f;

// ---------------------------------------------------------------------------
//  ESTADO EM TEMPO DE EXECUCAO
// ---------------------------------------------------------------------------
// Os relogios e angulos de cada poder. Mora junto do resto da run para zerar
// com ela: uma run nova nunca comeca com o sopro pronto para sair.
struct PowerRuntime {
    int level[POWER_COUNT] = { 0 };   // 0 = nao tem; 1..powerMaxLevel = tem

    float orbitAngle = 0.0f;

    float auraTimer = 0.0f;
    float auraFlash = 0.0f;           // so visual: o pulso do circulo

    float lightningTimer = 0.0f;
    Vector2 lightningTo = { 0, 0 };   // onde o ultimo raio bateu
    float lightningFlash = 0.0f;

    // Relogio do estilhaco: ele dispara na morte, mas so se a espera tiver
    // acabado. O resto aqui e o circulo da ultima explosao, para desenhar.
    float shrapnelTimer = 0.0f;
    Vector2 shrapnelAt = { 0, 0 };
    float shrapnelFlash = 0.0f;
    float shrapnelRadiusDrawn = 0.0f;

    float dragonTimer = 0.0f;
    Vector2 dragonDirection = { 1, 0 };
    float dragonFlash = 0.0f;

    float whipTimer = 0.0f;
    float whipFlash = 0.0f;

    void reset();

    // Quantos slots ja foram ocupados (poderes com nivel >= 1).
    int usedSlots() const;

    bool hasFreeSlot() const { return usedSlots() < powerSlotCount; }
};

// Dano de UM acerto deste poder no nivel dado, para o ataque magico informado.
// Devolve 0 para poder que o player nao tem (nivel 0) ou id invalido.
//
// Existe para o quadro de status poder mostrar numero em vez de multiplicador:
// "ataque magico 10" sozinho nao diz nada, porque poder nenhum causa 10 - cada
// um tem a sua escala (o CHICOTE bate 0,70x e o RELAMPAGO 1,40x no nivel 1).
// A conta e a MESMA do powerDamage() do main de proposito; se as duas
// discordarem, o quadro esta mentindo.
int powerHitDamage(int id, int level, int magicPower);

// true se esta carta de poder pode ser oferecida agora: ou e um poder que o
// player ja tem e ainda pode subir de nivel, ou e um poder novo E ainda sobra
// slot para ele.
bool isPowerAvailable(int id, const PowerRuntime& powers);

// Sorteia ate tres cartas de poder diferentes em `choices`, escrevendo -1 nos
// lugares que sobrarem. Devolve quantas entraram: ZERO significa que nao ha
// poder nenhum a oferecer (slots cheios e tudo no maximo), e ai quem chama
// volta para as cartas de status.
int rollPowerChoices(const PowerRuntime& powers, int* choices, int cardCount,
                     unsigned int& randomState);

// Sobe o poder um nivel (ou o cria no nivel 1). Ignora o pedido se o poder ja
// esta no maximo ou se nao ha slot livre para um poder novo.
void applyPower(int id, PowerRuntime& powers);

// Linha de rodape da carta, no mesmo espirito das melhorias de status: em vez
// de "ja pego 2x", o que o poder faz AGORA e o que ele vai fazer se for pego.
// Escreve em `out`; devolve false se nao houver nada a dizer.
bool powerStatusLine(int id, const PowerRuntime& powers, char* out, int outSize);
