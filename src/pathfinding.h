#pragma once

// ============================================================================
//  PATHFINDING: A* SOBRE O GRID DE TILES
// ============================================================================
// Ate aqui o inimigo perseguia em linha reta e, quando esbarrava, andava de
// lado por meio segundo torcendo para contornar. Isso resolve uma arvore
// solta, mas nao resolve um lago ou uma parede comprida: o inimigo fica
// raspando no obstaculo sem nunca dar a volta.
//
// Aqui mora a busca de caminho. Ela nao conhece inimigo, player nem nada do
// jogo: recebe um grid, dois pontos, e devolve uma lista de pontos para
// seguir. Quem decide QUANDO buscar e o main.cpp.
//
// Custo: a busca e limitada por um orcamento de nos. Estourando o orcamento,
// ela devolve o melhor caminho achado ate ali em vez de desistir - um caminho
// parcial na direcao certa vale mais que inimigo parado, e no frame seguinte
// ele busca de novo a partir de onde chegou.
// ============================================================================

#include "raylib.h"
#include "worldGeneration.h"   // TileType, FLOOR

#include <vector>

// Vista somente-leitura do mapa. Aponta direto para o vetor de tiles do jogo
// (sem copia): tudo que nao e FLOOR bloqueia, e isso ja inclui os props,
// porque a geracao do mundo carimba arvore, pedra e lago no grid.
struct PathfindingGrid {
    const TileType* tiles = nullptr;
    int width = 0;
    int height = 0;
    float tileSize = 32.0f;
};

// Resultado de uma busca, para quem quiser medir o custo.
struct PathfindingResult {
    bool found = false;        // chegou no destino (false = caminho parcial ou nada)
    int nodesVisited = 0;
    int steps = 0;             // pontos devolvidos em outPath
};

// true se da para ir de `from` ate `to` em linha reta sem atravessar tile
// bloqueado. E o teste que dispensa a busca: com o player a vista, o inimigo
// so anda reto, que e o caso comum e sai de graca.
bool hasLineOfSight(const PathfindingGrid& grid, Vector2 from, Vector2 to);

// Procura um caminho de `start` ate `goal` e escreve em `outPath` os pontos a
// seguir, em ordem, ja em pixels (centro de cada tile) e ja suavizados: os
// pontos que dava para pular em linha reta sao descartados, senao o inimigo
// andaria em ziguezague de centro de tile em centro de tile.
//
// `nodeBudget` e o teto de nos expandidos. Estourou, devolve o caminho ate o
// no mais perto do destino que a busca alcancou (found = false).
PathfindingResult findPath(const PathfindingGrid& grid,
                           Vector2 start, Vector2 goal,
                           std::vector<Vector2>& outPath,
                           int nodeBudget);
