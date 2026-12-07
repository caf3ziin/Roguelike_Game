#include "runProgression.h"
#include <cstdio>
#include <cstring>
#include <cmath>
int fails=0;
static void check(bool ok,const char*m){ printf("  %-58s %s\n",m,ok?"ok":"FALHOU"); if(!ok) fails++; }

// Reproduz o createEnemy: base -> dificuldade -> teto -> escalonamento da run
struct Base { const char* nome; int vida; float vel; bool chefe; };
static const Base BASES[] = {
    {"zumbi",35,2.0f,false},{"esqueleto",20,2.9f,false},{"lobo",35,3.5f,false},
    {"minotauro 1",500,1.6f,true},{"minotauro 2",900,1.8f,true},{"minotauro 3",1400,2.0f,true},
};
static int vidaFinal(const Base& b, Difficulty d, int mortes, float seg){
    int hp=(int)(b.vida*DIFFICULTIES[d].enemyHealthScale);
    if(hp<1) hp=1;
    if(!b.chefe) hp=(int)(hp*enemyStatScale(mortes,seg));
    return hp;
}
static float velFinal(const Base& b, Difficulty d){
    float v=b.vel*DIFFICULTIES[d].enemySpeedScale;
    if(v>enemySpeedCap) v=enemySpeedCap;
    return v;
}
int main(){
    const float playerSpeed=3.8f, dano=10.0f;
    printf("-- vida no inicio da run e tiros para matar (dano base 10) --\n");
    printf("  %-12s %-16s %-16s %-16s\n","inimigo","FACIL","NORMAL","DIFICIL");
    for(auto&b:BASES){
        char col[3][32];
        for(int d=0;d<3;d++){ int hp=vidaFinal(b,(Difficulty)d,0,0.0f);
            snprintf(col[d],32,"%d (%d tiros)",hp,(int)ceil(hp/dano)); }
        printf("  %-12s %-16s %-16s %-16s\n",b.nome,col[0],col[1],col[2]);
    }
    printf("\n-- normal: zumbi e esqueleto entre 2 e 4 tiros --\n");
    for(auto&b:BASES){
        if(b.chefe||strcmp(b.nome,"lobo")==0) continue;
        int t=(int)ceil(vidaFinal(b,DIFFICULTY_NORMAL,0,0.0f)/dano);
        char m[64]; snprintf(m,64,"%s morre em %d tiros",b.nome,t);
        check(t>=2&&t<=4,m);
    }
    printf("\n-- velocidade --\n");
    printf("  %-12s %-9s %-9s %-9s\n","inimigo","FACIL","NORMAL","DIFICIL");
    for(auto&b:BASES)
        printf("  %-12s %-9.2f %-9.2f %-9.2f\n",b.nome,
            velFinal(b,DIFFICULTY_EASY),velFinal(b,DIFFICULTY_NORMAL),velFinal(b,DIFFICULTY_HARD));
    for(auto&b:BASES){
        if(b.chefe) continue;
        char m[80]; snprintf(m,80,"%s no dificil nao passa o player (3.8)",b.nome);
        check(velFinal(b,DIFFICULTY_HARD) < playerSpeed, m);
    }
    check(velFinal(BASES[2],DIFFICULTY_HARD)>BASES[2].vel,"o lobo ainda ganha velocidade no dificil");

    printf("\n-- ouro por drop (base 1 a 3) --\n");
    for(int d=0;d<3;d++){
        int mn=1+DIFFICULTIES[d].goldValueBonus, mx=3+DIFFICULTIES[d].goldValueBonus;
        if(mn<1) mn=1; if(mx<mn) mx=mn;
        printf("  %-8s %d a %d\n",DIFFICULTIES[d].name,mn,mx);
        char m[64]; snprintf(m,64,"%s nunca larga zero moeda",DIFFICULTIES[d].name);
        check(mn>=1,m);
    }

    printf("\n-- o NORMAL e mesmo neutro? --\n");
    const DifficultySettings& n=DIFFICULTIES[DIFFICULTY_NORMAL];
    check(n.enemyHealthScale==1.0f&&n.enemySpeedScale==1.0f&&
          n.enemyAnimScale==1.0f&&n.chaseRangeScale==1.0f&&n.goldValueBonus==0,
          "todos os multiplicadores do normal valem 1");

    printf("\n-- ordem e monotonia entre os modos --\n");
    check(DIFFICULTIES[DIFFICULTY_EASY].enemyHealthScale <
          DIFFICULTIES[DIFFICULTY_NORMAL].enemyHealthScale &&
          DIFFICULTIES[DIFFICULTY_NORMAL].enemyHealthScale <
          DIFFICULTIES[DIFFICULTY_HARD].enemyHealthScale,"vida cresce facil<normal<dificil");
    check(DIFFICULTIES[DIFFICULTY_EASY].goldValueBonus <
          DIFFICULTIES[DIFFICULTY_HARD].goldValueBonus,"ouro cresce do facil para o dificil");
    check(DIFFICULTIES[DIFFICULTY_HARD].enemyAnimScale < 1.0f,"animacao do dificil e mais curta");
    for(int d=0;d<DIFFICULTY_COUNT;d++){
        check(DIFFICULTIES[d].name&&DIFFICULTIES[d].summary&&DIFFICULTIES[d].detail,
              "a linha da tabela tem os tres textos");
    }

    printf("\n-- escalonamento da run continua valendo por cima --\n");
    for(int d=0;d<3;d++)
        printf("  %-8s zumbi: inicio %d -> 150 mortes %d -> teto %d\n",DIFFICULTIES[d].name,
            vidaFinal(BASES[0],(Difficulty)d,0,0.0f),
            vidaFinal(BASES[0],(Difficulty)d,150,0.0f),
            vidaFinal(BASES[0],(Difficulty)d,300,0.0f));
    check(vidaFinal(BASES[0],DIFFICULTY_HARD,300,0.0f) >
          vidaFinal(BASES[0],DIFFICULTY_HARD,0,0.0f),"a run ainda endurece dentro do dificil");

    printf("\n%s\n",fails?"=== FALHAS ===":"=== TUDO OK ===");
    return fails;
}
