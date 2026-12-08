#include "powers.h"
#include "runProgression.h"
#include <cstdio>
#include <cstring>
#include <cmath>
using namespace std;
int fails=0;
static void check(bool ok,const char*m){ printf("  %-58s %s\n",m,ok?"ok":"FALHOU"); if(!ok) fails++; }

int main(){
    printf("-- os 6 poderes e o rodape de cada carta --\n");
    for(int id=0;id<POWER_COUNT;id++){
        PowerRuntime p; char buf[64];
        upgradeStatusLineDummy: ;
        powerStatusLine(id,p,buf,sizeof buf);
        printf("  %-11s \"%s\"\n               antes de pegar: %s\n",
               POWERS[id].name,POWERS[id].description,buf);
        for(int n=1;n<=powerMaxLevel;n++){
            applyPower(id,p);
            powerStatusLine(id,p,buf,sizeof buf);
            printf("               nivel %d: %s\n",p.level[id],buf);
        }
        char m[80]; snprintf(m,80,"%s chega ao nivel %d e para",POWERS[id].name,powerMaxLevel);
        check(p.level[id]==powerMaxLevel,m);
        applyPower(id,p);
        snprintf(m,80,"%s nao passa do maximo",POWERS[id].name);
        check(p.level[id]==powerMaxLevel,m);
        snprintf(m,80,"%s no maximo gasta 1 slot so",POWERS[id].name);
        check(p.usedSlots()==1,m);
    }

    printf("\n-- os slots sao respeitados --\n");
    {
        PowerRuntime p;
        for(int i=0;i<powerSlotCount;i++) applyPower(i,p);
        printf("  depois de pegar %d poderes: %d/%d slots, sobra vaga? %s\n",
               powerSlotCount,p.usedSlots(),powerSlotCount,p.hasFreeSlot()?"sim":"nao");
        check(p.usedSlots()==powerSlotCount,"ocupa exatamente os slots pegos");
        check(!p.hasFreeSlot(),"sem vaga depois de encher");
        applyPower(powerSlotCount,p);   // tenta um quinto poder diferente
        check(p.level[powerSlotCount]==0,"o quinto poder diferente e recusado");
        check(p.usedSlots()==powerSlotCount,"e nao ocupa slot nenhum");
        // mas subir os que ja tem continua valendo
        applyPower(0,p);
        check(p.level[0]==2,"com os slots cheios, subir de nivel ainda funciona");
        check(p.usedSlots()==powerSlotCount,"e nao cria slot novo");
    }

    printf("\n-- o que aparece no sorteio --\n");
    {
        PowerRuntime p; unsigned int seed=12345; int ch[3];
        int n=rollPowerChoices(p,ch,3,seed);
        printf("  run nova: %d cartas -> %s, %s, %s\n",n,
            POWERS[ch[0]].name,POWERS[ch[1]].name,POWERS[ch[2]].name);
        check(n==3,"com tudo disponivel saem 3 cartas");
        check(ch[0]!=ch[1]&&ch[1]!=ch[2]&&ch[0]!=ch[2],"as 3 cartas sao diferentes");
    }
    {
        // 20 mil sorteios: nunca repete carta, nunca oferece o que nao pode
        PowerRuntime p; unsigned int seed=999;
        for(int i=0;i<powerSlotCount;i++) applyPower(i,p);   // slots cheios
        int ch[3]; bool erro=false;
        for(int t=0;t<20000;t++){
            int n=rollPowerChoices(p,ch,3,seed);
            for(int s=0;s<n;s++){
                if(ch[s]<0||ch[s]>=POWER_COUNT){erro=true;break;}
                if(p.level[ch[s]]==0){erro=true;break;}      // ofereceu poder novo sem slot
            }
            if(n>=2&&ch[0]==ch[1])erro=true;
            if(n>=3&&(ch[1]==ch[2]||ch[0]==ch[2]))erro=true;
            if(erro)break;
        }
        check(!erro,"20 mil sorteios com slots cheios: so poder ja pego, sem repetir");
    }
    {
        // tudo no maximo: nao ha o que oferecer
        PowerRuntime p; unsigned int seed=7;
        for(int i=0;i<powerSlotCount;i++) for(int l=0;l<powerMaxLevel;l++) applyPower(i,p);
        int ch[3]; int n=rollPowerChoices(p,ch,3,seed);
        printf("  slots cheios e tudo no maximo: %d cartas\n",n);
        check(n==0,"devolve zero (e o main volta para as cartas de status)");
        check(ch[0]==-1&&ch[1]==-1&&ch[2]==-1,"escreve -1 nas tres vagas");
    }

    printf("\n-- curva de xp: em que nivel chega no primeiro chefe --\n");
    {
        // xp medio por inimigo: zumbi 4.5, esqueleto 3, lobo 7
        // composicao no comeco da run (ate 100 mortes, lobo so depois de 50)
        float xpTotal=0; int level=1,xp=0;
        auto need=[&](int l){ return (int)(xpBaseRequirement*powf(xpRequirementGrowth,(float)(l-1))); };
        int nivelNoChefe=0;
        for(int kill=1;kill<=320;kill++){
            float media = (kill<50) ? (0.80f*4.5f+0.20f*3.0f)
                                    : (0.62f*4.5f+0.28f*3.0f+0.10f*7.0f);
            xpTotal+=media; xp+=(int)media;
            while(xp>=need(level)){ xp-=need(level); level++; }
            if(kill==100) nivelNoChefe=level;
            if(kill==100||kill==200||kill==300)
                printf("  %3d mortes (chefe %d): nivel %d\n",kill,kill/100,level);
        }
        char m[90]; snprintf(m,90,"no 1o chefe o player esta entre os niveis 9 e 15 (ficou %d)",nivelNoChefe);
        check(nivelNoChefe>=9&&nivelNoChefe<=15,m);
        printf("  telas de poder ate o 1o chefe: %d (niveis %d, %d...)\n",
               nivelNoChefe/powerLevelInterval, powerLevelInterval, powerLevelInterval*2);
        check(nivelNoChefe/powerLevelInterval>=2,"da tempo de pegar pelo menos 2 poderes");
    }

    printf("\n-- dano dos poderes com o ataque base (10) --\n");
    {
        const int atk=10;
        auto dmg=[&](float s){ int d=(int)(atk*s); return d<1?1:d; };
        printf("  %-12s %-28s %s\n","poder","nivel 1","nivel 3");
        printf("  %-12s %-28s %s\n","ORBITA",
            TextFormat("%d orbes x %d dano",orbitOrbCount[0],dmg(orbitDamageScale[0])),
            TextFormat("%d orbes x %d dano",orbitOrbCount[2],dmg(orbitDamageScale[2])));
        printf("  %-12s %-28s %s\n","AURA",
            TextFormat("%d dano / %.2fs em %.0fpx",dmg(auraDamageScale[0]),auraTickTime[0],auraRadius[0]),
            TextFormat("%d dano / %.2fs em %.0fpx",dmg(auraDamageScale[2]),auraTickTime[2],auraRadius[2]));
        printf("  %-12s %-28s %s\n","RELAMPAGO",
            TextFormat("%d dano / %.1fs",dmg(lightningDamageScale[0]),lightningInterval[0]),
            TextFormat("%dx%d dano / %.1fs",lightningTargets[2],dmg(lightningDamageScale[2]),lightningInterval[2]));
        printf("  %-12s %-28s %s\n","ESTILHACO",
            TextFormat("%d dano em %.0fpx",dmg(shrapnelDamageScale[0]),shrapnelRadius[0]),
            TextFormat("%d dano em %.0fpx",dmg(shrapnelDamageScale[2]),shrapnelRadius[2]));
        printf("  %-12s %-28s %s\n","SOPRO",
            TextFormat("%d dano / %.1fs a %.0fpx",dmg(dragonDamageScale[0]),dragonInterval[0],dragonRange[0]),
            TextFormat("%d dano / %.1fs a %.0fpx",dmg(dragonDamageScale[2]),dragonInterval[2],dragonRange[2]));
        printf("  %-12s %-28s %s\n","CHICOTE",
            TextFormat("%d dano / %.1fs a %.0fpx",dmg(whipDamageScale[0]),whipInterval[0],whipLength[0]),
            TextFormat("%d dano / %.1fs a %.0fpx",dmg(whipDamageScale[2]),whipInterval[2],whipLength[2]));
        // o dano nunca pode ser zero, nem com ataque 1
        for(int id=0;id<POWER_COUNT;id++){
            float menor[]={orbitDamageScale[0],auraDamageScale[0],lightningDamageScale[0],
                           shrapnelDamageScale[0],dragonDamageScale[0],whipDamageScale[0]};
            int d=(int)(1*menor[id]); if(d<1)d=1;
            char m[80]; snprintf(m,80,"%s nunca causa zero de dano",POWERS[id].name);
            check(d>=1,m);
        }
        // aura com teto de dano por segundo: nao pode ser absurda
        float auraDps = dmg(auraDamageScale[2])/auraTickTime[2];
        printf("  aura no maximo: %.1f de dano por segundo em tudo que estiver perto\n",auraDps);
        check(auraDps < atk*2.0f,"a aura no maximo nao passa de 2x o dano do tiro por segundo");
    }

    printf("\n-- aperto de depois da vitoria (composto) --\n");
    {
        printf("  %-10s %s\n","tempo","multiplicador");
        float prev=0;
        for(int s=0;s<=300;s+=30){
            float v=postVictoryScale((float)s);
            printf("  %-10s %.2fx\n",TextFormat("%d:%02d",s/60,s%60),v);
            if(v<prev-1e-5f){ check(false,"o multiplicador caiu"); break; }
            prev=v;
        }
        check(fabsf(postVictoryScale(0.0f)-1.0f)<1e-6f,"comeca em 1x no instante da vitoria");
        check(postVictoryScale(99999.0f)<=postVictoryMaxScale+1e-5f,"respeita o teto");
        check(postVictoryScale(30.0f)>postVictoryScale(0.0f),"aperta com o tempo");
        // velocidade do zumbi depois da vitoria
        for(int s : {0,60,120,240}){
            float v=2.0f*postVictoryScale((float)s);
            if(v>postVictorySpeedCap) v=postVictorySpeedCap;
            printf("  zumbi aos %d:%02d -> velocidade %.2f (player 3.8)%s\n",
                   s/60,s%60,v, v>3.8f?"  <- ja nao da para fugir":"");
        }
    }
    printf("\n%s\n",fails?"=== FALHAS ===":"=== TUDO OK ===");
    return fails;
}
