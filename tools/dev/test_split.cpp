#include "runProgression.h"
#include "powers.h"
#include "skillTreeDescriptions.h"
#include <cstdio>
#include <cstring>
#include <cmath>
int fails=0;
static void check(bool ok,const char*m){ printf("  %-58s %s\n",m,ok?"ok":"FALHOU"); if(!ok) fails++; }

int main(){
    printf("-- os dois stats comecam iguais --\n");
    const PlayerRunStats base;
    printf("  fisico %d, magico %d\n",base.attackPower,base.magicPower);
    check(base.attackPower==base.magicPower,"fisico e magico comecam no mesmo valor");
    check(base.magicPower>0,"magico nao comeca em zero (poder novo nunca nasce inutil)");

    printf("\n-- FORCA so mexe no fisico, ARCANO so no magico --\n");
    {
        PlayerRunStats p; RunProgress r;
        for(int i=0;i<3;i++) applyUpgrade(UP_DAMAGE,p,r);
        printf("  3 FORCA  -> fisico %d, magico %d\n",p.attackPower,p.magicPower);
        check(p.attackPower==base.attackPower+12,"3 FORCA dao +12 fisico");
        check(p.magicPower==base.magicPower,"3 FORCA nao mexem no magico");
    }
    {
        PlayerRunStats p; RunProgress r;
        for(int i=0;i<3;i++) applyUpgrade(UP_MAGIC,p,r);
        printf("  3 ARCANO -> fisico %d, magico %d\n",p.attackPower,p.magicPower);
        check(p.magicPower==base.magicPower+12,"3 ARCANO dao +12 magico");
        check(p.attackPower==base.attackPower,"3 ARCANO nao mexem no fisico");
    }
    {
        PlayerRunStats p; RunProgress r; char buf[64];
        applyUpgrade(UP_MAGIC,p,r); applyUpgrade(UP_MAGIC,p,r);
        upgradeStatusLine(UP_MAGIC,p,r,buf,sizeof buf);
        printf("  rodape da carta ARCANO: \"%s\"\n",buf);
        check(strstr(buf,"+8")&&strstr(buf,"magico"),"o rodape mostra o magico acumulado");
        upgradeStatusLine(UP_DAMAGE,p,r,buf,sizeof buf);
        check(!strstr(buf,"magico"),"o rodape da FORCA fala de fisico, nao de magico");
    }
    check(strcmp(UPGRADES[UP_MAGIC].name,"ARCANO")==0,"UP_MAGIC aponta para a carta ARCANO");
    check(UPGRADES[UP_MAGIC].maxTimes==0,"ARCANO nao tem teto, como a FORCA");

    printf("\n-- ramo ARCANO na arvore --\n");
    {
        int n=getSkillNodeCount(SKILL_ARCANE);
        SkillValues v; v.magicPerLevel=5;
        printf("  %d nos:\n",n);
        for(int i=0;i<n;i++)
            printf("    %d. %-12s %s\n",i+1,getSkillName(SKILL_ARCANE,i),
                   getSkillDescription(SKILL_ARCANE,i,v));
        check(n==6,"o ramo tem 6 nos");
        check(strcmp(getSkillName(SKILL_ARCANE,0),"???")!=0,"os nos tem nome");
        printf("  ramo cheio: magico vai de %d para %d\n",base.magicPower,base.magicPower+n*5);
    }

    printf("\n-- dano dos poderes agora sai do magico --\n");
    {
        auto dano=[&](int magico,float esc){ int d=(int)(magico*esc); return d<1?1:d; };
        printf("  %-12s %-16s %s\n","poder","magico 10","magico 40 (ramo+cartas)");
        printf("  %-12s %-16d %d\n","AURA n1",dano(10,auraDamageScale[0]),dano(40,auraDamageScale[0]));
        printf("  %-12s %-16d %d\n","ESTILHACO n1",dano(10,shrapnelDamageScale[0]),dano(40,shrapnelDamageScale[0]));
        printf("  %-12s %-16d %d\n","ESTILHACO n3",dano(10,shrapnelDamageScale[2]),dano(40,shrapnelDamageScale[2]));
        printf("  %-12s %-16d %d\n","RELAMPAGO n3",dano(10,lightningDamageScale[2]),dano(40,lightningDamageScale[2]));
    }

    printf("\n-- estilhaco depois do conserto --\n");
    printf("  %-8s %-10s %-10s %s\n","nivel","escala","espera","raio");
    for(int i=0;i<powerMaxLevel;i++)
        printf("  %-8d %-10.2f %-10.1fs %.0fpx\n",i+1,shrapnelDamageScale[i],shrapnelCooldown[i],shrapnelRadius[i]);
    // O que vale conferir mudou: o numero nao e mais o que segura o poder, a
    // ESPERA e. O teto agora e dano por segundo, nao dano por estouro.
    check(shrapnelDamageScale[2]<=0.70f,"nivel 3 bem abaixo do 1.00 de antes");
    {
        // Pior caso honesto: aglomeracao de 8 inimigos, estourando sem parar.
        const int magico=40;
        float dps=(int)(magico*shrapnelDamageScale[2])*8/shrapnelCooldown[2];
        printf("  pior caso (magico 40, 8 inimigos): %.0f de dano por segundo\n",dps);
        // antes: 2 mortes/s, sem espera, encadeando -> uma ordem de grandeza acima
        float antes=(int)(magico*1.00f)*8*2*2;
        printf("  mesmo caso antes do conserto: %.0f por segundo (%.0fx mais)\n",antes,antes/dps);
        check(dps < antes/4.0f,"o teto caiu para menos de um quarto do que era");
    }
    bool sobe=true; for(int i=1;i<powerMaxLevel;i++) if(shrapnelDamageScale[i]<=shrapnelDamageScale[i-1]) sobe=false;
    check(sobe,"a escala ainda cresce com o nivel");
    bool desce=true; for(int i=1;i<powerMaxLevel;i++) if(shrapnelCooldown[i]>=shrapnelCooldown[i-1]) desce=false;
    check(desce,"a espera encurta com o nivel");
    check(fabsf(shrapnelCooldown[0]-2.0f)<1e-6f,"espera de 2s no nivel 1");
    // pior caso: quantos estouros por segundo
    printf("  no talo: 1 estouro a cada %.1fs, %.0f de dano cada com magico 40\n",
           shrapnelCooldown[2], 40*shrapnelDamageScale[2]);

    printf("\n-- tempo de tela dobrado --\n");
    printf("  raio:    %.2fs\n",lightningFlashTime);
    printf("  chicote: %.2fs\n",whipFlashTime);
    check(fabsf(lightningFlashTime-0.36f)<1e-6f,"raio em 0,36s (era 0,18)");
    check(fabsf(whipFlashTime-0.36f)<1e-6f,"chicote em 0,36s (era 0,18)");

    printf("\n-- sprite do raio --\n");
    printf("  %d quadros, desenhado em %.0fx -> %.0fpx na tela\n",
           lightningFrames,lightningDrawScale,16*lightningDrawScale);
    check(lightningFrames==5,"5 quadros, como a planilha");
    check(fabsf(lightningDrawScale-4.0f)<1e-6f,"quadruplo do tamanho");
    // cada quadro tem de caber no tempo de tela
    printf("  cada quadro dura %.3fs\n",lightningFlashTime/lightningFrames);
    check(lightningFlashTime/lightningFrames > 0.05f,"cada quadro fica tempo suficiente na tela");
    printf("\n%s\n",fails?"=== FALHAS ===":"=== TUDO OK ===");
    return fails;
}
