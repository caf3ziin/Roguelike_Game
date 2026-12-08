// Implementacao de effects.h - ver a documentacao dele.

#include "effects.h"
#include "gameState.h"
#include "sprites.h"
#include "tuning.h"

using namespace std;

void updateEffects() {
    // ---- FAISCAS DE IMPACTO ----
    // Puramente visuais: tocam a animacao uma vez e saem do vetor.
    for (int i = (int)GAME.impacts.size() - 1; i >= 0; i--) {
        Impact& impact = GAME.impacts[i];

        impact.frameTimer += getWorldDeltaTime();

        if (impact.frameTimer >= impactFrameDuration) {
            impact.frameTimer = 0.0f;
            impact.currentFrame++;

            if (impact.currentFrame >= effectsSprites.hitSparkFrames)
                GAME.impacts.erase(GAME.impacts.begin() + i);
        }
    }

    // ---- RASTROS DE VENTO DO DASH ----
    for (int i = (int)GAME.dashTrails.size() - 1; i >= 0; i--) {
        DashTrail& trail = GAME.dashTrails[i];

        trail.frameTimer += getWorldDeltaTime();

        if (trail.frameTimer >= dashTrailFrameDuration) {
            trail.frameTimer = 0.0f;
            trail.currentFrame++;

            if (trail.currentFrame >= effectsSprites.dashTrailFrames)
                GAME.dashTrails.erase(GAME.dashTrails.begin() + i);
        }
    }

    // ---- SILHUETAS ----
    for (int i = (int)GAME.afterimages.size() - 1; i >= 0; i--) {
        GAME.afterimages[i].life -= getWorldDeltaTime();

        if (GAME.afterimages[i].life <= 0.0f)
            GAME.afterimages.erase(GAME.afterimages.begin() + i);
    }
}
