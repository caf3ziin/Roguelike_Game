// Simula o laco de perseguicao do main.cpp: visada livre anda reto, sem visada
// segue o caminho do A*, com cota por frame e recalculo por prazo.
#include "pathfinding.h"
#include <cstdio>
#include <vector>
#include <cmath>
#include <chrono>
using namespace std;

static int W=157,H=157; static vector<TileType> g;
static void clearMap(){ g.assign((size_t)W*H, FLOOR); }
static void setBlocked(int x,int y){ if(x>=0&&y>=0&&x<W&&y<H) g[(size_t)y*W+x]=WALL; }
static bool blockedTile(int x,int y){ return x<0||y<0||x>=W||y>=H|| g[(size_t)y*W+x]!=FLOOR; }
static PathfindingGrid grid(){ PathfindingGrid pg; pg.tiles=g.data(); pg.width=W; pg.height=H; pg.tileSize=32.0f; return pg; }
static Vector2 center(int x,int y){ return {(x+0.5f)*32.0f,(y+0.5f)*32.0f}; }
static float dist(Vector2 a,Vector2 b){ return sqrtf((a.x-b.x)*(a.x-b.x)+(a.y-b.y)*(a.y-b.y)); }

const int CAP=12; const int BUDGET=1500;
const float REFRESH=0.5f, FAILDELAY=0.8f, TOL=64.0f, WPR=12.0f;

struct Sim {
    Vector2 pos; Vector2 pathPoints[CAP]; int pathCount=0, pathIndex=0;
    float pathTimer=0.0f; Vector2 pathGoal={0,0};
    // o desvio pelo lado, que ja existia no jogo antes do A*
    float stuckTimer=0.0f, detourTimer=0.0f; Vector2 detourDir={0,0};
};

// devolve a direcao, igual ao chaseDirection do jogo
static Vector2 chase(Sim& e, Vector2 target, float dt, int& budgetLeft, int& searches){
    Vector2 to={target.x-e.pos.x, target.y-e.pos.y};
    e.pathTimer-=dt;
    auto pg=grid();
    if(hasLineOfSight(pg,e.pos,target)){ e.pathCount=0; return to; }
    bool goalMoved = e.pathCount>0 && dist(target,e.pathGoal)>TOL;
    if((e.pathTimer<=0.0f || goalMoved) && budgetLeft>0){
        budgetLeft--; searches++;
        static vector<Vector2> found;
        findPath(pg,e.pos,target,found,BUDGET);
        e.pathCount=0;
        for(auto&p:found){ if(e.pathCount>=CAP) break; e.pathPoints[e.pathCount++]=p; }
        e.pathIndex=0; e.pathGoal=target;
        e.pathTimer = (e.pathCount>0? REFRESH : FAILDELAY);
    }
    while(e.pathIndex<e.pathCount && dist(e.pos,e.pathPoints[e.pathIndex])<WPR) e.pathIndex++;
    if(e.pathIndex<e.pathCount){ Vector2 w=e.pathPoints[e.pathIndex]; return {w.x-e.pos.x,w.y-e.pos.y}; }
    return to;
}

static bool blockedAt(Vector2 p){ return blockedTile((int)(p.x/32),(int)(p.y/32)); }

// move com colisao bem simples: se o passo cair em tile bloqueado, nao anda
static bool step(Sim& e, Vector2 dir, float speed){
    float len=sqrtf(dir.x*dir.x+dir.y*dir.y);
    if(len<1e-6f) return false;
    Vector2 next={e.pos.x+dir.x/len*speed, e.pos.y+dir.y/len*speed};
    if(blockedAt(next)) return false;
    e.pos=next; return true;
}

int fails=0;
static void check(bool ok,const char*m){ printf("  %-56s %s\n",m,ok?"ok":"FALHOU"); if(!ok) fails++; }

// roda a perseguicao e diz em quantos frames chegou (-1 = nao chegou)
static unsigned rngState=12345;
static float coinSide(){ rngState=rngState*1103515245u+12345u; return (rngState>>16)&1? 1.0f:-1.0f; }

// um frame de perseguicao: desvio em andamento tem prioridade, senao o caminho
static void chaseFrame(Sim& e, Vector2 target, float dt, int& budget, int& searches){
    Vector2 d;
    if(e.detourTimer>0.0f){ e.detourTimer-=dt; d=e.detourDir; }
    else d=chase(e,target,dt,budget,searches);
    float len=sqrtf(d.x*d.x+d.y*d.y);
    if(len<1e-6f) return;
    Vector2 dir={d.x/len,d.y/len};
    if(!step(e,d,2.9f)){
        e.stuckTimer+=dt;
        if(e.stuckTimer>=0.2f && e.detourTimer<=0.0f){
            float side=coinSide();
            e.detourDir={-dir.y*side, dir.x*side};
            e.detourTimer=0.5f; e.stuckTimer=0.0f;
        }
    } else e.stuckTimer=0.0f;
}

static int runChase(Vector2 start, Vector2 target, int maxFrames, int* outSearches=nullptr){
    Sim e; e.pos=start; int searches=0;
    for(int f=0; f<maxFrames; f++){
        int budget=3;
        chaseFrame(e,target,1.0f/60.0f,budget,searches);
        if(dist(e.pos,target)<34.0f){ if(outSearches)*outSearches=searches; return f; }
    }
    if(outSearches)*outSearches=searches;
    return -1;
}

int main(){
    printf("-- campo aberto: tem de ir reto e nao buscar caminho nenhum --\n");
    clearMap();
    { int s=0; int f=runChase(center(10,10),center(40,10),4000,&s);
      check(f>0,"chegou"); check(s==0,"zero buscas de A* (visada livre o tempo todo)");
      printf("    %d frames\n",f); }

    // Obstaculo do tamanho do MAIOR aglomerado que o mapa do jogo gera
    // (30 tiles solidos grudados, medido em 5 mapas reais).
    printf("\n-- parede do tamanho do maior obstaculo real (30 tiles) --\n");
    clearMap();
    for(int y=60;y<90;y++) setBlocked(60,y);
    { int s=0; int f=runChase(center(55,75),center(70,75),8000,&s);
      check(f>0,"contornou e chegou"); printf("    %d frames, %d buscas\n",f,s); }

    printf("\n-- lago em U com uma entrada (mais dificil que o mapa real) --\n");
    clearMap();
    for(int x=70;x<=84;x++){ setBlocked(x,70); setBlocked(x,84); }
    for(int y=70;y<=84;y++){ setBlocked(70,y); if(y<75||y>79) setBlocked(84,y); }
    { int s=0; int f=runChase(center(60,77),center(77,77),12000,&s);
      check(f>0,"achou a unica entrada"); printf("    %d frames, %d buscas\n",f,s); }

    printf("\n-- espiral: pior caso de navegacao --\n");
    clearMap();
    for(int r=0;r<5;r++){
        int x0=60+r*6, x1=94-r*6, y0=60+r*6, y1=94-r*6;
        for(int x=x0;x<=x1;x++){ setBlocked(x,y0); if(r%2==0||x<x1-3) setBlocked(x,y1); }
        for(int y=y0;y<=y1;y++){ if(y>y0+3) setBlocked(x0,y); setBlocked(x1,y); }
    }
    { int s=0; int f=runChase(center(30,30),center(77,77),20000,&s);
      printf("    %s em %d frames, %d buscas\n", f>0?"chegou":"NAO chegou", f, s);
      check(f>0,"saiu da espiral"); }

    printf("\n-- player em movimento, inimigo atras de parede --\n");
    clearMap();
    for(int y=0;y<H;y++) if(y<70||y>74) setBlocked(60,y);
    { Sim e; e.pos=center(40,50); Vector2 target=center(80,50); int searches=0; bool chegou=false;
      for(int f=0;f<12000;f++){
        int budget=3;
        target.y += (f/200%2? -0.4f : 0.4f);   // player andando pra cima e pra baixo
        if(blockedAt(target)) target.y -= (f/200%2? -0.4f : 0.4f);
        chaseFrame(e,target,1.0f/60.0f,budget,searches);
        if(dist(e.pos,target)<34.0f){ chegou=true; printf("    alcancou em %d frames, %d buscas\n",f,searches); break; }
      }
      check(chegou,"alcancou um alvo que se move"); }

    printf("\n-- cota: 40 inimigos sem visada, 3 buscas por frame --\n");
    {
      clearMap();
      for(int y=0;y<H;y++) if(y!=78) setBlocked(60,y);
      vector<Sim> mob(40);
      for(int i=0;i<40;i++) mob[i].pos=center(30+i%8, 40+i/8);
      Vector2 target=center(90,78);
      int maxNumFrame=0; long long total=0;
      auto t0=chrono::steady_clock::now();
      for(int f=0;f<600;f++){
        int budget=3, searches=0;
        for(auto&e:mob) chaseFrame(e,target,1.0f/60.0f,budget,searches);
        if(searches>maxNumFrame) maxNumFrame=searches;
        total+=searches;
      }
      auto t1=chrono::steady_clock::now();
      double ms=chrono::duration<double,milli>(t1-t0).count();
      printf("    600 frames: %lld buscas no total, no maximo %d num mesmo frame\n",total,maxNumFrame);
      printf("    %.2f ms no total -> %.3f ms por frame com 40 inimigos\n",ms,ms/600);
      check(maxNumFrame<=3,"nunca passou da cota de 3 por frame");
      check(ms/600 < 2.0,"menos de 2 ms por frame (orcamento de 16,7)");
    }

    printf("\n%s\n", fails? "=== FALHAS ===":"=== TUDO OK ===");
    return fails;
}
