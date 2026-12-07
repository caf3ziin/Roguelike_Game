// O teste que vale: o mapa DE VERDADE, gerado pelo worldGeneration do jogo.
#include "Pathfinding.h"
#include "worldGeneration.h"
#include <cstdio>
#include <vector>
#include <chrono>
#include <random>
#include <cmath>
using namespace std;

static const int W=157,H=157; static const float TILE=32.0f;
int fails=0;
static void check(bool ok,const char*m){ printf("  %-56s %s\n",m,ok?"ok":"FALHOU"); if(!ok) fails++; }

int main(){
    vector<Prop> props; vector<TileType> tiles;
    WorldGenConfig cfg; cfg.tileSize=(int)TILE; cfg.mapWidthInTiles=W; cfg.mapHeightInTiles=H;
    cfg.playerSpawn={W*TILE/2.0f,H*TILE/2.0f};

    long long totalNos=0, buscas=0, completas=0, semRota=0;
    double piorMs=0, totalMs=0;
    int maiorMancha=0;

    for(unsigned seed : {1u,7u,42u,1234u,99999u}){
        props.clear();
        generateWorld(props,tiles,cfg,seed);

        PathfindingGrid pg; pg.tiles=tiles.data(); pg.width=W; pg.height=H; pg.tileSize=TILE;

        int solidos=0; for(auto t:tiles) if(t!=FLOOR) solidos++;

        // maior aglomerado de tiles solidos (flood fill 4-vizinhos)
        vector<char> seen((size_t)W*H,0);
        for(int y=0;y<H;y++)for(int x=0;x<W;x++){
            if(seen[(size_t)y*W+x]||tiles[(size_t)y*W+x]==FLOOR) continue;
            int n=0; vector<pair<int,int>> st{{x,y}}; seen[(size_t)y*W+x]=1;
            while(!st.empty()){ auto[cx,cy]=st.back(); st.pop_back(); n++;
                const int dx[]={1,-1,0,0},dy[]={0,0,1,-1};
                for(int k=0;k<4;k++){int nx=cx+dx[k],ny=cy+dy[k];
                    if(nx<0||ny<0||nx>=W||ny>=H) continue;
                    if(seen[(size_t)ny*W+nx]||tiles[(size_t)ny*W+nx]==FLOOR) continue;
                    seen[(size_t)ny*W+nx]=1; st.push_back({nx,ny}); } }
            if(n>maiorMancha) maiorMancha=n;
        }

        mt19937 rng(seed);
        uniform_int_distribution<int> r(2,W-3);
        vector<Vector2> path;
        int n=0;
        // Distancias REAIS do jogo: so persegue quem esta dentro da tela
        // (1280x720 = 40x22 tiles), entao o alvo nunca esta a mais que isso.
        uniform_int_distribution<int> off(-20,20);
        while(n<1200){
            int sx=r(rng),sy=r(rng);
            int gx=sx+off(rng), gy=sy+off(rng);
            if(gx<2||gy<2||gx>W-3||gy>H-3) continue;
            if(tiles[(size_t)sy*W+sx]!=FLOOR||tiles[(size_t)gy*W+gx]!=FLOOR) continue;
            n++; buscas++;
            Vector2 a={(sx+0.5f)*TILE,(sy+0.5f)*TILE}, b={(gx+0.5f)*TILE,(gy+0.5f)*TILE};
            auto t0=chrono::steady_clock::now();
            auto res=findPath(pg,a,b,path,1500);
            double ms=chrono::duration<double,milli>(chrono::steady_clock::now()-t0).count();
            totalMs+=ms; if(ms>piorMs) piorMs=ms;
            totalNos+=res.nodesVisited;
            if(res.found) completas++; else semRota++;
            // todo ponto devolvido tem de estar em tile livre e com visada
            Vector2 prev=a;
            for(auto&p:path){
                int tx=(int)(p.x/TILE),ty=(int)(p.y/TILE);
                if(tiles[(size_t)ty*W+tx]!=FLOOR){ printf("  ponto em tile solido!\n"); fails++; break; }
                if(!hasLineOfSight(pg,prev,p)){ printf("  trecho sem visada!\n"); fails++; break; }
                prev=p;
            }
        }
        printf("  seed %-6u: %d tiles solidos (%.1f%% do mapa)\n",seed,solidos,100.0*solidos/(W*H));
    }

    printf("\n-- resultado em 5 mapas gerados, %lld buscas a distancia de tela --\n",buscas);
    printf("  caminho completo: %lld (%.2f%%)   sem rota: %lld\n",completas,100.0*completas/buscas,semRota);
    printf("  media %.0f nos, %.3f ms por busca; pior caso %.3f ms\n",
           (double)totalNos/buscas, totalMs/buscas, piorMs);
    printf("  maior aglomerado solido do mapa: %d tiles\n",maiorMancha);

    check(completas==buscas,"achou rota em TODAS as buscas (mapa sem bolso fechado)");
    check(totalMs/buscas < 1.0,"media abaixo de 1 ms por busca (build de debug)");
    check(piorMs < 3.0,"pior caso abaixo de 3 ms");
    printf("\n%s\n", fails? "=== FALHAS ===":"=== TUDO OK ===");
    return fails;
}
