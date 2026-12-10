// Implementacao de enemies.h - ver a documentacao dele.

#include "enemies.h"
#include "gameState.h"
#include "worldCollision.h"
#include "sprites.h"
#include "combat.h"
#include "tuning.h"
#include "powersRuntime.h"

using namespace std;

// Buscas de A* feitas NESTE frame. Zerada no inicio de cada frame pelo laco
// principal; o teto e maxPathSearchesPerFrame. Declarada no gameTypes.h.
int pathSearchesThisFrame = 0;

// Contador de identidades. So cresce, nunca reaproveita: um id solto numa bala
// no ar jamais volta a bater com um inimigo novo.
unsigned int nextEnemyId = 1;

Enemy createEnemy(EnemyType type) {
    Enemy enemy;
    enemy.id = nextEnemyId++;
    enemy.type = type;

    switch (type) {
        case MINOTAUR_1:
            enemy.body.speed = 1.6f;
            enemy.healthPoints = 500;
            enemy.powerPoints = 15;
            break;

        case MINOTAUR_2:
            enemy.body.speed = 1.8f;
            enemy.healthPoints = 900;
            enemy.powerPoints = 20;
            break;

        case MINOTAUR_3:
            enemy.body.speed = 2.0f;
            enemy.healthPoints = 1400;
            enemy.powerPoints = 25;
            break;

        case WOLF:
            enemy.body.speed = 3.5f;   // bem mais rapido que o zumbi
            enemy.healthPoints = 25;   // em compensacao, morre facil
            enemy.powerPoints = 8;
            break;

        case SKELETON:
            // O inimigo de horda: anda bem mais que o zumbi (2,0) sem chegar no
            // lobo (3,5), e ainda fica abaixo do player (3,8), entao da para
            // fugir correndo - so que por pouco, e so de um de cada vez.
            enemy.body.speed = 2.9f;
            enemy.healthPoints = 10;   // 1 tiro no dano base (10)
            enemy.powerPoints = 4;     // o perigo dele e a quantidade
            break;

        case ZOMBIE:
        default:
            enemy.body.speed = 2.0f;
            enemy.healthPoints = 20;   // 2 tiros no dano base (10)
            enemy.powerPoints = 5;
            break;
    }

    // ---- DIFICULDADE ----
    // Vale para TODO inimigo, chefe incluso, e e o PRIMEIRO modificador: ela
    // desloca a base, e o escalonamento da run vem depois, em cima do valor ja
    // deslocado. O dano fica de fora de proposito (veja runProgression.h).
    const DifficultySettings& rules = DIFFICULTIES[GAME.difficulty];

    enemy.healthPoints = (int)(enemy.healthPoints * rules.enemyHealthScale);
    if (enemy.healthPoints < 1)
        enemy.healthPoints = 1;

    enemy.body.speed *= rules.enemySpeedScale;

    // O teto so pega inimigo normal: o chefe anda devagar e nunca chega perto
    // dele, e mesmo que chegasse, fugir de chefe nao e o plano.
    if (enemy.body.speed > enemySpeedCap)
        enemy.body.speed = enemySpeedCap;

    // ---- APERTO DE DEPOIS DA VITORIA ----
    // Vem por ULTIMO e passa por cima do teto normal de velocidade: ali o teto
    // garantia que sempre desse para fugir, e aqui perder essa saida e o
    // objetivo. Mexe em velocidade e dano, nunca em vida.
    if (GAME.victoryLaps > 0) {
        const float lateScale = postVictoryScale(GAME.victoryElapsed);

        enemy.body.speed *= lateScale;

        if (enemy.body.speed > postVictorySpeedCap)
            enemy.body.speed = postVictorySpeedCap;

        enemy.powerPoints = (int)(enemy.powerPoints * lateScale);

        if (enemy.powerPoints < 1)
            enemy.powerPoints = 1;
    }

    // Inimigo normal nasce mais forte conforme a run avanca. O chefe fica de
    // fora: ele ja nasce grande e em marcos fixos, escalar os dois dobraria a
    // curva. Aplicado AQUI, no nascimento - quem ja esta no mapa nao muda.
    const bool isBoss =
        type == MINOTAUR_1 || type == MINOTAUR_2 || type == MINOTAUR_3;

    if (!isBoss) {
        const float scale = enemyStatScale(GAME.normalEnemiesKilled, GAME.run.elapsed);

        enemy.healthPoints = (int)(enemy.healthPoints * scale);
        enemy.powerPoints  = (int)(enemy.powerPoints  * scale);

        if (enemy.powerPoints < 1)
            enemy.powerPoints = 1;
    }

    uniform_int_distribution<int> ranHeight(0, GAME.MAP_H * GAME.TILE - 40);
    uniform_int_distribution<int> ranWidth(0, GAME.MAP_W * GAME.TILE - 40);

    // Sorteio do anel: um angulo qualquer e uma distancia entre o minimo e o
    // maximo. O minimo e maior que a metade da diagonal da tela, entao o ponto
    // cai sempre fora do que o player enxerga.
    uniform_real_distribution<float> ranAngle(0.0f, 2.0f * PI);
    uniform_real_distribution<float> ranRadius(enemySpawnRingMin, enemySpawnRingMax);

    // o collider vem antes da posicao porque o teste de parede usa ele
    enemy.body.collider.offset = { 0, 25 };

    if (type == ZOMBIE)
        enemy.body.collider.size = { 20, 50 };
    else if (type == WOLF)
        enemy.body.collider.size = { 44, 30 };   // baixo e comprido
    else if (type == SKELETON) {
        // Menor que o zumbi, e levantado um pouco para acompanhar o desenho:
        // o esqueleto ocupa uns 45px de altura na tela, contra os ~50 do zumbi.
        enemy.body.collider.size = { 22, 44 };
        enemy.body.collider.offset = { 0, 26 };
    }
    else
        enemy.body.collider.size = { 34, 64 };

    // Procura um lugar no anel, dentro do mundo e fora de arvore/pedra/lago.
    // O limite de tentativas evita laco infinito se o mapa estiver cheio.
    const int maxSpawnAttempts = 60;
    bool placed = false;

    for (int attempt = 0; attempt < maxSpawnAttempts && !placed; attempt++) {
        const float angle = ranAngle(gen);
        const float radius = ranRadius(gen);

        enemy.body.position = {
            player.body.position.x + cosf(angle) * radius,
            player.body.position.y + sinf(angle) * radius
        };

        // hitsWall ja barra quem cai fora da borda do mundo, entao um ponto do
        // anel que caia no mar fora do mapa e descartado junto com os que caem
        // em cima de prop. Perto da borda isso derruba varias tentativas, e e
        // por isso que sao 60 e nao 10.
        if (!hitsWall(enemy.body.position, enemy.body.collider))
            placed = true;
    }

    // Plano B: o player encurralado num canto pode nao ter anel livre nenhum.
    // Melhor nascer longe, em qualquer lugar valido do mapa, do que nascer
    // dentro de uma pedra ou em cima do player.
    if (!placed) {
        for (int attempt = 0; attempt < maxSpawnAttempts; attempt++) {
            enemy.body.position = {
                (float)ranWidth(gen),
                (float)ranHeight(gen)
            };

            if (Vector2Distance(enemy.body.position, player.body.position) >=
                    enemySpawnRingMin &&
                !hitsWall(enemy.body.position, enemy.body.collider))
                break;
        }
    }

    return enemy;
}



EnemyAttackProfile getAttackProfile(EnemyType type) {
    switch (type) {
        case WOLF:
            return EnemyAttackProfile{
                .triggerRange = 170.0f,   // comeca a freada de longe
                .hitRange = 34.0f,
                .leaps = true,
                .windUpTime = 0.35f,
                .leapSpeed = 620.0f,
                .leapTime = 0.30f,
                .recoverTime = 0.45f,
                .leapStartFrame = 6,
                .hitFrame = 0
            };

        case SKELETON:
            // Bate parado como o zumbi, so que com arma: alcanca um pouco mais
            // longe, e o golpe sai no quadro 7, que e onde a lamina varre. Os
            // quadros anteriores sao a armada - da para ver o golpe vindo e
            // sair de perto a tempo.
            return EnemyAttackProfile{
                .triggerRange = 34.0f,
                .hitRange = 34.0f,
                .leaps = false,
                .windUpTime = 0.0f,
                .leapSpeed = 0.0f,
                .leapTime = 0.0f,
                .recoverTime = 0.20f,
                .leapStartFrame = 0,
                .hitFrame = 7
            };

        default:
            return EnemyAttackProfile{
                .triggerRange = 28.0f,
                .hitRange = 28.0f,
                .leaps = false,
                .windUpTime = 0.0f,
                .leapSpeed = 0.0f,
                .leapTime = 0.0f,
                .recoverTime = 0.20f,
                .leapStartFrame = 0,
                .hitFrame = 2
            };
    }
}

// Quanto tempo o corpo fica no chao antes de sumir do vetor.
// Quem tem planilha de morte propria fica caido um bom tempo; o lobo, que por
// enquanto so desvanece, sai rapido - senao fica um corpo invisivel ocupando
// lugar por varios segundos.
float getEnemyDeathHoldTime(EnemyType type) {
    return (type == WOLF) ? 0.6f : 5.0f;
}


void spawnEnemy(vector<Enemy>& enemies, EnemyType type) {
    enemies.push_back(createEnemy(type));
}

// Quantos inimigos NORMAIS estao vivos. O teto de populacao conta so eles: o
// chefe e sempre um so e nao pode ser barrado por causa da horda.
int countLivingEnemies(const vector<Enemy>& enemies) {
    int alive = 0;

    for (const Enemy& enemy : enemies)
        if (enemy.enemyState != EnemyState::DYING)
            alive++;

    return alive;
}

// Solta `amount` inimigos no anel, respeitando o teto de populacao. Devolve
// quantos realmente nasceram.
// O limit e o teto de inimigos vivos que esta chamada respeita. Quem chama
// passa a populacao-alvo da dificuldade; o default existe para o spawn inicial,
// que ja nasce no tamanho do alvo e nao tem o que limitar.
// O default de limit esta declarado no enemies.h.
int spawnNormalEnemies(vector<Enemy>& enemies, int amount, int limit) {
    // O teto tecnico vale sempre, mesmo que o alvo peca mais.
    if (limit > enemyPopulationCap)
        limit = enemyPopulationCap;

    // Conta uma vez so e vai somando: recontar a cada nascimento seria varrer
    // o vetor inteiro de novo para cada inimigo da leva.
    int alive = countLivingEnemies(enemies);
    int spawned = 0;

    uniform_real_distribution<float> ranType(0.0f, 1.0f);

    for (int i = 0; i < amount && alive < limit; i++) {
        enemies.push_back(
            createEnemy(rollNormalEnemy(GAME.normalEnemiesKilled, ranType(gen))));
        alive++;
        spawned++;
    }

    return spawned;
}

// Larga um orbe de vida no anel, sempre FORA da tela. Devolve false quando nao

// esqueleto devolve a fatia inicial dele, e o resto sai zumbi.
void createEnemies(vector<Enemy> &enemies, int enemiesAmount){
    spawnNormalEnemies(enemies, enemiesAmount);
}

// Move os inimigos em direção ao player de acordo com sua posição (x, y)
// OBS: o tamanho do vetor é lido com enemies.size() porque inimigos mortos são
// removidos do vetor durante a partida (a quantidade não é mais fixa).
// Cura o player e acende o brilho. Porta unica das curas PONTUAIS (orbe de
// vida e carta CURATIVO): quem cura passa por aqui e ganha o efeito de graca.

// a geracao do mundo carimba os props no grid.
PathfindingGrid getPathfindingGrid() {
    PathfindingGrid grid;
    grid.tiles = tiles.data();
    grid.width = GAME.MAP_W;
    grid.height = GAME.MAP_H;
    grid.tileSize = (float)GAME.TILE;

    return grid;
}

// Para onde este inimigo deve andar para chegar no player.
//
// A regra e: so busca caminho quem precisa. Com o player a vista - o caso
// comum, e de longe o mais frequente - vai reto e nao custa nada. Sem visada
// (uma parede, um lago, um bosque no meio), ai sim entra o A*, que e caro e
// por isso tem cota por frame e prazo de validade.
Vector2 chaseDirection(Enemy& enemy, bool isBoss, float deltaTime) {
    const Vector2 toPlayer =
        Vector2Subtract(player.body.position, enemy.body.position);

    enemy.pathTimer -= deltaTime;

    // O chefe nao colide com prop nenhum (ele nem passa pelo
    // moveWithCollision), entao caminho para ele seria calculo jogado fora.
    if (isBoss) {
        enemy.pathCount = 0;
        return toPlayer;
    }

    const PathfindingGrid grid = getPathfindingGrid();

    if (hasLineOfSight(grid, enemy.body.position, player.body.position)) {
        enemy.pathCount = 0;
        return toPlayer;
    }

    // Quem manda no recalculo e o pathTimer, e so ele. Parece detalhe, mas e o
    // que impede o inimigo sem rota de buscar todo frame: a busca que falha
    // tambem arma o timer, com uma espera maior.
    //
    // O player ter se afastado do destino do caminho antecipa o recalculo -
    // mas so para quem TEM caminho, senao a falha voltaria a tentar sempre.
    const bool goalMoved =
        enemy.pathCount > 0 &&
        Vector2Distance(player.body.position, enemy.pathGoal) >
            enemyPathGoalTolerance;

    if ((enemy.pathTimer <= 0.0f || goalMoved) &&
        pathSearchesThisFrame < maxPathSearchesPerFrame) {
        pathSearchesThisFrame++;

        // Reaproveitado entre as buscas: sem isto seria uma alocacao por
        // inimigo por recalculo.
        static vector<Vector2> foundPath;

        findPath(grid, enemy.body.position, player.body.position,
                 foundPath, enemyPathNodeBudget);

        enemy.pathCount = 0;

        for (const Vector2& point : foundPath) {
            if (enemy.pathCount >= enemyPathCapacity)
                break;

            enemy.pathPoints[enemy.pathCount++] = point;
        }

        enemy.pathIndex = 0;
        enemy.pathGoal = player.body.position;

        // Prazo sorteado em volta do valor base: assim os inimigos nao vencem
        // todos no mesmo frame e nao disputam a cota em bloco.
        uniform_real_distribution<float> ranRefresh(0.8f, 1.2f);

        enemy.pathTimer = (enemy.pathCount > 0 ? enemyPathRefreshTime
                                               : enemyPathFailureDelay)
                        * ranRefresh(gen);
    }

    // Risca os pontos que ele ja alcancou.
    while (enemy.pathIndex < enemy.pathCount &&
           Vector2Distance(enemy.body.position,
                           enemy.pathPoints[enemy.pathIndex]) <
               enemyPathWaypointRadius)
        enemy.pathIndex++;

    if (enemy.pathIndex < enemy.pathCount)
        return Vector2Subtract(enemy.pathPoints[enemy.pathIndex],
                               enemy.body.position);

    // Sem caminho utilizavel: ou a cota do frame acabou, ou a busca nao achou
    // rota nenhuma. Volta ao reto - e o desvio pelo lado, que ja existia,
    // continua valendo como ultima rede quando ele esbarrar.
    return toPlayer;
}

void enemyMovement(vector<Enemy>& enemies, int enemyIndex) {
    Enemy& enemy = enemies[enemyIndex];
    enemy.movedThisFrame = false;

    const bool isBoss =
        enemy.type == MINOTAUR_1 ||
        enemy.type == MINOTAUR_2 ||
        enemy.type == MINOTAUR_3;

    // Lista de permissao: so anda quem esta ROAMING ou SEARCHING.
    // Assim, qualquer estado novo (DYING, etc.) ja nasce parado por padrao.
    if (enemy.enemyState != EnemyState::ROAMING &&
        enemy.enemyState != EnemyState::SEARCHING)
        return;

    const float deltaTime = getWorldDeltaTime();
    Vector2 direction = { 0.0f, 0.0f };

    if (enemy.enemyState == EnemyState::ROAMING && !isBoss) {
        if (enemy.roamingMovementTimer <= 0.0f) {
            uniform_int_distribution<int> ranDirection(0, 3);
            uniform_real_distribution<float> ranDuration(1.0f, 3.0f);

            switch (ranDirection(gen)) {
                case 0: enemy.roamingDirection = {1.0f, 0.0f}; break;
                case 1: enemy.roamingDirection = {-1.0f, 0.0f}; break;
                case 2: enemy.roamingDirection = {0.0f, 1.0f}; break;
                case 3: enemy.roamingDirection = {0.0f, -1.0f}; break;
            }

            enemy.roamingMovementTimer = ranDuration(gen);

            if (enemy.roamingDirection.x != 0.0f)
                enemy.facingLeft = enemy.roamingDirection.x < 0.0f;
        }

        enemy.roamingMovementTimer -= deltaTime;
        direction = enemy.roamingDirection;
    } else if (enemy.enemyState == EnemyState::SEARCHING || isBoss) {
        // Com um desvio em andamento ele anda de lado; senao, segue o caminho
        // (que vira linha reta sempre que o player estiver a vista).
        if (enemy.detourTimer > 0.0f) {
            enemy.detourTimer -= deltaTime;
            direction = enemy.detourDirection;
        } else {
            direction = chaseDirection(enemy, isBoss, deltaTime);
        }

        // Perseguindo, ele encara o PLAYER - e nao o rumo em que esta andando.
        // Contornando uma arvore de lado, continua de olho em quem persegue.
        if (player.body.position.x != enemy.body.position.x)
            enemy.facingLeft = player.body.position.x < enemy.body.position.x;
    }

    if (enemy.enemyState == EnemyState::ROAMING) {
        if (direction.x < 0.0f)
            enemy.facingLeft = true;
        else if (direction.x > 0.0f)
            enemy.facingLeft = false;
    }

    if (Vector2Length(direction) == 0.0f)
        return;

    direction = Vector2Normalize(direction);

    // ---- SEPARACAO: EMPURRAO, E NAO BLOQUEIO ----
    // Antes, um colega perto demais fazia a funcao dar return e o inimigo
    // congelava. Pior: quando dois se travavam ao mesmo tempo, nenhum dos dois
    // saia - A esperando B, B esperando A - e ficavam parados para sempre.
    // Agora a proximidade vira um vetor de repulsao somado ao rumo.
    const float minimumDistance = 30.0f;
    Vector2 push = { 0.0f, 0.0f };

    for (int i = 0; i < (int)enemies.size(); i++) {
        if (i == enemyIndex || enemies[i].enemyState == EnemyState::DYING)
            continue;

        Vector2 away = Vector2Subtract(enemy.body.position, enemies[i].body.position);
        float gap = Vector2Length(away);

        if (gap > 0.01f && gap < minimumDistance)
            push = Vector2Add(push, Vector2Scale(away, (minimumDistance - gap) / gap));
    }

    if (Vector2Length(push) > 0.0f)
        direction = Vector2Normalize(
            Vector2Add(direction, Vector2Scale(Vector2Normalize(push), 0.8f)));

    Vector2 delta = Vector2Scale(direction, enemy.body.speed * 60.0f * deltaTime);
    Vector2 moved;

    if (isBoss) {
        moved = Vector2Add(enemy.body.position, delta);
        moved.x = Clamp(moved.x, 0.0f, (float)GAME.world.Width);
        moved.y = Clamp(moved.y, 0.0f, (float)GAME.world.Height);
    } else {
        moved = moveWithCollision(enemy.body.position, delta, enemy.body.collider);
    }

    bool blocked = (moved.x == enemy.body.position.x && moved.y == enemy.body.position.y);

    if (blocked) {
        enemy.stuckTimer += deltaTime;

        if (enemy.enemyState == EnemyState::ROAMING) {
            // Bateu numa parede vagando sem rumo: sorteia outra direcao agora,
            // em vez de empurrar o obstaculo ate o timer de roaming acabar.
            enemy.roamingMovementTimer = 0.0f;
            enemy.stuckTimer = 0.0f;
        } else if (enemy.stuckTimer >= 0.2f && enemy.detourTimer <= 0.0f) {
            // Preso perseguindo: sai PELO LADO por meio segundo para contornar.
            // O lado e sorteado para que um bando travado na mesma arvore nao
            // va todo junto.
            uniform_int_distribution<int> coin(0, 1);
            float side = coin(gen) ? 1.0f : -1.0f;

            enemy.detourDirection = { -direction.y * side, direction.x * side };
            enemy.detourTimer = 0.5f;
            enemy.stuckTimer = 0.0f;
        }
    } else {
        enemy.stuckTimer = 0.0f;
        enemy.movedThisFrame = true;
    }

    enemy.body.position = moved;
}

// O raio em que o inimigo passa a perseguir, ja com a dificuldade aplicada.
//
// O teto existe porque perseguir alem da distancia de despawn seria perseguir
// alguem que vai evaporar no caminho: os 100 de folga garantem que o inimigo
// que comecou a vir ainda chegue.
//
// Vivia no main(), calculado uma vez por frame. Aqui e recalculado por
// inimigo, o que e a mesma conta com o mesmo resultado (so depende de
// GAME.difficulty, que nao muda no meio do frame) - uma multiplicacao e uma
// leitura de tabela por inimigo nao aparecem em lugar nenhum.
static float chaseRadiusNow() {
    float radius = enemyChaseRadius * DIFFICULTIES[GAME.difficulty].chaseRangeScale;

    if (radius > enemyDespawnRadius - 100.0f)
        radius = enemyDespawnRadius - 100.0f;

    return radius;
}

void updateEnemy(std::vector<Enemy>& enemies, int enemyIndex) {
    Enemy& enemy = enemies[enemyIndex];
    const float chaseRadius    = chaseRadiusNow();
    const float chaseRadiusSqr = chaseRadius * chaseRadius;
    EnemySprites& enemySprites = getEnemySprites(enemy.type);

    // Duracao de quadro deste inimigo JA com a dificuldade. No
    // dificil ela encurta, e com ela encurta a animacao de ataque:
    // o golpe sai antes, entao eles batem com mais frequencia.
    // Calculada aqui, e nao gravada no EnemySprites, porque aquele
    // struct e compartilhado por todos os inimigos do tipo -
    // multiplicar ele seria multiplicar de novo a cada troca de
    // dificuldade, acumulando sem parar.
    const float enemyFrameDuration =
        enemySprites.animDuration *
        DIFFICULTIES[GAME.difficulty].enemyAnimScale;

    // Animacao de andar, de cada inimigo e na contagem de frames
    // da planilha dele. Substitui o contador global, que com
    // planilhas de 8, 10 e 12 frames nunca batia para todos.
    enemy.walkFrameTimer += getWorldDeltaTime();
    if (enemy.walkFrameTimer >= enemyFrameDuration) {
        enemy.walkFrameTimer = 0.0f;
        enemy.walkFrame++;

        if (enemy.walkFrame >= 1000)   // evita crescer sem limite
            enemy.walkFrame = 0;
    }

    switch (enemy.enemyState) {
        case EnemyState::DYING: {
            // Toca a animacao de morte UMA vez e trava no ultimo frame;
            // dali em diante so conta o tempo caido no chao.
            if (enemy.deathFrame < enemySprites.deadFrames - 1) {
                enemy.deathFrameTimer += getWorldDeltaTime();

                if (enemy.deathFrameTimer >= enemyFrameDuration) {
                    enemy.deathFrameTimer = 0.0f;
                    enemy.deathFrame++;
                }
            } else {
                enemy.deathHoldTimer += getWorldDeltaTime();
            }
            break;
        }

        case EnemyState::ATTACKING: {
            const EnemyAttackProfile profile = getAttackProfile(enemy.type);
            const float attackDeltaTime = getWorldDeltaTime();

            // ---- avanco da animacao ----
            // Na derrapada a animacao para no ultimo frame ANTES do
            // bote: o lobo fica agachado segurando a pose ate a hora
            // de saltar, em vez de gastar a animacao toda freando.
            int lastFrame = enemySprites.attackFrames - 1;
            if (profile.leaps && enemy.attackPhase == ATTACK_WINDUP)
                lastFrame = profile.leapStartFrame - 1;

            enemy.attackFrameTimer += attackDeltaTime;

            // A animacao de ATAQUE corre mais rapido que as outras
            // do mesmo inimigo: o golpe sai antes e acertar o
            // player fica mais facil, sem que ele ande acelerado
            // como se estivesse patinando.
            if (enemy.attackFrameTimer >=
                enemyFrameDuration * enemyAttackSpeedUp) {
                enemy.attackFrameTimer = 0.0f;

                if (enemy.attackFrame < lastFrame || !profile.leaps)
                    enemy.attackFrame++;
            }

            // ---- ATAQUE PARADO (zumbi e minotauro) ----
            if (!profile.leaps) {
                if (enemy.attackFrame == profile.hitFrame &&
                    !enemy.attackHasHit && GAME.gameState == PLAYING) {
                    enemy.attackHasHit = true;

                    float distance = Vector2DistanceSqr(
                        enemy.body.position, player.body.position);

                    if (distance <= profile.hitRange * profile.hitRange)
                        damagePlayer(enemy.powerPoints);
                }

                if (enemy.attackFrame >= enemySprites.attackFrames) {
                    enemy.attackFrame = 0;
                    enemy.attackHasHit = false;

                    const bool boss =
                        enemy.type == MINOTAUR_1 ||
                        enemy.type == MINOTAUR_2 ||
                        enemy.type == MINOTAUR_3;
                    enemy.enemyState = boss
                        ? EnemyState::SEARCHING
                        : EnemyState::IDLE;
                    enemy.idleTimer = boss ? 0.0f : enemyAttackIdleTime;
                }
                break;
            }

            // ---- ATAQUE COM BOTE (lobo) ----
            enemy.attackPhaseTimer += attackDeltaTime;

            switch (enemy.attackPhase) {
                case ATTACK_WINDUP: {
                    // A DERRAPADA: ele chega correndo e a velocidade
                    // cai ate zero sem mudar de direcao. E isso que
                    // da a freada nas patas da frente - ele continua
                    // deslizando enquanto ja esta agachando.
                    float t = Clamp(
                        enemy.attackPhaseTimer / profile.windUpTime, 0.0f, 1.0f);
                    float skidSpeed = enemy.attackSpeed * (1.0f - t);

                    enemy.body.position = moveWithCollision(
                        enemy.body.position,
                        Vector2Scale(enemy.attackDirection,
                            skidSpeed * attackDeltaTime),
                        enemy.body.collider);

                    // durante a freada ele ainda acompanha o player
                    // com o olhar, mesmo ja derrapando
                    enemy.facingLeft =
                        player.body.position.x < enemy.body.position.x;

                    if (enemy.attackPhaseTimer >= profile.windUpTime) {
                        enemy.attackPhase = ATTACK_LEAP;
                        enemy.attackPhaseTimer = 0.0f;
                        enemy.attackFrame = profile.leapStartFrame;
                        enemy.attackFrameTimer = 0.0f;
                        enemy.attackSpeed = profile.leapSpeed;
                        enemy.attackHasHit = false;

                        // A direcao do bote e TRAVADA aqui, e so
                        // aqui. Depois disso o lobo nao corrige mais
                        // a rota: e essa janela que deixa o player
                        // desviar, e e o que torna o ataque justo.
                        Vector2 toPlayer = Vector2Subtract(
                            player.body.position, enemy.body.position);

                        if (Vector2Length(toPlayer) > 0.0f)
                            enemy.attackDirection = Vector2Normalize(toPlayer);
                    }
                    break;
                }

                case ATTACK_LEAP: {
                    enemy.body.position = moveWithCollision(
                        enemy.body.position,
                        Vector2Scale(enemy.attackDirection,
                            enemy.attackSpeed * attackDeltaTime),
                        enemy.body.collider);

                    // No bote o dano sai por CONTATO, nao por frame:
                    // quem estiver no caminho leva, e so uma vez.
                    if (!enemy.attackHasHit && GAME.gameState == PLAYING &&
                        CheckCollisionRecs(
                            getHitbox(enemy.body.position, enemy.body.collider),
                            getHitbox(player.body.position, player.body.collider))) {
                        enemy.attackHasHit = true;
                        damagePlayer(enemy.powerPoints);
                    }

                    if (enemy.attackPhaseTimer >= profile.leapTime) {
                        enemy.attackPhase = ATTACK_RECOVER;
                        enemy.attackPhaseTimer = 0.0f;
                    }
                    break;
                }

                case ATTACK_RECOVER: {
                    // parado de proposito: e a janela em que o
                    // player consegue revidar depois de desviar
                    if (enemy.attackPhaseTimer >= profile.recoverTime) {
                        enemy.enemyState = EnemyState::SEARCHING;
                        enemy.attackPhase = ATTACK_WINDUP;
                        enemy.attackFrame = 0;
                        enemy.attackFrameTimer = 0.0f;
                        enemy.attackPhaseTimer = 0.0f;
                        enemy.attackHasHit = false;
                    }
                    break;
                }
            }
            break;
        }

        case EnemyState::IDLE: {
            enemy.idleTimer -= getWorldDeltaTime();

            if (enemy.idleTimer <= 0.0f)
                enemy.enemyState = EnemyState::SEARCHING;
            break;
        }

        case EnemyState::ROAMING:
        case EnemyState::SEARCHING: {
            // distância do inimigo até o player (é melhor calcular com "Vector2DistanceSqr" pq não usa de raiz quadrada - e raiz quadrada pesa bastante)
            // porém daí a distância é calculada ao quadrado
            float distance = Vector2DistanceSqr(enemy.body.position, player.body.position);

            // e portanto é importante lembrar de calcular o quadrado da distância que se deseja comparar:
            const EnemyAttackProfile profile = getAttackProfile(enemy.type);

            if (distance <= profile.triggerRange * profile.triggerRange) {
                enemy.enemyState = EnemyState::ATTACKING;
                enemy.attackPhase = ATTACK_WINDUP;
                enemy.attackFrame = 0;
                enemy.attackFrameTimer = 0.0f;
                enemy.attackPhaseTimer = 0.0f;
                enemy.attackHasHit = false;

                // Guarda a direcao e a velocidade com que ele vinha
                // correndo: e ela que vai decaindo na derrapada.
                Vector2 toPlayer = Vector2Subtract(
                    player.body.position, enemy.body.position);

                enemy.attackDirection = Vector2Length(toPlayer) > 0.0f
                    ? Vector2Normalize(toPlayer)
                    : Vector2{ 1.0f, 0.0f };
                enemy.attackSpeed = enemy.body.speed * 60.0f;   // px/s da corrida
            } else if (Vector2DistanceSqr(enemy.body.position,
                           player.body.position) <= chaseRadiusSqr) {
                enemy.enemyState = EnemyState::SEARCHING;
            } else {
                enemy.enemyState = EnemyState::ROAMING;
            }
            break;
        }
    }

    enemyMovement(enemies, enemyIndex);
}

void updateEnemyLifecycle(XpOrbMode xpOrbMode) {
    int normalEnemiesKilledThisFrame = 0;

    // Inimigo sem vida entra em DYING (perde a hitbox e para de agir);
    // so sai do vetor depois da animacao + o tempo caido no chao.
    for (int i = (int)GAME.enemies.size() - 1; i >= 0; i--) {
        Enemy& enemy = GAME.enemies[i];

        enemy.hitFlashTimer =
            fmaxf(0.0f, enemy.hitFlashTimer - getWorldDeltaTime());

        enemy.hitAnimTimer =
            fmaxf(0.0f, enemy.hitAnimTimer - getWorldDeltaTime());

        if (enemy.healthPoints <= 0 && enemy.enemyState != EnemyState::DYING) {
            enemy.enemyState = EnemyState::DYING;
            enemy.deathFrame = 0;
            enemy.deathFrameTimer = 0.0f;
            enemy.deathHoldTimer = 0.0f;
            enemy.body.collider.size = { 0.0f, 0.0f };   // sem hitbox a partir daqui

            // Todo inimigo normal conta; so o chefe fica de fora.
            const bool killedBoss =
                enemy.type == MINOTAUR_1 ||
                enemy.type == MINOTAUR_2 ||
                enemy.type == MINOTAUR_3;

            if (killedBoss) {
                GAME.bossesKilled++;

                // O terceiro nao abre esta tela: ele abre a de vitoria,
                // que ja tem continuar e voltar ao menu.
                if (GAME.bossesKilled < 3)
                    GAME.bossScreenPending = true;
            } else {
                normalEnemiesKilledThisFrame++;
            }

            // ---- ESTILHACO ----
            // Dispara no instante da morte, que e o unico em que ele
            // existe - por isso e chamado daqui e nao do updatePowers,
            // que so adianta relogio. A funcao mora no powersRuntime.cpp,
            // junto do resto dos poderes, e decide sozinha se o poder
            // esta comprado e se as travas deixam.
            fireShrapnel(enemy);

            // So o PRIMEIRO minotauro larga o machado. Antes era um
            // "else" solto, que pegava tudo que nao fosse zumbi - e com
            // a chegada do lobo isso passou a incluir lobo tambem.
            if (enemy.type == MINOTAUR_1 && !GAME.axeDropped) {
                AxeDrop axe;
                axe.position = Vector2Add(enemy.body.position, (Vector2){ 0.0f, 25.0f });
                GAME.axeDrops.push_back(axe);
                GAME.axeDropped = true;
            }

            // Sorteio do drop de ouro. Os dois niveis entram aqui: um na
            // chance, outro na quantidade (ambos em 0 ate o ramo existir).
            uniform_real_distribution<float> ranChance(0.0f, 1.0f);
            float dropChance = goldBaseDropChance +
                player.goldDropLevel * goldDropChancePerLevel;

            if (ranChance(gen) < dropChance) {
                // A dificuldade mexe na QUANTIDADE por drop, nao na
                // chance: no facil larga 1 a 2, no dificil 2 a 4. O
                // piso de 1 evita que o facil chegue a largar zero
                // moeda, que seria um drop que nao vale nada.
                const int goldBonus =
                    DIFFICULTIES[GAME.difficulty].goldValueBonus;

                int goldMin = goldBaseMinValue +
                    player.goldAmountLevel * goldValuePerLevel + goldBonus;
                int goldMax = goldBaseMaxValue +
                    player.goldAmountLevel * goldValuePerLevel + goldBonus;

                if (goldMin < 1) goldMin = 1;
                if (goldMax < goldMin) goldMax = goldMin;

                uniform_int_distribution<int> ranValue(goldMin, goldMax);

                GoldDrop drop;
                // cai nos pes do inimigo, nao no centro do sprite
                drop.position = Vector2Add(enemy.body.position, (Vector2){ 0.0f, 25.0f });
                drop.value = ranValue(gen);
                GAME.goldDrops.push_back(drop);
            }

            // ---------------- DROP DE EXPERIENCIA ----------------
            // Ao contrario do ouro, xp cai de TODO inimigo: e o recurso
            // que move a progressao da run, entao nao pode depender de
            // sorte para aparecer. Quantidade, divisao em orbes e tetos
            // ficam em runProgression.cpp.
            spawnXpOrbs(GAME.run, enemy.type,
                Vector2Add(enemy.body.position, (Vector2){ 0.0f, 25.0f }),
                xpOrbMode, gen);

            // Roubo de vida: cura por inimigo morto, nao por acerto,
            // senao o perfurante multiplicaria a cura num tiro so.
            if (player.lifeSteal > 0 && player.healthPoints > 0) {
                player.healthPoints += player.lifeSteal;

                if (player.healthPoints > player.maxHealthPoints)
                    player.healthPoints = player.maxHealthPoints;
            }
        }

        if (enemy.enemyState == EnemyState::DYING &&
            enemy.deathHoldTimer >= getEnemyDeathHoldTime(enemy.type)) {
            GAME.enemies.erase(GAME.enemies.begin() + i);
            continue;
        }

        // ---- DESPAWN POR DISTANCIA ----
        // Quem ficou muito para tras sai do vetor. Nao conta como
        // morte, nao larga ouro nem xp: ele simplesmente deixou de
        // existir, e some longe o bastante para ninguem ver.
        //
        // Chefe fica de fora: ele aparece em marco fixo e some do
        // gatilho se o player o deixasse para tras correndo.
        const bool despawnableBoss =
            enemy.type == MINOTAUR_1 ||
            enemy.type == MINOTAUR_2 ||
            enemy.type == MINOTAUR_3;

        if (!despawnableBoss &&
            Vector2Distance(enemy.body.position, player.body.position) >
                enemyDespawnRadius) {
            GAME.enemies.erase(GAME.enemies.begin() + i);
        }
    }

    // Ha chefe vivo no mapa? Refeito a cada frame, depois da limpeza
    // (que ja tirou do vetor quem terminou de morrer).
    GAME.bossAlive = false;

    for (const Enemy& enemy : GAME.enemies) {
        const bool boss =
            enemy.type == MINOTAUR_1 ||
            enemy.type == MINOTAUR_2 ||
            enemy.type == MINOTAUR_3;

        if (boss && enemy.enemyState != EnemyState::DYING) {
            GAME.bossAlive = true;
            break;
        }
    }

    // Alvo de populacao deste frame, usado pela reposicao abaixo. Vale
    // para o trecho com chefe vivo tambem: ali as mortes nao contam,
    // mas o relogio da run continua, entao o alvo segue subindo.
    const int killTargetPopulation = enemyTargetPopulation(
        DIFFICULTIES[GAME.difficulty],
        GAME.normalEnemiesKilled, GAME.run.elapsed);

    for (int i = 0; i < normalEnemiesKilledThisFrame; i++) {
        // ---- REPOSICAO PARCIAL ----
        // So uma FRACAO das mortes volta na hora, e nunca acima do
        // alvo. Em 1 por morte (como era) a horda nunca encolhia: cada
        // morte repunha a si mesma, as levas so somavam, e limpar a
        // volta com um poder nao dava alivio porque tudo voltava no
        // mesmo frame. O resto da fracao fica guardado ate fechar um
        // inimigo inteiro.
        GAME.respawnCarry += enemyRespawnPerKill;

        const int respawn = (int)GAME.respawnCarry;

        if (respawn > 0) {
            GAME.respawnCarry -= (float)respawn;
            spawnNormalEnemies(GAME.enemies, respawn, killTargetPopulation);
        }

        // ---- CONTADOR CONGELADO COM CHEFE VIVO ----
        // Com chefe na tela, matar inimigo normal nao soma. Sem isto o
        // player podia fugir do minotauro, matar cem zumbis e estourar
        // o gatilho do proximo chefe - juntando dois (ou tres) de uma
        // vez na tela.
        //
        // A reposicao acima continua valendo: so a CONTAGEM para,
        // senao fugir do chefe esvaziaria o mapa.
        if (GAME.bossAlive)
            continue;

        GAME.normalEnemiesKilled++;
        GAME.killsSinceBank++;   // alimenta a rampa do ouro

        if (GAME.bossesSpawned < 3 &&
            GAME.normalEnemiesKilled == (GAME.bossesSpawned + 1) * 100) {
            EnemyType bossType = (EnemyType)(MINOTAUR_1 + GAME.bossesSpawned);
            spawnEnemy(GAME.enemies, bossType);
            GAME.bossesSpawned++;

            // Ja marca aqui: o chefe nasceu neste instante e as mortes
            // do mesmo frame nao podem continuar contando.
            GAME.bossAlive = true;
        }
    }
}

// ---- AS LEVAS POR TEMPO ----
// Ver o enemies.h: a leva preenche uma fatia do que falta para a
// populacao-alvo, e vem depois do updateRunClocks().
void updateEnemyWaves() {
    // De onde vem a escalada da run: as levas chegam cada vez mais seguidas
    // e com mais inimigos. So em PLAYING, pelo mesmo motivo do relogio -
    // pausado, a horda nao pode engrossar sozinha.
    if (GAME.gameState == PLAYING) {
        GAME.spawnTimer -= getWorldDeltaTime();

        if (GAME.spawnTimer <= 0.0f) {
            // A leva nao tem tamanho proprio: ela preenche uma fatia do que
            // falta para a populacao-alvo da dificuldade. Horda cheia, leva
            // vazia.
            const int target = enemyTargetPopulation(
                DIFFICULTIES[GAME.difficulty],
                GAME.normalEnemiesKilled, GAME.run.elapsed);

            const int missing = target - countLivingEnemies(GAME.enemies);

            spawnNormalEnemies(GAME.enemies, enemyWaveSize(missing), target);

            // Conta o intervalo novo a partir de ZERO, e nao somando no
            // que sobrou: com o intervalo encurtando, um saldo negativo
            // grande (depois de uma pausa longa) soltaria varias levas
            // seguidas no mesmo instante.
            GAME.spawnTimer =
                enemySpawnInterval(GAME.normalEnemiesKilled, GAME.run.elapsed);
        }
    }
}
