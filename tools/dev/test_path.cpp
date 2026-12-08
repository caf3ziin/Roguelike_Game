#include "pathfinding.h"
#include <cstdio>
#include <cstring>
#include <vector>
#include <chrono>
#include <random>
#include <cmath>
using namespace std;

static int W=157,H=157; static vector<TileType> g;
static void clearMap(){ g.assign((size_t)W*H, FLOOR); }
static void setBlocked(int x,int y){ if(x>=0&&y>=0&&x<W&&y<H) g[(size_t)y*W+x]=WALL; }
static bool blocked(int x,int y){ return x<0||y<0||x>=W||y>=H|| g[(size_t)y*W+x]!=FLOOR; }
static PathfindingGrid grid(){ PathfindingGrid pg; pg.tiles=g.data(); pg.width=W; pg.height=H; pg.tileSize=32.0f; return pg; }
static Vector2 center(int x,int y){ return {(x+0.5f)*32.0f,(y+0.5f)*32.0f}; }

int fails=0;
static void check(bool ok,const char*msg){ printf("  %-58s %s\n",msg, ok?"ok":"FALHOU"); if(!ok) fails++; }

// o caminho e valido? nenhum ponto em tile bloqueado, e cada trecho tem visada
static bool pathValid(const PathfindingGrid& pg, Vector2 start, const vector<Vector2>& p){
    Vector2 prev=start;
    for(size_t i=0;i<p.size();i++){
        int tx=(int)(p[i].x/32.0f), ty=(int)(p[i].y/32.0f);
        if(blocked(tx,ty)){ printf("    ponto %zu em tile bloqueado (%d,%d)\n",i,tx,ty); return false; }
        if(!hasLineOfSight(pg,prev,p[i])){ printf("    trecho %zu sem visada\n",i); return false; }
        prev=p[i];
    }
    return true;
}

int main(){
    vector<Vector2> path;

    printf("-- visada em mapa vazio --\n");
    clearMap();
    check(hasLineOfSight(grid(),center(5,5),center(60,5)),"horizontal longa");
    check(hasLineOfSight(grid(),center(5,5),center(5,60)),"vertical longa");
    check(hasLineOfSight(grid(),center(5,5),center(40,40)),"diagonal exata");
    check(hasLineOfSight(grid(),center(5,5),center(5,5)),"mesmo tile");
    check(hasLineOfSight(grid(),center(5,5),center(37,13)),"inclinacao qualquer");

    printf("\n-- visada bloqueada --\n");
    clearMap();
    for(int y=0;y<H;y++) setBlocked(30,y);
    check(!hasLineOfSight(grid(),center(5,5),center(60,5)),"parede inteira no meio");
    check(hasLineOfSight(grid(),center(5,5),center(29,5)),"antes da parede passa");
    check(!hasLineOfSight(grid(),center(5,5),center(30,5)),"destino DENTRO da parede");

    printf("\n-- nao corta quina de duas paredes na diagonal --\n");
    clearMap(); setBlocked(10,11); setBlocked(11,10);
    check(!hasLineOfSight(grid(),center(10,10),center(11,11)),"quina exata fechada");

    printf("\n-- caminho reto em mapa vazio --\n");
    clearMap();
    {
        auto r=findPath(grid(),center(5,5),center(50,30),path,20000);
        check(r.found,"achou");
        check(path.size()==1,"suavizou para 1 ponto (linha reta)");
        check(pathValid(grid(),center(5,5),path),"caminho valido");
        printf("    nos=%d pontos=%d\n",r.nodesVisited,r.steps);
    }

    printf("\n-- contorna uma parede com porta --\n");
    clearMap();
    for(int y=0;y<H;y++) if(y!=80) setBlocked(40,y);
    {
        auto r=findPath(grid(),center(10,10),center(70,10),path,60000);
        check(r.found,"achou o caminho pela porta");
        check(pathValid(grid(),center(10,10),path),"caminho valido");
        bool passouPorta=false;
        for(auto&p:path){ int tx=(int)(p.x/32),ty=(int)(p.y/32); if(tx>=39&&tx<=41&&ty==80) passouPorta=true; }
        check(passouPorta,"passou pela unica abertura");
        printf("    nos=%d pontos=%d\n",r.nodesVisited,r.steps);
    }

    printf("\n-- sem caminho: destino emparedado --\n");
    clearMap();
    for(int d=-1;d<=1;d++) for(int e=-1;e<=1;e++) if(d||e) setBlocked(70+d,70+e);
    {
        auto r=findPath(grid(),center(10,10),center(70,70),path,60000);
        // o destino esta livre mas cercado: nao ha rota
        check(!r.found,"nao achou (correto)");
        printf("    nos=%d (orcamento 60000)\n",r.nodesVisited);
    }

    printf("\n-- destino EM CIMA de obstaculo cai no tile livre perto --\n");
    clearMap(); setBlocked(70,70);
    {
        auto r=findPath(grid(),center(10,10),center(70,70),path,60000);
        check(r.found,"achou mesmo com o destino bloqueado");
        check(pathValid(grid(),center(10,10),path),"caminho valido");
    }

    printf("\n-- orcamento de nos e respeitado --\n");
    clearMap();
    for(int y=0;y<H;y++) if(y!=150) setBlocked(40,y);
    for(int budget : {50,200,800}){
        auto r=findPath(grid(),center(10,10),center(70,10),path,budget);
        bool ok = r.nodesVisited<=budget;
        printf("  orcamento %-5d -> nos=%-5d pontos=%-3d found=%d %s\n",
               budget,r.nodesVisited,r.steps,(int)r.found, ok?"ok":"FALHOU");
        if(!ok) fails++;
        // mesmo estourando, o que voltar tem de ser um caminho valido
        if(r.steps>0 && !pathValid(grid(),center(10,10),path)){ printf("    caminho parcial INVALIDO\n"); fails++; }
    }

    printf("\n-- labirinto denso, 2000 buscas, custo medido --\n");
    {
        clearMap();
        mt19937 rng(7);
        uniform_int_distribution<int> rx(0,W-1), ry(0,H-1);
        for(int i=0;i<(int)(W*H*0.22);i++) setBlocked(rx(rng),ry(rng));
        // garante a volta do player livre
        for(int dy=-3;dy<=3;dy++)for(int dx=-3;dx<=3;dx++) g[(size_t)(78+dy)*W+(78+dx)]=FLOOR;

        auto pg=grid();
        int achou=0, parcial=0, invalidos=0; long long nos=0;
        auto t0=chrono::steady_clock::now();
        int buscas=0;
        for(int i=0;i<2000;i++){
            int sx=rx(rng),sy=ry(rng);
            if(blocked(sx,sy)) continue;
            buscas++;
            auto r=findPath(pg,center(sx,sy),center(78,78),path,2000);
            nos+=r.nodesVisited;
            if(r.found) achou++; else parcial++;
            if(r.steps>0 && !pathValid(pg,center(sx,sy),path)) invalidos++;
        }
        auto t1=chrono::steady_clock::now();
        double ms=chrono::duration<double,milli>(t1-t0).count();
        printf("  %d buscas: %d completas, %d parciais, media %.0f nos\n",buscas,achou,parcial,(double)nos/buscas);
        printf("  tempo total %.1f ms -> %.3f ms por busca\n",ms,ms/buscas);
        check(invalidos==0,"nenhum caminho invalido");
        check(ms/buscas < 1.0,"menos de 1 ms por busca (orcamento 2000)");
    }

    printf("\n%s\n", fails? "=== FALHAS ===":"=== TUDO OK ===");
    return fails;
}
