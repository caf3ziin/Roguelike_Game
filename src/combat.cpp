// Implementacao de combat.h - ver a documentacao dele.

#include "combat.h"
#include "gameState.h"
#include "worldCollision.h"
#include "sprites.h"   // effectsSprites.healSparkleFrames, no brilho da cura

using namespace std;

// inimiga, explosao, golpe de machado) chama esta mesma funcao.
void spawnImpact(Vector2 position, Vector2 direction) {
    Impact impact;
    impact.position = position;

    if (Vector2Length(direction) > 0.0f)
        impact.rotation = atan2f(direction.y, direction.x) * RAD2DEG;

    GAME.impacts.push_back(impact);
}


// struct de cada jogador
// Herda de PlayerRunStats (runProgression.h): vida, dano, defesa, velocidade,
// cadencia, cooldown do dash e os efeitos de melhoria moram la, porque sao
// exatamente o que as cartas de nivel mexem. Como a heranca e publica, o resto


// Porta UNICA do dano no player: o dash e a carencia pos-golpe so precisam
// ligar o invulnerableTimer, e tudo que machuca e barrado aqui de graca.
void damagePlayer(int rawDamage) {
    if (player.invulnerableTimer > 0.0f)
        return;

    // A defesa corta uma PORCENTAGEM do dano, truncando para baixo (assim o
    // upgrade nunca arredonda o dano pra cima) e nunca deixando valer menos que 1.
    int damage = (int)(rawDamage * (1.0f - player.defense / 100.0f));
    if (damage < 1)
        damage = 1;

    // IMORTALIDADE DO MODO DEBUG (F1). So a subtracao da vida e que nao
    // acontece: o pisca vermelho e a invulnerabilidade curta continuam, para o
    // golpe ainda APARECER na tela. "Mecanicamente imortal" e nao "imune ao
    // dano" - da para ver quem bateu e quando, que e o que se quer enxergar
    // com o debug ligado.
    //
    // Esta e a porta UNICA do dano no player (nenhum outro lugar do projeto
    // subtrai player.healthPoints), entao a trava aqui cobre tudo: inimigo,
    // chefe, o que vier depois. A morte fica inalcancavel por consequencia, e
    // nenhuma carga de SEGUNDA CHANCE e gasta a toa.
    if (!GAME.debugModeON)
        player.healthPoints -= damage;

    player.invulnerableTimer = player.hitInvulnerability;
    player.hitFlashTimer = player.hitFlashTime;
}

// Porta unica do dano em inimigo vindo dos PODERES. Tira vida e acende as duas
// reacoes (o pisca vermelho de quem nao tem planilha de dano e a planilha de
// quem tem). A morte em si nao e tratada aqui de proposito: quem cuida disso e
// o laco de limpeza, que ja sabe contar morte, largar ouro e xp e disparar o
// estilhaco - um caminho so para morrer, venha o golpe de onde vier.
// O default de fromShrapnel esta declarado no combat.h: repetir aqui e erro.
void damageEnemyFromPower(Enemy& enemy, int damage, bool fromShrapnel) {
    if (damage < 1)
        damage = 1;

    enemy.lastHitWasShrapnel = fromShrapnel;
    enemy.healthPoints -= damage;
    enemy.hitFlashTimer = enemyHitFlashTime;
    enemy.hitAnimTimer = enemyHitAnimTime;
}

// Dano de poder a partir de uma fatia do ataque do player. Piso de 1 para que
// nenhum poder chegue a causar zero, por menor que seja a fatia.
int powerDamage(float scale) {
    // MAGICO, e nao fisico: e isto que separa as duas builds. Investir em tiro
    // deixou de melhorar os poderes de graca.
    const int damage = (int)(player.magicPower * scale);
    return damage < 1 ? 1 : damage;
}

// Declarado aqui porque o cashOutRun grava assim que fecha a conta, e a

// na parede. Quem chama simplesmente tenta de novo no ciclo seguinte, em vez de
// insistir aqui e travar o frame.
bool spawnHealthOrb(RunProgress& run) {
    if ((int)run.healthOrbs.size() >= healthOrbMaxActive)
        return false;

    uniform_real_distribution<float> ranAngle(0.0f, 2.0f * PI);
    uniform_real_distribution<float> ranRadius(enemySpawnRingMin, enemySpawnRingMax);

    // Caixa pequena so para o teste de parede: o orbe nao colide com nada, mas
    // tambem nao pode nascer dentro de uma arvore ou dentro do lago.
    Collider probe;
    probe.size = { 20.0f, 20.0f };
    probe.offset = { 0.0f, 0.0f };

    const int maxAttempts = 40;

    for (int attempt = 0; attempt < maxAttempts; attempt++) {
        const float angle = ranAngle(gen);
        const float radius = ranRadius(gen);

        const Vector2 spot = {
            player.body.position.x + cosf(angle) * radius,
            player.body.position.y + sinf(angle) * radius
        };

        if (hitsWall(spot, probe))
            continue;

        HealthOrb orb;
        orb.position = spot;
        orb.timeLeft = healthOrbLifetime;

        run.healthOrbs.push_back(orb);
        return true;
    }

    return false;
}

// Gera os inimigos na volta do personagem.
// A composicao sai do MESMO sorteio do respawn (rollNormalEnemy), e por isso o
// inicio da run nao precisa de nenhum caso especial: como o contador de mortes
// acabou de ser zerado, a curva do lobo devolve zero e ele nao aparece, a do

// Nao vale para a regeneracao passiva nem para o vampirismo: a primeira cura
// um pouquinho todo frame e deixaria o brilho aceso o tempo todo, e o segundo
// cura a cada inimigo morto, o que no meio de uma horda daria na mesma.
void healPlayer(int amount) {
    if (amount <= 0 || player.healthPoints <= 0)
        return;   // nao ressuscita quem ja morreu

    player.healthPoints += amount;

    if (player.healthPoints > player.maxHealthPoints)
        player.healthPoints = player.maxHealthPoints;

    player.healEffectPlaying = true;
    player.healEffectFrame = 0;
    player.healEffectTimer = 0.0f;
}

// Vista do mapa para o A*. Aponta direto para o vetor de tiles, sem copia.
// Tudo que nao e FLOOR bloqueia, e isso ja inclui arvore, pedra e lago, porque

// ---- O BRILHO DA CURA ----
// Ver o combat.h: por que o contador esta aqui e nao no effects.cpp.
void updateHealGlow() {
    // Toca uma vez e para. Em tempo real, como o de level up, e sem travar
    // nada: e so um aviso visual de que a vida subiu.
    if (player.healEffectPlaying) {
        player.healEffectTimer += GetFrameTime();

        if (player.healEffectTimer >= healEffectFrameDuration) {
            player.healEffectTimer -= healEffectFrameDuration;
            player.healEffectFrame++;

            if (player.healEffectFrame >= effectsSprites.healSparkleFrames) {
                player.healEffectPlaying = false;
                player.healEffectFrame = 0;
            }
        }
    }
}
