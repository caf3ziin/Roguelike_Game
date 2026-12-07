#include "runProgression.h"
#include <cstdio>
#include <cmath>
#include <random>
using namespace std;
int fails=0;
static void check(bool ok,const char*m){ printf("  %-58s %s\n",m,ok?"ok":"FALHOU"); if(!ok) fails++; }

int main(){
    const float SW=1280.0f, SH=720.0f;          // tela virtual
    const float halfW=SW/2, halfH=SH/2;
    const float meiaDiagonal=sqrtf(halfW*halfW+halfH*halfH);

    printf("-- a garantia principal: nada nasce dentro da tela --\n");
    printf("  tela %gx%g, player no centro -> do centro ao canto: %.1f px\n",SW,SH,meiaDiagonal);
    printf("  anel de spawn: %.0f a %.0f px\n",enemySpawnRingMin,enemySpawnRingMax);
    check(enemySpawnRingMin > meiaDiagonal,"o minimo do anel passa do canto da tela");
    printf("  folga: %.1f px\n",enemySpawnRingMin-meiaDiagonal);

    // forca bruta: todo angulo, nos dois extremos do anel
    mt19937 rng(9); uniform_real_distribution<float> ra(0.0f,2.0f*PI), rr(enemySpawnRingMin,enemySpawnRingMax);
    int dentro=0; float maisPerto=1e9f;
    for(int i=0;i<2000000;i++){
        float a = (i<720) ? (i*0.5f*DEG2RAD) : ra(rng);     // varre grau a grau e depois aleatorio
        float r = (i%2) ? enemySpawnRingMin : rr(rng);
        float x=cosf(a)*r, y=sinf(a)*r;
        if(fabsf(x)<=halfW && fabsf(y)<=halfH) dentro++;
        // distancia ate sair do retangulo da tela
        float folga = fmaxf(fabsf(x)-halfW, fabsf(y)-halfH);
        if(folga<maisPerto) maisPerto=folga;
    }
    printf("  2 milhoes de sorteios: %d cairam dentro da tela\n",dentro);
    printf("  ponto que mais chegou perto da borda: %.1f px PARA FORA\n",maisPerto);
    check(dentro==0,"nenhum spawn dentro da tela, em nenhum angulo");
    check(maisPerto>0.0f,"todo ponto fica fora do retangulo da tela");

    printf("\n-- raios na ordem certa --\n");
    printf("  anel %.0f-%.0f | perseguicao %.0f | despawn %.0f\n",
        enemySpawnRingMin,enemySpawnRingMax,enemyChaseRadius,enemyDespawnRadius);
    check(enemyChaseRadius > enemySpawnRingMax,"persegue de mais longe do que nasce (senao so vagaria)");
    check(enemyDespawnRadius > enemyChaseRadius,"some de mais longe do que persegue");
    for(int d=0;d<DIFFICULTY_COUNT;d++){
        float r = enemyChaseRadius*DIFFICULTIES[d].chaseRangeScale;
        if(r > enemyDespawnRadius-100.0f) r = enemyDespawnRadius-100.0f;   // o teto do main.cpp
        char m[90]; snprintf(m,90,"%s: raio %.0f fica abaixo do despawn",DIFFICULTIES[d].name,r);
        check(r < enemyDespawnRadius && r > enemySpawnRingMax, m);
    }

    printf("\n-- ritmo das levas --\n");
    printf("  %-10s %s\n","mortes","intervalo");
    float prevI=1e9f; bool monoI=true;
    for(int k=0;k<=360;k+=60){
        float iv=enemySpawnInterval(k,0.0f);
        if(iv>prevI+1e-6f) monoI=false;
        prevI=iv;
        printf("  %-10d %.2fs\n",k,iv);
    }
    check(monoI,"o intervalo so encurta");
    check(enemySpawnInterval(0,0.0f)==enemySpawnIntervalStart,"comeca no intervalo inicial");
    check(fabsf(enemySpawnInterval(99999,0.0f)-enemySpawnIntervalMin)<1e-5f,"chega no intervalo minimo");

    printf("\n-- populacao-alvo por dificuldade --\n");
    printf("  %-9s %-9s %-9s %s\n","modo","inicio","3min","fim");
    for(int d=0;d<DIFFICULTY_COUNT;d++){
        const DifficultySettings& r=DIFFICULTIES[d];
        printf("  %-9s %-9d %-9d %d\n",r.name,
            enemyTargetPopulation(r,0,0.0f),
            enemyTargetPopulation(r,0,180.0f),
            enemyTargetPopulation(r,99999,99999.0f));

        char m[110];
        snprintf(m,110,"%s: o alvo comeca exatamente no initialEnemies",r.name);
        check(enemyTargetPopulation(r,0,0.0f)==r.initialEnemies,m);
        snprintf(m,110,"%s: o alvo termina exatamente no peakEnemies",r.name);
        check(enemyTargetPopulation(r,99999,99999.0f)==r.peakEnemies,m);
        snprintf(m,110,"%s: o alvo nunca passa do teto tecnico",r.name);
        bool dentro=true;
        for(int k=0;k<=1200;k+=13)
            if(enemyTargetPopulation(r,k,0.0f)>enemyPopulationCap) dentro=false;
        check(dentro,m);
        snprintf(m,110,"%s: o alvo so cresce ao longo da run",r.name);
        int prev=-1; bool sobe=true;
        for(int k=0;k<=1200;k+=13){
            int t=enemyTargetPopulation(r,k,0.0f);
            if(t<prev) sobe=false;
            prev=t;
        }
        check(sobe,m);
        snprintf(m,110,"%s: peakEnemies cabe no teto tecnico",r.name);
        check(r.peakEnemies<=enemyPopulationCap,m);
    }
    check(DIFFICULTIES[DIFFICULTY_EASY].peakEnemies <
          DIFFICULTIES[DIFFICULTY_NORMAL].peakEnemies &&
          DIFFICULTIES[DIFFICULTY_NORMAL].peakEnemies <
          DIFFICULTIES[DIFFICULTY_HARD].peakEnemies,
          "a horda do fim cresce do facil para o dificil");
    check(DIFFICULTIES[DIFFICULTY_HARD].peakEnemies==150,
          "o dificil herdou os 150 que os TRES modos faziam antes");

    printf("\n-- a leva preenche a falta, nunca estoura --\n");
    printf("  %-10s %s\n","faltando","a leva traz");
    for(int falta : {0,1,3,8,20,45,150})
        printf("  %-10d %d\n",falta,enemyWaveSize(falta));
    check(enemyWaveSize(0)==0,"horda cheia nao gera leva");
    check(enemyWaveSize(-5)==0,"falta negativa nao gera leva");
    for(int falta=1;falta<=400;falta++){
        if(enemyWaveSize(falta)<1){ check(false,"falta de verdade com leva vazia"); break; }
        if(enemyWaveSize(falta)>falta){ check(false,"a leva estourou o alvo"); break; }
    }
    check(enemyWaveSize(1)==1,"faltando 1, vem 1 (sem travar abaixo do alvo)");
    check(enemyWaveSize(40)==10,"faltando 40, vem um quarto");

    printf("\n-- tempo e mortes: vale o mais adiantado --\n");
    check(fabsf(runProgressFraction(0,0.0f))<1e-6f,"run nova = progresso 0");
    check(fabsf(runProgressFraction(99999,0.0f)-1.0f)<1e-6f,"so por mortes chega a 1");
    check(fabsf(runProgressFraction(0,99999.0f)-1.0f)<1e-6f,"so por tempo chega a 1");
    check(runProgressFraction(150,0.0f)==runProgressFraction(150,10.0f),"o maior dos dois manda");

    printf("\n-- populacao: quanto entra por segundo no pior caso --\n");
    {
        const float iv=enemySpawnInterval(99999,0.0f);
        for(int d=0;d<DIFFICULTY_COUNT;d++){
            const DifficultySettings& r=DIFFICULTIES[d];
            // Do mapa vazio ate 80% do alvo, so com levas (sem contar a
            // reposicao por morte): e o alivio que sobra depois de limpar tudo.
            int pop=0; float t=0.0f;
            while(pop < (int)(r.peakEnemies*0.8f) && t<300.0f){
                pop += enemyWaveSize(r.peakEnemies-pop);
                t += iv;
            }
            printf("  %-9s limpar tudo no fim da run: %.1fs para voltar a 80%% do alvo (%d)\n",
                   r.name,t,r.peakEnemies);
        }
        check(enemyPopulationCap>=DIFFICULTIES[DIFFICULTY_HARD].peakEnemies,"o teto cabe o maior alvo");
    }
    printf("\n%s\n",fails?"=== FALHAS ===":"=== TUDO OK ===");
    return fails;
}
