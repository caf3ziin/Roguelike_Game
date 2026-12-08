#include "powers.h"

#include <stdio.h>    // snprintf
#include <string.h>

// A ordem TEM que bater com o enum PowerId. Se as duas sairem de sincronia, a
// carta mostra o nome de um poder e aplica o efeito de outro, e nada no
// compilador avisa - e por isso que o enum e esta tabela andam sempre juntos.
const PowerInfo POWERS[POWER_COUNT] = {
    { "ORBITA",     "orbes giram em volta e ferem quem encostar" },
    { "AURA",       "fere todos os inimigos perto de voce" },
    { "RELAMPAGO",  "cai um raio num inimigo proximo" },
    { "ESTILHACO",  "inimigo morto explode e fere os vizinhos" },
    { "SOPRO",      "sopro em cone na direcao do mouse" },
    { "CHICOTE",    "chicotada em linha, dos dois lados" },
};

void PowerRuntime::reset() {
    for (int i = 0; i < POWER_COUNT; i++)
        level[i] = 0;

    orbitAngle = 0.0f;

    auraTimer = 0.0f;
    auraFlash = 0.0f;

    lightningTimer = 0.0f;
    lightningTo = { 0, 0 };
    lightningFlash = 0.0f;

    shrapnelTimer = 0.0f;
    shrapnelAt = { 0, 0 };
    shrapnelFlash = 0.0f;
    shrapnelRadiusDrawn = 0.0f;

    dragonTimer = 0.0f;
    dragonDirection = { 1, 0 };
    dragonFlash = 0.0f;

    whipTimer = 0.0f;
    whipFlash = 0.0f;
}

int PowerRuntime::usedSlots() const {
    int used = 0;

    for (int i = 0; i < POWER_COUNT; i++)
        if (level[i] > 0)
            used++;

    return used;
}

bool isPowerAvailable(int id, const PowerRuntime& powers) {
    if (id < 0 || id >= POWER_COUNT)
        return false;

    // Ja tem: so entra se ainda der para subir de nivel. Subir nao gasta slot.
    if (powers.level[id] > 0)
        return powers.level[id] < powerMaxLevel;

    // Poder novo: depende de sobrar slot.
    return powers.hasFreeSlot();
}

int rollPowerChoices(const PowerRuntime& powers, int* choices, int cardCount,
                     unsigned int& randomState) {
    int pool[POWER_COUNT];
    int poolSize = 0;

    for (int id = 0; id < POWER_COUNT; id++)
        if (isPowerAvailable(id, powers))
            pool[poolSize++] = id;

    int filled = 0;

    for (int slot = 0; slot < cardCount; slot++) {
        if (poolSize == 0) {
            choices[slot] = -1;
            continue;
        }

        // Gerador proprio (xorshift) em vez do mt19937 do jogo: assim este
        // arquivo nao precisa conhecer o gerador do main, e a funcao continua
        // testavel sozinha.
        randomState ^= randomState << 13;
        randomState ^= randomState >> 17;
        randomState ^= randomState << 5;

        const int picked = (int)(randomState % (unsigned int)poolSize);

        choices[slot] = pool[picked];
        pool[picked] = pool[--poolSize];   // tira do bolo: nao repete carta

        filled++;
    }

    return filled;
}

void applyPower(int id, PowerRuntime& powers) {
    if (id < 0 || id >= POWER_COUNT)
        return;

    if (powers.level[id] >= powerMaxLevel)
        return;

    // Poder novo precisa de slot; subir de nivel nao.
    if (powers.level[id] == 0 && !powers.hasFreeSlot())
        return;

    powers.level[id]++;
}

int powerHitDamage(int id, int level, int magicPower) {
    if (id < 0 || id >= POWER_COUNT)
        return 0;

    if (level < 1 || level > powerMaxLevel)
        return 0;

    const int slot = level - 1;
    float scale = 0.0f;

    switch (id) {
        case POWER_ORBIT:          scale = orbitDamageScale[slot];     break;
        case POWER_AURA:           scale = auraDamageScale[slot];      break;
        case POWER_LIGHTNING:      scale = lightningDamageScale[slot]; break;
        case POWER_SHRAPNEL:       scale = shrapnelDamageScale[slot];  break;
        case POWER_DRAGON_BREATH:  scale = dragonDamageScale[slot];    break;
        case POWER_WHIP:           scale = whipDamageScale[slot];      break;
        default:                   return 0;
    }

    // Truncar e o piso de 1 sao copia do powerDamage() do main: o numero que o
    // quadro mostra tem que ser o numero que o inimigo leva.
    const int damage = (int)((float)magicPower * scale);
    return damage < 1 ? 1 : damage;
}

bool powerStatusLine(int id, const PowerRuntime& powers, char* out, int outSize) {
    if (!out || outSize <= 0)
        return false;

    out[0] = '\0';

    if (id < 0 || id >= POWER_COUNT)
        return false;

    const int level = powers.level[id];

    if (level <= 0) {
        // Ainda nao tem. O que importa saber e quanto do orcamento de slots
        // sobra depois de pegar este.
        const int left = powerSlotCount - powers.usedSlots() - 1;

        if (left > 0)
            snprintf(out, outSize, "poder novo - sobram %d slots", left);
        else
            snprintf(out, outSize, "poder novo - ultimo slot");

        return true;
    }

    if (level >= powerMaxLevel)
        snprintf(out, outSize, "nivel %d (maximo)", level);
    else
        snprintf(out, outSize, "nivel %d, sobe para %d", level, level + 1);

    return true;
}
