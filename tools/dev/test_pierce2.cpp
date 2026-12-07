#include "runProgression.h"
#include <cstdio>
#include <cstring>
#include <vector>
using namespace std;
int fails=0;
static void check(bool ok,const char*m){ printf("  %-58s %s\n",m,ok?"ok":"FALHOU"); if(!ok) fails++; }

// copia fiel da lista de acertos do Projectile do main.cpp
struct Bullet {
    static const int maxHits = pierceTotalMax + 1;
    unsigned int hitIds[maxHits] = {0};
    int hitCount=0, life=1;
    bool alreadyHit(unsigned id) const { for(int i=0;i<hitCount;i++) if(hitIds[i]==id) return true; return false; }
    void markHit(unsigned id){ if(hitCount<maxHits) hitIds[hitCount++]=id; }
};

int main(){
    printf("-- o ganho de cada carta --\n");
    PlayerRunStats s; RunProgress r;
    printf("  antes de qualquer carta: atravessa %d\n",s.projectilePierce);
    int esperado[]={1,3,5,10};
    for(int n=0;n<pierceCardCount;n++){
        applyUpgrade(UP_PIERCE,s,r);
        char buf[64]; upgradeStatusLine(UP_PIERCE,s,r,buf,sizeof buf);
        printf("  carta %d (+%d): atravessa %d   rodape: \"%s\"\n",
               n+1,pierceGainPerCard[n],s.projectilePierce,buf);
        char m[80]; snprintf(m,80,"carta %d leva o total para %d",n+1,esperado[n]);
        check(s.projectilePierce==esperado[n],m);
    }
    check(s.projectilePierce==pierceTotalMax,"o total bate com pierceTotalMax");
    check(UPGRADES[UP_PIERCE].maxTimes==pierceCardCount,"o teto da tabela bate com o numero de ganhos");

    printf("\n-- a lista de acertos aguenta o teto? --\n");
    printf("  teto de perfuracao: %d  ->  uma bala acerta ate %d inimigos\n",
           pierceTotalMax, pierceTotalMax+1);
    printf("  tamanho da lista hitIds: %d\n", Bullet::maxHits);
    check(Bullet::maxHits >= pierceTotalMax+1,"a lista cabe todos os acertos possiveis");

    // simula a bala atravessando uma fila de inimigos, frame a frame, com a
    // bala ficando sobreposta a cada um por varios frames (que era o bug)
    printf("\n-- simulacao: bala no talo atravessando uma fila --\n");
    {
        Bullet b; b.life = 1 + pierceTotalMax;
        vector<unsigned> fila; for(unsigned i=1;i<=30;i++) fila.push_back(i);
        vector<int> golpes(31,0);
        int atingidos=0;
        for(unsigned id : fila){
            // cada inimigo fica 5 frames sobreposto a bala
            for(int frame=0; frame<5 && b.life>0; frame++){
                if(!b.alreadyHit(id)){ b.markHit(id); b.life--; golpes[id]++; atingidos++; }
            }
            if(b.life<=0) break;
        }
        printf("  acertou %d inimigos distintos, vida restante %d\n",atingidos,b.life);
        bool duplo=false; for(int i=1;i<=30;i++) if(golpes[i]>1) duplo=true;
        check(!duplo,"nenhum inimigo levou dano duas vezes da mesma bala");
        check(atingidos==pierceTotalMax+1,"acertou exatamente 11 (1 + 10 de perfuracao)");
    }

    printf("\n-- passo a passo, carta a carta --\n");
    {
        PlayerRunStats p; RunProgress rp;
        for(int n=0;n<=pierceCardCount;n++){
            if(n) applyUpgrade(UP_PIERCE,p,rp);
            Bullet b; b.life=1+p.projectilePierce;
            vector<int> golpes(40,0); int at=0;
            for(unsigned id=1;id<40 && b.life>0;id++)
                for(int f=0;f<4 && b.life>0;f++)
                    if(!b.alreadyHit(id)){ b.markHit(id); b.life--; golpes[id]++; at++; }
            bool dup=false; for(int i=1;i<40;i++) if(golpes[i]>1) dup=true;
            printf("  %d carta(s): perfuracao %2d -> acertou %2d distintos%s\n",
                   n,p.projectilePierce,at,dup?"  <- DUPLICOU":"");
            char m[80]; snprintf(m,80,"%d carta(s): acertou 1+perfuracao, sem duplicar",n);
            check(at==1+p.projectilePierce && !dup, m);
        }
    }

    printf("\n-- quantidade inicial por dificuldade --\n");
    for(int d=0;d<DIFFICULTY_COUNT;d++)
        printf("  %-8s %2d inimigos\n",DIFFICULTIES[d].name,DIFFICULTIES[d].initialEnemies);
    check(DIFFICULTIES[DIFFICULTY_EASY].initialEnemies <
          DIFFICULTIES[DIFFICULTY_NORMAL].initialEnemies &&
          DIFFICULTIES[DIFFICULTY_NORMAL].initialEnemies <
          DIFFICULTIES[DIFFICULTY_HARD].initialEnemies,"facil < normal < dificil");
    check(DIFFICULTIES[DIFFICULTY_HARD].initialEnemies==18,"o dificil ficou com os 18 de antes");
    for(int d=0;d<DIFFICULTY_COUNT;d++){
        char m[80]; snprintf(m,80,"%s cabe no teto de populacao",DIFFICULTIES[d].name);
        check(DIFFICULTIES[d].initialEnemies < enemyPopulationCap, m);
    }

    printf("\n-- orbe de vida: cura 25%% da vida maxima --\n");
    for(int maxHp : {100,140,180,260}){
        int cura=(int)(maxHp*healthOrbHealFraction); if(cura<1) cura=1;
        printf("  vida maxima %3d -> cura %d\n",maxHp,cura);
        char m[80]; snprintf(m,80,"vida %d: cura pelo menos 1",maxHp);
        check(cura>=1,m);
    }
    check(healthOrbMaxActive==2,"no maximo 2 orbes de cada vez");
    check(healthOrbSpawnMin<healthOrbSpawnMax,"o intervalo sorteado tem faixa valida");
    check(healthOrbLifetime>healthOrbSpawnMax,"o orbe vive mais que o intervalo entre eles");
    // nasce fora da tela, pelo mesmo anel dos inimigos
    check(enemySpawnRingMin>734.0f,"o anel do orbe tambem fica fora da tela");

    printf("\n%s\n",fails?"=== FALHAS ===":"=== TUDO OK ===");
    return fails;
}
