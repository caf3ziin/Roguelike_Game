#include "runProgression.h"
#include <cstdio>
#include <cmath>
int fails=0;
static void check(bool ok,const char*m){ printf("  %-58s %s\n",m,ok?"ok":"FALHOU"); if(!ok) fails++; }

// Reproduz a economia do main.cpp
struct Economia {
    int gold=0, runGold=0, bankedGold=0, killsSinceBank=0;
    Difficulty dif=DIFFICULTY_NORMAL;
    int lastPayout=0, lastEarned=0;
    // Espelha o currentGoldKeepRatio do main: com chefe por matar a rampa
    // para em runGoldBossKeep, e os ultimos pontos saem do deposito.
    int bossesKilled=0;
    float ratio() const { return dif==DIFFICULTY_EASY?1.0f:
        runGoldKeepRatio(killsSinceBank, bossesKilled<3); }
    void matar(int ouro){ killsSinceBank++; runGold+=ouro; }
    // No main, bankRunGold so e chamado ao matar um chefe - entao depositar e
    // matar chefe sao a mesma coisa, e o contador tem que andar junto.
    void bank(){ bankedGold+=runGold; runGold=0; killsSinceBank=0; bossesKilled++; }
    void cashOut(){
        int pay=bankedGold+(int)(runGold*ratio());
        lastEarned=bankedGold+runGold; lastPayout=pay;
        gold+=pay; bankedGold=0; runGold=0; killsSinceBank=0;
    }
};

int main(){
    printf("-- a rampa --\n");
    printf("  %-8s %-11s %s\n","mortes","com chefe","sem chefe");
    for(int k : {0,10,25,40,60,80,100,150,300})
        printf("  %-8d %-11.0f %.0f%%\n",k,runGoldKeepRatio(k,true)*100.0f,
               runGoldKeepRatio(k,false)*100.0f);
    check(fabsf(runGoldKeepRatio(0,true)-0.50f)<1e-6f,"comeca em 50%");
    check(fabsf(runGoldKeepRatio(runGoldFullAtKills,true)-runGoldBossKeep)<1e-5f,
          "com chefe por matar, a rampa fecha em 90% nas 100 mortes");
    check(runGoldKeepRatio(5000,true)<=runGoldBossKeep+1e-6f,
          "com chefe por matar, NUNCA chega a 100% - esse resto e do chefe");
    check(runGoldKeepRatio(5000,false)>=1.0f-1e-6f,
          "com os tres chefes mortos, a rampa volta a fechar em 100%");
    float prev=-1; bool mono=true;
    for(int k=0;k<=400;k++){ float v=runGoldKeepRatio(k,true); if(v<prev-1e-6f) mono=false; prev=v; }
    check(mono,"so sobe, nunca desce");
    bool teto=true; for(int k=0;k<=5000;k++) if(runGoldKeepRatio(k,true)>1.0f) teto=false;
    check(teto,"nunca passa de 100%");
    check(runGoldKeepRatio(-50,true)==runGoldKeepRatio(0,true),"mortes negativas nao quebram a conta");

    printf("\n-- caminhos de fim de run (2 de ouro por morte) --\n");
    struct Caso { const char* nome; int kills; int bosses; bool easy; };
    const Caso casos[] = {
        {"morre com 20 mortes",20,0,false},
        {"morre com 60 mortes",60,0,false},
        {"morre com 100 mortes",100,0,false},
        {"abandona com 40 mortes",40,0,false},
        {"morre com 20 no FACIL",20,0,true},
        {"mata 1 chefe e sai",100,1,false},
        {"mata 1 chefe, continua e morre 30 depois",130,1,false},
        {"mata 2 chefes e sai",200,2,false},
    };
    for(const Caso& c : casos){
        Economia e; e.dif = c.easy?DIFFICULTY_EASY:DIFFICULTY_NORMAL;
        int killsFeitos=0;
        for(int b=0;b<c.bosses;b++){
            while(killsFeitos < (b+1)*100){ e.matar(2); killsFeitos++; }
            e.bank();
        }
        while(killsFeitos < c.kills){ e.matar(2); killsFeitos++; }
        e.cashOut();
        printf("  %-42s juntou %3d -> levou %3d (%.0f%%)\n",
            c.nome, e.lastEarned, e.lastPayout,
            e.lastEarned? 100.0f*e.lastPayout/e.lastEarned : 0.0f);
        char m[90]; snprintf(m,90,"%s: nunca leva mais do que juntou",c.nome);
        check(e.lastPayout<=e.lastEarned,m);
        snprintf(m,90,"%s: nunca leva menos que metade",c.nome);
        check(e.lastPayout*2>=e.lastEarned,m);
        snprintf(m,90,"%s: zera os contadores no fim",c.nome);
        check(e.runGold==0&&e.bankedGold==0&&e.killsSinceBank==0,m);
    }

    printf("\n-- o deposito do chefe trava mesmo? --\n");
    {
        Economia e;
        for(int k=0;k<100;k++) e.matar(2);   // 200 de ouro em risco
        int antes=e.runGold;
        e.bank();
        printf("  antes do chefe: %d em risco, 0 garantido\n",antes);
        printf("  depois do chefe: %d em risco, %d garantido\n",e.runGold,e.bankedGold);
        check(e.bankedGold==antes&&e.runGold==0,"tudo que estava em risco virou garantido");
        check(e.killsSinceBank==0,"a rampa reseta para o trecho novo");
        // agora morre sem matar mais nada: tem de levar o garantido inteiro
        e.cashOut();
        printf("  morreu logo depois: levou %d\n",e.lastPayout);
        check(e.lastPayout==antes,"morrer logo apos o chefe nao perde o depositado");
    }
    {
        // continua, junta mais 50 e morre: garantido inteiro + metade do novo
        Economia e;
        for(int k=0;k<100;k++) e.matar(2);
        e.bank();
        for(int k=0;k<25;k++) e.matar(2);      // 50 novo, 25 mortes -> 62,5%
        float r=e.ratio(); int esperado=200+(int)(50*r);
        e.cashOut();
        printf("  continuou, juntou 50 com 25 mortes (%.1f%%): levou %d (esperado %d)\n",
               r*100.0f,e.lastPayout,esperado);
        check(e.lastPayout==esperado,"garantido inteiro + fatia do novo");
        check(e.lastPayout>200,"continuar depois do chefe nunca sai perdendo");
    }

    printf("\n-- continuar nunca pode ser pior que parar --\n");
    {
        bool sempreMelhor=true;
        for(int novoOuro=0;novoOuro<=400;novoOuro+=10){
            for(int novasMortes=0;novasMortes<=120;novasMortes+=10){
                Economia parar; parar.bankedGold=200; parar.cashOut();
                Economia seguir; seguir.bankedGold=200;
                seguir.runGold=novoOuro; seguir.killsSinceBank=novasMortes;
                seguir.cashOut();
                if(seguir.lastPayout < parar.lastPayout) sempreMelhor=false;
            }
        }
        check(sempreMelhor,"com a trava, seguir jogando nunca rende menos que sair");
    }

    printf("\n-- o facil nao tem rampa --\n");
    {
        Economia e; e.dif=DIFFICULTY_EASY;
        for(int k=0;k<10;k++) e.matar(2);
        e.cashOut();
        printf("  facil, 10 mortes, 20 de ouro: levou %d\n",e.lastPayout);
        check(e.lastPayout==20,"no facil leva 100% mesmo morrendo cedo");
    }
    printf("\n%s\n",fails?"=== FALHAS ===":"=== TUDO OK ===");
    return fails;
}
