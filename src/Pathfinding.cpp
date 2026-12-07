#include "pathfinding.h"

#include <algorithm>
#include <cmath>
#include <queue>
#include <vector>

using namespace std;

// ---------------------------------------------------------------------------
//  BUFFERS REAPROVEITADOS
// ---------------------------------------------------------------------------
// O mapa tem 157x157 = ~24 mil tiles. Zerar os tres vetores a cada busca seria
// o grosso do custo, e sao varias buscas por segundo.
//
// Em vez disso, cada busca ganha um numero (searchStamp) e cada tile guarda em
// que busca ele foi tocado pela ultima vez. Carimbo diferente do atual = tile
// nunca visto nesta busca, e o que estiver escrito ali e lixo da anterior.
// Assim nada precisa ser limpo entre uma busca e outra.
static vector<unsigned int> visitStamp;   // em qual busca este tile foi tocado
static vector<float>        bestCost;     // g: custo real do inicio ate aqui
static vector<int>          cameFrom;     // tile anterior no melhor caminho
static vector<unsigned char> isClosed;    // ja expandido nesta busca
static unsigned int searchStamp = 0;
static int stampedWidth = 0, stampedHeight = 0;

static void prepareBuffers(int width, int height) {
    const size_t cells = (size_t)width * (size_t)height;

    if (stampedWidth != width || stampedHeight != height ||
        visitStamp.size() != cells) {
        visitStamp.assign(cells, 0u);
        bestCost.assign(cells, 0.0f);
        cameFrom.assign(cells, -1);
        isClosed.assign(cells, 0u);
        stampedWidth = width;
        stampedHeight = height;
        searchStamp = 0;
    }

    searchStamp++;

    // A volta ao zero so aconteceria depois de 4 bilhoes de buscas, mas se
    // acontecesse, carimbo velho voltaria a bater com o novo e a busca leria
    // lixo como se fosse dado bom. Limpar uma vez custa nada perto disso.
    if (searchStamp == 0) {
        fill(visitStamp.begin(), visitStamp.end(), 0u);
        searchStamp = 1;
    }
}

// ---------------------------------------------------------------------------
//  GRID
// ---------------------------------------------------------------------------
static inline bool insideGrid(const PathfindingGrid& grid, int x, int y) {
    return x >= 0 && y >= 0 && x < grid.width && y < grid.height;
}

static inline bool isBlocked(const PathfindingGrid& grid, int x, int y) {
    if (!insideGrid(grid, x, y))
        return true;   // fora do mapa conta como parede

    return grid.tiles[(size_t)y * grid.width + x] != FLOOR;
}

static inline Vector2 tileCenter(const PathfindingGrid& grid, int x, int y) {
    return { (x + 0.5f) * grid.tileSize, (y + 0.5f) * grid.tileSize };
}

static inline int tileOf(const PathfindingGrid& grid, float value) {
    const int t = (int)(value / grid.tileSize);
    return t;
}

// ---------------------------------------------------------------------------
//  LINHA DE VISADA
// ---------------------------------------------------------------------------
// Caminha pelos tiles que o segmento ATRAVESSA, e nao so pelos que ele
// "pisa": uma diagonal que passa exatamente pela quina de duas paredes nao
// pode ser considerada livre. E a versao supercover do Bresenham.
bool hasLineOfSight(const PathfindingGrid& grid, Vector2 from, Vector2 to) {
    if (!grid.tiles || grid.width <= 0 || grid.height <= 0)
        return false;

    int x = tileOf(grid, from.x);
    int y = tileOf(grid, from.y);
    const int goalX = tileOf(grid, to.x);
    const int goalY = tileOf(grid, to.y);

    if (isBlocked(grid, x, y) || isBlocked(grid, goalX, goalY))
        return false;

    const float deltaX = to.x - from.x;
    const float deltaY = to.y - from.y;

    const int stepX = (deltaX > 0.0f) ? 1 : (deltaX < 0.0f ? -1 : 0);
    const int stepY = (deltaY > 0.0f) ? 1 : (deltaY < 0.0f ? -1 : 0);

    const float infinite = 1e30f;

    // Travessia de grid do Amanatides & Woo. Os dois valores sao medidos em
    // FRACAO DO SEGMENTO: nextBorder diz quanto falta ate cruzar a proxima
    // borda de tile, e borderStep de quanto isso anda a cada cruzamento. A
    // cada volta cruza-se a borda mais proxima das duas, e so.
    float nextBorderX = infinite, nextBorderY = infinite;
    float borderStepX = infinite, borderStepY = infinite;

    if (stepX != 0) {
        borderStepX = grid.tileSize / fabsf(deltaX);
        const float border =
            (stepX > 0) ? (x + 1) * grid.tileSize : x * grid.tileSize;
        nextBorderX = (border - from.x) / deltaX;   // sempre positivo
    }

    if (stepY != 0) {
        borderStepY = grid.tileSize / fabsf(deltaY);
        const float border =
            (stepY > 0) ? (y + 1) * grid.tileSize : y * grid.tileSize;
        nextBorderY = (border - from.y) / deltaY;
    }

    // Teto de passos: a diagonal do mapa inteiro, com folga. Nenhuma visada
    // real chega perto disso; esta aqui para que nenhum caso degenerado de
    // ponto flutuante vire laco infinito.
    const int maxSteps = (grid.width + grid.height) * 2 + 8;

    for (int i = 0; i < maxSteps; i++) {
        if (x == goalX && y == goalY)
            return true;

        // Os dois passaram do fim do segmento sem chegar no tile do destino:
        // a reta acabou antes, entao nao ha visada.
        if (nextBorderX > 1.0f && nextBorderY > 1.0f)
            return false;

        // Quina exata: a reta cruza o encontro de quatro tiles. Para nao
        // "passar pela quina" entre dois obstaculos, os dois lados precisam
        // estar livres - a mesma regra que o A* usa para a diagonal.
        if (stepX != 0 && stepY != 0 &&
            fabsf(nextBorderX - nextBorderY) < 1e-6f) {
            if (isBlocked(grid, x + stepX, y) || isBlocked(grid, x, y + stepY))
                return false;

            nextBorderX += borderStepX;
            nextBorderY += borderStepY;
            x += stepX;
            y += stepY;
        } else if (nextBorderX < nextBorderY) {
            nextBorderX += borderStepX;
            x += stepX;
        } else {
            nextBorderY += borderStepY;
            y += stepY;
        }

        if (isBlocked(grid, x, y))
            return false;
    }

    return false;
}

// ---------------------------------------------------------------------------
//  A*
// ---------------------------------------------------------------------------
namespace {

struct OpenNode {
    float estimate;   // f = g + h
    int tile;

    // priority_queue entrega o MAIOR primeiro; invertendo a comparacao, ela
    // entrega o de menor f, que e o que o A* quer.
    bool operator<(const OpenNode& other) const {
        return estimate > other.estimate;
    }
};

const float diagonalCost = 1.41421356f;

// Heuristica octile: o custo exato de ir ate la num mapa VAZIO, com os mesmos
// custos de passo. Nunca superestima, entao o A* continua achando o caminho
// otimo; e por ser bem apertada, ele explora bem menos que com a distancia
// reta comum.
inline float octileDistance(int fromX, int fromY, int toX, int toY) {
    const float dx = (float)abs(toX - fromX);
    const float dy = (float)abs(toY - fromY);

    return (dx > dy) ? dx + (diagonalCost - 1.0f) * dy
                     : dy + (diagonalCost - 1.0f) * dx;
}

}   // namespace

PathfindingResult findPath(const PathfindingGrid& grid,
                           Vector2 start, Vector2 goal,
                           vector<Vector2>& outPath,
                           int nodeBudget) {
    PathfindingResult result;
    outPath.clear();

    if (!grid.tiles || grid.width <= 0 || grid.height <= 0 || nodeBudget <= 0)
        return result;

    const int startX = tileOf(grid, start.x);
    const int startY = tileOf(grid, start.y);
    int goalX = tileOf(grid, goal.x);
    int goalY = tileOf(grid, goal.y);

    if (!insideGrid(grid, startX, startY) || !insideGrid(grid, goalX, goalY))
        return result;

    // O inimigo pode estar com o centro dentro de um tile bloqueado (o corpo e
    // menor que o tile, entao isso acontece encostado numa arvore). Nesse caso
    // a busca nao teria de onde sair - entao ela comeca assim mesmo, e so os
    // VIZINHOS e que precisam estar livres.
    if (isBlocked(grid, goalX, goalY)) {
        // Destino em cima de obstaculo: procura o tile livre mais perto numa
        // vizinhanca curta. Sem isto, perseguir alguem encostado numa arvore
        // nunca acharia caminho nenhum.
        bool moved = false;

        for (int radius = 1; radius <= 3 && !moved; radius++) {
            for (int dy = -radius; dy <= radius && !moved; dy++) {
                for (int dx = -radius; dx <= radius && !moved; dx++) {
                    if (!isBlocked(grid, goalX + dx, goalY + dy)) {
                        goalX += dx;
                        goalY += dy;
                        moved = true;
                    }
                }
            }
        }

        if (!moved)
            return result;
    }

    prepareBuffers(grid.width, grid.height);

    const int startTile = startY * grid.width + startX;
    const int goalTile  = goalY  * grid.width + goalX;

    priority_queue<OpenNode> open;

    visitStamp[startTile] = searchStamp;
    bestCost[startTile] = 0.0f;
    cameFrom[startTile] = -1;
    isClosed[startTile] = 0;

    open.push({ octileDistance(startX, startY, goalX, goalY), startTile });

    // Melhor no alcancado, caso o orcamento acabe antes de chegar: devolver um
    // pedaco do caminho na direcao certa e melhor que devolver nada.
    int closestTile = startTile;
    float closestDistance = octileDistance(startX, startY, goalX, goalY);

    bool reached = false;

    while (!open.empty() && result.nodesVisited < nodeBudget) {
        const OpenNode current = open.top();
        open.pop();

        const int tile = current.tile;

        if (isClosed[tile] && visitStamp[tile] == searchStamp)
            continue;   // entrada velha do mesmo tile, ja expandido

        isClosed[tile] = 1;
        result.nodesVisited++;

        if (tile == goalTile) {
            reached = true;
            closestTile = tile;
            break;
        }

        const int x = tile % grid.width;
        const int y = tile / grid.width;

        const float heuristic = octileDistance(x, y, goalX, goalY);

        if (heuristic < closestDistance) {
            closestDistance = heuristic;
            closestTile = tile;
        }

        for (int dy = -1; dy <= 1; dy++) {
            for (int dx = -1; dx <= 1; dx++) {
                if (dx == 0 && dy == 0)
                    continue;

                const int nextX = x + dx;
                const int nextY = y + dy;

                if (isBlocked(grid, nextX, nextY))
                    continue;

                // Diagonal so passa com os DOIS lados livres. Sem isto, o
                // inimigo cortaria a quina de uma arvore na diagonal - acha
                // caminho no grid, mas o corpo dele nao cabe e ele trava
                // empurrando o tronco.
                if (dx != 0 && dy != 0 &&
                    (isBlocked(grid, x + dx, y) || isBlocked(grid, x, y + dy)))
                    continue;

                const int nextTile = nextY * grid.width + nextX;
                const float stepCost = (dx != 0 && dy != 0) ? diagonalCost : 1.0f;
                const float cost = bestCost[tile] + stepCost;

                const bool seen = visitStamp[nextTile] == searchStamp;

                if (seen && cost >= bestCost[nextTile])
                    continue;

                visitStamp[nextTile] = searchStamp;
                bestCost[nextTile] = cost;
                cameFrom[nextTile] = tile;
                isClosed[nextTile] = 0;

                open.push({
                    cost + octileDistance(nextX, nextY, goalX, goalY),
                    nextTile
                });
            }
        }
    }

    result.found = reached;

    const int endTile = reached ? goalTile : closestTile;

    if (endTile == startTile)
        return result;   // nao saiu do lugar: nada a seguir

    // ---- remonta o caminho de tras para frente ----
    static vector<Vector2> reversed;
    reversed.clear();

    for (int tile = endTile; tile != -1 && tile != startTile;
         tile = cameFrom[tile]) {
        reversed.push_back(
            tileCenter(grid, tile % grid.width, tile / grid.width));

        // Trava de seguranca: um cameFrom circular (impossivel por construcao,
        // mas barato de barrar) nao pode virar laco infinito.
        if ((int)reversed.size() > grid.width * grid.height)
            break;
    }

    // ---- suavizacao ----
    // Em vez de passar por todo centro de tile (o que faz o inimigo andar em
    // escadinha), guarda so os pontos que NAO dava para pular: andando do
    // comeco para o fim, cada ponto so entra na lista se a visada ate o
    // seguinte estiver fechada.
    const int points = (int)reversed.size();

    Vector2 from = start;

    for (int i = points - 1; i >= 0; i--) {
        const bool last = (i == 0);

        if (last || !hasLineOfSight(grid, from, reversed[i - 1])) {
            outPath.push_back(reversed[i]);
            from = reversed[i];
        }
    }

    result.steps = (int)outPath.size();
    return result;
}
