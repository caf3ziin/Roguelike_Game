// ---------------------------------------------------------------------------
// IMPRESSAO DIGITAL DO COMPORTAMENTO
// ---------------------------------------------------------------------------
// Serve a uma coisa so: provar que uma refatoracao que SO MOVE codigo nao
// mudou nada. Nao da para rodar o jogo aqui (nao ha janela nem GPU), entao
// compilar nao e prova suficiente - codigo movido errado compila igual.
//
// Como se usa:
//   1. antes de mexer, linkar isto contra o codigo ANTIGO e gravar a saida;
//   2. refatorar;
//   3. linkar contra o codigo NOVO e comparar as duas saidas - o diff tem que
//      ser vazio, byte a byte.
//
// Por isso tudo aqui e deterministico: o mt19937 e sempre semeado com o mesmo
// numero antes de cada bloco, e os dubles de raylib devolvem valor fixo.
// Qualquer numero que mude de execucao para execucao estragaria a comparacao.
//
// Este arquivo nao sabe de refatoracao nenhuma: ele chama as funcoes pelo nome
// e deixa o linker achar onde elas moraram. E isso que faz ele servir dos dois
// lados.
#include <cstdio>
#include <cmath>
#include <cstdarg>

#include "fingerprintTarget.h"

static unsigned long long hashAcumulado = 1469598103934665603ull;

// Hash de tudo que foi impresso, para um diff longo virar um numero so no fim.
static void alimentaHash(const char* texto) {
    for (const char* p = texto; *p; p++) {
        hashAcumulado ^= (unsigned char)*p;
        hashAcumulado *= 1099511628211ull;
    }
}

static void linha(const char* formato, ...) {
    char buffer[512];
    va_list args;
    va_start(args, formato);
    vsnprintf(buffer, sizeof(buffer), formato, args);
    va_end(args);

    fputs(buffer, stdout);
    fputc('\n', stdout);
    alimentaHash(buffer);
}

// Arredonda antes de imprimir: float tem ruido no ultimo bit, e um ruido que
// nao e culpa da refatoracao estragaria a comparacao.
static double arredonda(double valor, int casas) {
    double escala = 1.0;
    for (int i = 0; i < casas; i++) escala *= 10.0;
    const double arredondado = (double)llround(valor * escala) / escala;
    return arredondado == 0.0 ? 0.0 : arredondado;   // mata o -0,0
}

// ---------------------------------------------------------------------------
int main() {
    linha("### IMPRESSAO DIGITAL ###");

    // ---------------- MAPA E COLISAO ----------------
    linha("");
    linha("-- mapa e colisao --");
    linha("tamanho do mapa: %d x %d tiles de %d px",
          GameStructure::MAP_W, GameStructure::MAP_H, GameStructure::TILE);
    linha("tiles alocados: %d", (int)tiles.size());

    // Um mapa conhecido, montado na mao: paredes na borda e um bloco no meio.
    for (int y = 0; y < GameStructure::MAP_H; y++)
        for (int x = 0; x < GameStructure::MAP_W; x++)
            tileAt(x, y) = (x == 0 || y == 0 ||
                            x == GameStructure::MAP_W - 1 ||
                            y == GameStructure::MAP_H - 1 ||
                            (x >= 40 && x <= 44 && y >= 40 && y <= 44))
                           ? WALL : FLOOR;

    linha("isWall em pontos escolhidos:");
    const float pontos[][2] = {
        { 0.0f, 0.0f }, { 16.0f, 16.0f }, { 100.0f, 100.0f },
        { 1300.0f, 1300.0f }, { 1312.0f, 1312.0f }, { 1440.0f, 1440.0f },
        { 1430.0f, 1290.0f }, { -5.0f, 100.0f }, { 99999.0f, 100.0f },
        { 2000.0f, 2000.0f }, { 1280.0f, 1280.0f },
    };
    for (const auto& p : pontos)
        linha("  (%8.1f, %8.1f) -> %d", p[0], p[1], isWall(p[0], p[1]) ? 1 : 0);

    linha("getHitbox:");
    const Collider colliders[] = {
        { { 24.0f, 16.0f }, {  0.0f, 24.0f } },
        { { 40.0f, 60.0f }, {  0.0f, -10.0f } },
        { { 18.0f, 18.0f }, {  5.0f,  5.0f } },
    };
    for (const auto& c : colliders) {
        const Rectangle r = getHitbox({ 500.0f, 700.0f }, c);
        linha("  tam=(%.1f,%.1f) off=(%.1f,%.1f) -> x=%.1f y=%.1f w=%.1f h=%.1f",
              c.size.x, c.size.y, c.offset.x, c.offset.y,
              r.x, r.y, r.width, r.height);
    }

    linha("hitsWall:");
    for (const auto& p : pontos)
        linha("  (%8.1f, %8.1f) -> %d", p[0], p[1],
              hitsWall({ p[0], p[1] }, colliders[0]) ? 1 : 0);

    linha("moveWithCollision (deslizando numa parede):");
    const float deltas[][2] = {
        { 10.0f, 0.0f }, { 0.0f, 10.0f }, { 10.0f, 10.0f },
        { -10.0f, -10.0f }, { 200.0f, 0.0f }, { 0.0f, -200.0f },
    };
    const float origens[][2] = {
        { 1280.0f, 1340.0f }, { 1340.0f, 1280.0f }, { 600.0f, 600.0f },
    };
    for (const auto& o : origens)
        for (const auto& d : deltas) {
            const Vector2 fim = moveWithCollision({ o[0], o[1] },
                                                  { d[0], d[1] }, colliders[0]);
            linha("  de (%.0f,%.0f) + (%.0f,%.0f) -> (%.2f, %.2f)",
                  o[0], o[1], d[0], d[1],
                  arredonda(fim.x, 2), arredonda(fim.y, 2));
        }

    // ---------------- INIMIGOS ----------------
    linha("");
    linha("-- inimigos: perfil de ataque e tempo de morte --");
    for (int t = 0; t < 6; t++) {
        const EnemyAttackProfile p = getAttackProfile((EnemyType)t);
        linha("  tipo %d: gatilho=%.1f golpe=%.1f salta=%d windup=%.3f "
              "velSalto=%.1f salto=%.3f recupera=%.3f quadroSalto=%d "
              "quadroGolpe=%d morte=%.3f",
              t, arredonda(p.triggerRange, 1), arredonda(p.hitRange, 1),
              p.leaps ? 1 : 0, arredonda(p.windUpTime, 3),
              arredonda(p.leapSpeed, 1), arredonda(p.leapTime, 3),
              arredonda(p.recoverTime, 3), p.leapStartFrame, p.hitFrame,
              arredonda(getEnemyDeathHoldTime((EnemyType)t), 3));
    }

    linha("");
    linha("-- createEnemy em cada dificuldade (semente fixa) --");
    for (int d = 0; d < DIFFICULTY_COUNT; d++) {
        GAME.difficulty = (Difficulty)d;
        GAME.victoryLaps = 0;
        GAME.normalEnemiesKilled = 0;
        GAME.run.elapsed = 0.0f;
        player.body.position = { 2500.0f, 2500.0f };

        for (int t = 0; t < 6; t++) {
            gen.seed(12345u + (unsigned)t);
            SetRandomSeed(777u);

            const Enemy e = createEnemy((EnemyType)t);
            linha("  dif=%d tipo=%d vida=%d vel=%.3f poder=%d alcance=%d "
                  "estado=%d pos=(%.1f,%.1f) dist=%.1f",
                  d, t, e.healthPoints, arredonda(e.body.speed, 3),
                  e.powerPoints, e.attackRange, (int)e.enemyState,
                  arredonda(e.body.position.x, 1), arredonda(e.body.position.y, 1),
                  arredonda(Vector2Distance(e.body.position,
                                            player.body.position), 1));
        }
    }

    linha("");
    linha("-- escalada da run: vida do inimigo ao longo do tempo --");
    GAME.difficulty = DIFFICULTY_NORMAL;
    for (int mortes : { 0, 50, 100, 200, 300, 600 }) {
        GAME.normalEnemiesKilled = mortes;
        GAME.run.elapsed = (float)mortes * 1.4f;
        gen.seed(999u);
        SetRandomSeed(999u);
        const Enemy e = createEnemy(ZOMBIE);
        linha("  %4d mortes -> vida %d, vel %.3f", mortes, e.healthPoints,
              arredonda(e.body.speed, 3));
    }

    linha("");
    linha("-- populacao: spawn em leva e contagem --");
    for (int d = 0; d < DIFFICULTY_COUNT; d++) {
        GAME.difficulty = (Difficulty)d;
        GAME.normalEnemiesKilled = 0;
        GAME.run.elapsed = 0.0f;

        vector<Enemy> horda;
        gen.seed(4242u);
        SetRandomSeed(4242u);

        const int alvo = enemyTargetPopulation(DIFFICULTIES[d], 0, 0.0f);
        const int nasceram = spawnNormalEnemies(horda, alvo, alvo);

        linha("  dif=%d alvo=%d nasceram=%d vivos=%d",
              d, alvo, nasceram, countLivingEnemies(horda));

        // Todos tem de nascer fora da tela: e invariante do spawn em anel.
        int dentroDaTela = 0;
        for (const Enemy& e : horda) {
            const float dx = fabsf(e.body.position.x - player.body.position.x);
            const float dy = fabsf(e.body.position.y - player.body.position.y);
            if (dx < 640.0f && dy < 360.0f) dentroDaTela++;
        }
        linha("  dif=%d nasceram dentro da tela: %d (tem de ser 0)",
              d, dentroDaTela);
    }

    // ---------------- DANO, CURA, OURO ----------------
    linha("");
    linha("-- dano no player (defesa e piso de 1) --");
    for (int defesa : { 0, 10, 25, 50, 90, 100, 150 }) {
        player.defense = defesa;
        player.maxHealthPoints = 1000;
        player.healthPoints = 1000;
        player.invulnerableTimer = 0.0f;

        for (int bruto : { 1, 5, 20, 100 }) {
            player.healthPoints = 1000;
            player.invulnerableTimer = 0.0f;
            damagePlayer(bruto);
            linha("  defesa=%3d bruto=%3d -> perdeu %d", defesa, bruto,
                  1000 - player.healthPoints);
        }
    }
    player.defense = 0;

    linha("");
    linha("-- cura (nunca passa do maximo) --");
    player.maxHealthPoints = 100;
    for (int inicio : { 1, 50, 95, 100 })
        for (int cura : { 1, 10, 50, 200 }) {
            player.healthPoints = inicio;
            healPlayer(cura);
            linha("  %3d + %3d -> %d", inicio, cura, player.healthPoints);
        }

    linha("");
    linha("-- dano dos poderes --");
    for (int magia : { 1, 10, 35, 100 }) {
        player.magicPower = magia;
        for (float escala : { 0.1f, 0.35f, 0.7f, 1.4f })
            linha("  magia=%3d escala=%.2f -> %d", magia, escala,
                  powerDamage(escala));
    }
    player.magicPower = 10;

    linha("");
    linha("-- machado e investida (escalam com o fisico) --");
    for (int fisico : { 10, 20, 40, 80 }) {
        player.attackPower = fisico;
        for (int cartas = 0; cartas <= 3; cartas++) {
            player.dashDamage = cartas * 25;
            linha("  fisico=%2d cartas=%d -> machado %d, investida %d",
                  fisico, cartas, axeDamage(player), dashHitDamage(player));
        }
    }
    player.attackPower = 10;
    player.dashDamage = 0;

    linha("");
    linha("-- rampa do ouro --");
    for (int d = 0; d < DIFFICULTY_COUNT; d++) {
        GAME.difficulty = (Difficulty)d;
        for (int chefes : { 0, 1, 3 }) {
            GAME.bossesKilled = chefes;
            for (int mortes : { 0, 25, 50, 100, 300 }) {
                GAME.killsSinceBank = mortes;
                linha("  dif=%d chefes=%d mortes=%3d -> %.4f",
                      d, chefes, mortes, arredonda(currentGoldKeepRatio(), 4));
            }
        }
    }
    GAME.bossesKilled = 0;
    GAME.difficulty = DIFFICULTY_NORMAL;

    // ---------------- LEITURA DE SAVE ----------------
    linha("");
    linha("-- leitura de chave em texto de save --");
    const char* saveExemplo =
        "gold=1234\nattackLevel=3\ndefenseLevel=0\nmagicLevel=\n"
        "arcaneLevel=6\nquebrado\nvazio=abc\ngoldNegativo=-50\n";
    const char* chaves[] = { "gold", "attackLevel", "defenseLevel", "magicLevel",
                             "arcaneLevel", "naoExiste", "vazio",
                             "goldNegativo", "quebrado" };
    for (const char* chave : chaves)
        linha("  %-14s -> %d", chave, readSavedInt(saveExemplo, chave, -999));

    // ---------------- PATHFINDING ----------------
    linha("");
    linha("-- grade de pathfinding e linha de visada --");
    const PathfindingGrid grade = getPathfindingGrid();
    linha("  grade: %d x %d, tile %.1f", grade.width, grade.height, grade.tileSize);

    const float visadas[][4] = {
        {  600.0f,  600.0f,  700.0f,  700.0f },
        { 1200.0f, 1300.0f, 1500.0f, 1300.0f },   // atravessa o bloco de parede
        { 1280.0f, 1280.0f, 1280.0f, 1500.0f },
        {  100.0f,  100.0f, 2000.0f, 2000.0f },
        { 1300.0f, 1250.0f, 1300.0f, 1500.0f },
    };
    for (const auto& v : visadas)
        linha("  (%.0f,%.0f)->(%.0f,%.0f) visada=%d", v[0], v[1], v[2], v[3],
              hasLineOfSight(grade, { v[0], v[1] }, { v[2], v[3] }) ? 1 : 0);

    linha("");
    linha("-- caminho de A* em pontos fixos --");
    for (const auto& v : visadas) {
        vector<Vector2> caminho;
        const PathfindingResult r = findPath(grade, { v[0], v[1] },
                                             { v[2], v[3] }, caminho,
                                             enemyPathNodeBudget);
        linha("  (%.0f,%.0f)->(%.0f,%.0f) achou=%d passos=%d nos=%d",
              v[0], v[1], v[2], v[3], r.found ? 1 : 0, r.steps, r.nodesVisited);

        for (int i = 0; i < (int)caminho.size() && i < 4; i++)
            linha("    passo %d: (%.2f, %.2f)", i,
                  arredonda(caminho[i].x, 2), arredonda(caminho[i].y, 2));
    }

    // ---------------- SPRITES ----------------
    // Carrega as folhas de verdade: sem isto, a geometria abaixo seria a de
    // fabrica, e justamente as ancoras medidas na mao (que custaram caro) nao
    // estariam cobertas. Os dubles de raylib devolvem textura fixa, entao o
    // numero sai igual em toda execucao.
    loadGameSprites();

    linha("");
    linha("-- quadros das animacoes do player --");
    for (int skin = 0; skin < 3; skin++) {
        player.skin = (PlayerSkin)skin;
        for (int anim = 0; anim < 4; anim++) {
            player.animation = (PlayerAnimation)anim;
            linha("  skin=%d anim=%d -> %d quadros", skin, anim,
                  getPlayerFrameCount());
        }
    }
    player.skin = KITSUNE;

    linha("");
    linha("-- geometria por animacao de cada inimigo --");
    for (int t = 0; t < 6; t++) {
        const EnemySprites& s = getEnemySprites((EnemyType)t);
        linha("  tipo %d: escala=%.2f chao=%.1f anim=%.3f", t,
              arredonda(s.drawScale, 2), arredonda(s.groundOffset, 1),
              arredonda(s.animDuration, 3));
        const SpriteFrame geo[] = { s.idleGeometry, s.walkGeometry,
                                    s.attackGeometry, s.deadGeometry,
                                    s.hitGeometry };
        for (int g = 0; g < 5; g++)
            linha("    geo %d: %.1fx%.1f ancora (%.1f, %.1f)", g,
                  geo[g].width, geo[g].height, geo[g].anchorX, geo[g].anchorY);
    }

    linha("");
    linha("### FIM - hash %016llx ###", hashAcumulado);
    return 0;
}
