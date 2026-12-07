#include "skillTreeDescriptions.h"
#include "runProgression.h"
#include "Powers.h"
#include <cstdio>
#include <cstring>
int fails=0;
static void check(bool ok,const char*m){ printf("  %-58s %s\n",m,ok?"ok":"FALHOU"); if(!ok) fails++; }

int main(){
    SkillValues v; v.attackPerLevel=5; v.defensePerLevel=5; v.speedPerLevel=0.4f;
    v.goldChancePerLevel=10; v.goldAmountPerLevel=1; v.healthPerLevel=15;
    v.xpPercentPerLevel=12; v.revivePercent=40;

    printf("-- todos os nos de todos os ramos tem nome e descricao --\n");
    const char* nomes[SKILL_BRANCH_COUNT]={"ATAQUE","DEFESA","MOVIMENTO","ARMAS","OURO",
                                           "VITALIDADE","EXPERIENCIA","ESCOLHA","REVIVE"};
    for(int b=0;b<SKILL_BRANCH_COUNT;b++){
        SkillBranch br=(SkillBranch)b;
        int n=getSkillNodeCount(br);
        printf("  %-12s (%d nos)\n",nomes[b],n);
        for(int i=0;i<n;i++){
            const char* nome=getSkillName(br,i);
            const char* desc=getSkillDescription(br,i,v);
            printf("     %d. %-16s %s\n",i+1,nome,desc);
            char m[90];
            snprintf(m,90,"%s no %d: tem nome",nomes[b],i+1);
            check(nome&&strcmp(nome,"???")!=0,m);
            snprintf(m,90,"%s no %d: tem descricao",nomes[b],i+1);
            check(desc&&strcmp(desc,"Descricao indisponivel")!=0,m);
        }
    }

    printf("\n-- indices invalidos nao leem fora da tabela --\n");
    for(int b=0;b<SKILL_BRANCH_COUNT;b++){
        SkillBranch br=(SkillBranch)b; int n=getSkillNodeCount(br);
        check(strcmp(getSkillName(br,-1),"???")==0,"nivel -1 devolve ???");
        check(strcmp(getSkillName(br,n),"???")==0,"nivel acima do teto devolve ???");
        check(strcmp(getSkillName(br,999),"???")==0,"nivel absurdo devolve ???");
    }
    check(getSkillNodeCount((SkillBranch)-1)==0,"ramo invalido tem zero nos");
    check(getSkillNodeCount(SKILL_BRANCH_COUNT)==0,"SKILL_BRANCH_COUNT tem zero nos");

    printf("\n-- nenhum ramo passa do SKILL_MAX_NODES --\n");
    for(int b=0;b<SKILL_BRANCH_COUNT;b++){
        char m[80]; snprintf(m,80,"%s cabe em SKILL_MAX_NODES",nomes[b]);
        check(getSkillNodeCount((SkillBranch)b)<=SKILL_MAX_NODES,m);
    }

    printf("\n-- cartas da tela de melhoria --\n");
    printf("  base %d, teto %d\n",levelUpBaseCards,levelUpMaxCards);
    check(levelUpBaseCards+getSkillNodeCount(SKILL_CHOICE)==levelUpMaxCards,
          "o ramo ESCOLHA leva exatamente do base ao teto de cartas");
    // o sorteio de poder respeita a contagem pedida
    {
        PowerRuntime p; unsigned seed=42; int ch[levelUpMaxCards];
        for(int n=1;n<=levelUpMaxCards;n++){
            for(int i=0;i<levelUpMaxCards;i++) ch[i]=-1;
            int saiu=rollPowerChoices(p,ch,n,seed);
            bool dup=false;
            for(int i=0;i<saiu;i++) for(int j=i+1;j<saiu;j++) if(ch[i]==ch[j]) dup=true;
            char m[80]; snprintf(m,80,"pedindo %d cartas de poder saem %d, sem repetir",n,saiu);
            check(saiu==(n<POWER_COUNT?n:POWER_COUNT) && !dup, m);
        }
    }
    {
        // 5 cartas de status: o bolo de 14 melhorias aguenta?
        PlayerRunStats st; RunProgress run; std::mt19937 g(7);
        bool ok=true;
        for(int t=0;t<5000;t++){
            rollUpgradeChoices(run,st,g,levelUpMaxCards);
            if(run.choiceCount!=levelUpMaxCards) ok=false;
            for(int i=0;i<run.choiceCount;i++){
                if(run.choices[i]<0||run.choices[i]>=UPGRADE_COUNT) ok=false;
                for(int j=i+1;j<run.choiceCount;j++) if(run.choices[i]==run.choices[j]) ok=false;
            }
        }
        check(ok,"5 mil sorteios de 5 cartas de status: sempre 5, sem repetir");
    }

    printf("\n-- vida com o ramo VITALIDADE --\n");
    {
        const PlayerRunStats base;
        for(int nivel=0;nivel<=getSkillNodeCount(SKILL_VITALITY);nivel++)
            printf("  %d nos -> %d de vida maxima\n",nivel,base.maxHealthPoints+nivel*15);
        check(base.maxHealthPoints+getSkillNodeCount(SKILL_VITALITY)*15==190,
              "ramo cheio leva a vida de 100 para 190");
    }

    printf("\n-- xp com o ramo EXPERIENCIA --\n");
    {
        int n=getSkillNodeCount(SKILL_EXPERIENCE);
        for(int nivel=0;nivel<=n;nivel++){
            float mult=1.0f+nivel*12/100.0f;
            int xp=(int)(5*mult); if(xp<1)xp=1;
            printf("  %d nos -> +%d%% de xp (um orbe de 5 vira %d)\n",nivel,nivel*12,xp);
        }
        check(n*12==48,"ramo cheio da +48% de xp");
    }
    printf("\n%s\n",fails?"=== FALHAS ===":"=== TUDO OK ===");
    return fails;
}
