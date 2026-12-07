#include "runProgression.h"
#include <cstdio>
#include <cmath>
int fails=0;
static void check(bool ok,const char*m){ printf("  %-56s %s\n",m,ok?"ok":"FALHOU"); if(!ok) fails++; }
int main(){
    printf("-- alcance do tiro, por numero de cartas --\n");
    printf("  (velocidade da bala: 10px por frame a 60fps = 600px/s)\n");
    PlayerRunStats p; RunProgress run;
    printf("  %-8s %-10s %-10s %s\n","cartas","alcance","segundos","telas (meia tela = 640px)");
    float base=p.projectileRange;
    for(int i=0;i<=4;i++){
        if(i) applyUpgrade(UP_RANGE,p,run);
        printf("  %-8d %-10.0f %-10.2f %.2f\n",i,p.projectileRange,p.projectileRange/600.0f,p.projectileRange/640.0f);
    }
    check(fabsf(base-420.0f)<0.01f,"base em 420px (antes: 5s = 3000px)");
    check(p.projectileRange>base*2.0f && p.projectileRange<base*2.6f,"4 cartas mais que dobram, sem explodir");
    check(run.upgradeTaken[UP_RANGE]==4,"contou as 4");
    {
        PlayerRunStats q; RunProgress r2; int taken=0;
        for(int i=0;i<20;i++){ if(!isUpgradeAvailable(UP_RANGE,q,r2)) break; applyUpgrade(UP_RANGE,q,r2); taken++; }
        check(taken==UPGRADES[UP_RANGE].maxTimes,"teto de cartas respeitado");
    }
    { const PlayerRunStats d; check(d.projectileRange==420.0f,"padrao do struct zera entre runs"); }
    printf("\n-- tabela x enum --\n");
    printf("  UPGRADE_COUNT=%d  UP_RANGE -> '%s'\n",UPGRADE_COUNT,UPGRADES[UP_RANGE].name);
    check(UPGRADES[UP_RANGE].name[0]=='+' && UPGRADES[UP_RANGE].name[1]=='A',"UP_RANGE aponta para +ALCANCE");
    check(UPGRADES[UP_REGEN].name[0]=='R',"UP_REGEN continua em REGENERACAO");
    check(UPGRADES[UP_SMG].name[0]=='S',"UP_SMG continua em SMG");
    printf("\n%s\n", fails?"=== FALHAS ===":"=== TUDO OK ===");
    return fails;
}
