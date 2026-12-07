// Implementacao de worldCollision.h - ver a documentacao dele.

#include "worldCollision.h"
#include "gameState.h"

using namespace std;

// INICIO DAS FUNCOES

// Vetor unidimensional que guarda os tipos de tiles
// GameStructure::MAP_W em vez de GAME.MAP_W: sao membros static const, ou
// seja, constantes de compilacao. Escrito assim fica explicito que esta
// alocacao NAO depende do objeto GAME ja existir - o que importa porque GAME
// mora em outro arquivo, e a ordem de construcao entre arquivos de variavel
// global nao e definida em C++.
vector<TileType> tiles(GameStructure::MAP_W * GameStructure::MAP_H, FLOOR);
// Props do cenario (arvore, pedra, arbusto, lago), gerados a cada run
vector<Prop> worldProps;
TileType& tileAt(int x, int y) { return tiles[y * GAME.MAP_W + x]; }        // Função que retorna o tipo do tile na posição (x, y)


// Verifica automaticamente se a posição (x, y) é uma parede na matriz do jogo
bool isWall(float x, float y) {
    int tileX = (int)(x / GAME.TILE), tileY = (int)(y / GAME.TILE);

    if (tileX < 0 || tileY < 0 || tileX >= GAME.MAP_W || tileY >= GAME.MAP_H) return true;

    return tileAt(tileX, tileY) != FLOOR;   // WALL e WATER bloqueiam
}


// pega a caixa de hitbox atual do collider de acordo com a posição
Rectangle getHitbox(Vector2 pos, const Collider& c) {
    return {
        pos.x + c.offset.x - c.size.x/2,
        pos.y + c.offset.y - c.size.y/2,
        c.size.x,
        c.size.y
    };
}


// true se a hitbox nessa posicao cobre algum tile solido.
// Testa a FAIXA INTEIRA de tiles, e nao so os quatro cantos: a hitbox do player
// tem 64px de altura, entao um tile solido caberia inteiro entre dois cantos e
// passaria despercebido.
bool hitsWall(Vector2 position, const Collider& collider) {
    Rectangle box = getHitbox(position, collider);

    // 1) Borda do mundo, testada em pixels (indice de tile negativo trunca para
    //    zero em C++ e deixaria passar quem esta saindo pela esquerda/topo).
    if (box.x < 0.0f || box.y < 0.0f ||
        box.x + box.width  > (float)GAME.world.Width ||
        box.y + box.height > (float)GAME.world.Height)
        return true;

    // 2) Peneira rapida no grid. O carimbo de um prop e sempre MAIOR que a
    //    parte solida dele, entao nenhum tile tocado aqui significa, com
    //    certeza, nenhuma colisao - e sai sem olhar prop nenhum.
    //    Testa a faixa inteira de tiles, e nao so os quatro cantos: a hitbox do
    //    player tem 64px de altura, e um tile caberia inteiro entre dois cantos.
    int firstTileX = (int)(box.x / GAME.TILE);
    int firstTileY = (int)(box.y / GAME.TILE);
    int lastTileX  = (int)((box.x + box.width  - 1) / GAME.TILE);
    int lastTileY  = (int)((box.y + box.height - 1) / GAME.TILE);

    bool maybeBlocked = false;

    for (int tileY = firstTileY; tileY <= lastTileY && !maybeBlocked; tileY++)
        for (int tileX = firstTileX; tileX <= lastTileX; tileX++)
            if (tileAt(tileX, tileY) != FLOOR) {
                maybeBlocked = true;
                break;
            }

    if (!maybeBlocked)
        return false;

    // 3) Confirmacao exata contra a BASE do prop. E este passo que tira a
    //    barreira de ar: o grid arredonda para tiles de 32px, o retangulo nao.
    return propsBlock(worldProps, box);
}


// Move testando UM EIXO DE CADA VEZ. Batendo numa arvore, a entidade para
// naquele eixo mas continua andando no outro: ela desliza contornando o
// obstaculo em vez de grudar nele.
Vector2 moveWithCollision(Vector2 position, Vector2 delta, const Collider& collider) {
    Vector2 result = position;

    Vector2 tryX = { result.x + delta.x, result.y };
    if (!hitsWall(tryX, collider))
        result = tryX;

    Vector2 tryY = { result.x, result.y + delta.y };
    if (!hitsWall(tryY, collider))
        result = tryY;

    return result;
}



