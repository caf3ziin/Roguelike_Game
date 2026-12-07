#include "runProgression.h"
#include <cstdio>
#include <cstring>
using namespace std;
int fails=0;
static void check(bool ok,const char*m){ printf("  %-58s %s\n",m,ok?"ok":"FALHOU"); if(!ok) fails++; }
// aproximacao da MeasureText da fonte padrao da raylib
static int largura(const char* t,int sz){ return (int)strlen(t)*(sz/2+1); }
const float CARDW=300.0f;

int main(){
    printf("-- a linha de cada carta, carta a carta --\n");
    for(int id=0;id<UPGRADE_COUNT;id++){
        PlayerRunStats s; RunProgress r;
        int teto = UPGRADES[id].maxTimes>0?UPGRADES[id].maxTimes:4;
        printf("\n  %s  (\"%s\")\n",UPGRADES[id].name,UPGRADES[id].description);
        char buf[64];
        bool v0=upgradeStatusLine(id,s,r,buf,sizeof buf);
        printf("    0x: %s\n", v0? buf : "(sem linha)");
        if(id==UP_MAX_HEALTH) check(v0,"VITALIDADE aparece ja na primeira vez");
        else { char m[70]; snprintf(m,70,"%s so aparece depois de pega",UPGRADES[id].name); check(!v0,m); }
        for(int n=1;n<=teto;n++){
            applyUpgrade(id,s,r);
            bool v=upgradeStatusLine(id,s,r,buf,sizeof buf);
            printf("    %dx: %s", n, v?buf:"(sem linha)");
            int w=largura(buf,16);
            printf("   [%d chars, ~%dpx]%s\n",(int)strlen(buf),w, w>(int)CARDW-24?"  <- cai para 14":"");
            char m[80]; snprintf(m,80,"%s %dx: escreveu alguma coisa",UPGRADES[id].name,n);
            check(v,m);
            snprintf(m,80,"%s %dx: cabe na carta (ate em 14)",UPGRADES[id].name,n);
            check(largura(buf,14) <= (int)CARDW-24, m);
        }
    }

    printf("\n-- o caso que olha pra frente: INVESTIDA --\n");
    {
        PlayerRunStats s; RunProgress r; char buf[64];
        printf("    dano do dash: 0");
        for(int n=1;n<=UPGRADES[UP_DASH_DAMAGE].maxTimes;n++){
            applyUpgrade(UP_DASH_DAMAGE,s,r);
            upgradeStatusLine(UP_DASH_DAMAGE,s,r,buf,sizeof buf);
            printf(" -> %d  (\"%s\")\n    dano do dash: %d",s.dashDamage,buf,s.dashDamage);
        }
        printf("\n");
        // com 25 de dano, mais uma carta dobra: +100%
        PlayerRunStats a; RunProgress ra; applyUpgrade(UP_DASH_DAMAGE,a,ra);
        upgradeStatusLine(UP_DASH_DAMAGE,a,ra,buf,sizeof buf);
        check(strstr(buf,"100%")!=nullptr,"com 25 de dano, a proxima carta e +100%");
        PlayerRunStats b; RunProgress rb;
        applyUpgrade(UP_DASH_DAMAGE,b,rb); applyUpgrade(UP_DASH_DAMAGE,b,rb);
        upgradeStatusLine(UP_DASH_DAMAGE,b,rb,buf,sizeof buf);
        check(strstr(buf,"50%")!=nullptr,"com 50 de dano, a proxima e +50%");
    }

    printf("\n-- GATILHO LEVE: os cortes se compoem, nao somam --\n");
    {
        PlayerRunStats s; RunProgress r; char buf[64];
        for(int n=1;n<=3;n++){ applyUpgrade(UP_FIRE_RATE,s,r);
            upgradeStatusLine(UP_FIRE_RATE,s,r,buf,sizeof buf);
            printf("    %dx -> %s (delay %.3f)\n",n,buf,s.attackDelay); }
        PlayerRunStats t; RunProgress rt;
        applyUpgrade(UP_FIRE_RATE,t,rt); applyUpgrade(UP_FIRE_RATE,t,rt);
        upgradeStatusLine(UP_FIRE_RATE,t,rt,buf,sizeof buf);
        check(strstr(buf,"28%")!=nullptr,"2 cartas = 28%, e nao 30%");
        // o SMG nao pode entrar na conta da carta de cadencia
        PlayerRunStats u; RunProgress ru;
        applyUpgrade(UP_FIRE_RATE,u,ru); applyUpgrade(UP_SMG,u,ru);
        char antes[64]; upgradeStatusLine(UP_FIRE_RATE,u,ru,antes,sizeof antes);
        printf("    1x + SMG -> %s (delay %.3f)\n",antes,u.attackDelay);
        check(strstr(antes,"15%")!=nullptr,"o corte do SMG nao e creditado ao GATILHO LEVE");
    }

    printf("\n-- loja + cartas somam na mesma linha --\n");
    {
        PlayerRunStats s; RunProgress r; char buf[64];
        s.attackPower += 6;   // como se a loja tivesse dado +6
        applyUpgrade(UP_DAMAGE,s,r); applyUpgrade(UP_DAMAGE,s,r);
        upgradeStatusLine(UP_DAMAGE,s,r,buf,sizeof buf);
        printf("    loja +6 e 2 cartas -> %s (attackPower %d)\n",buf,s.attackPower);
        check(strstr(buf,"+14")!=nullptr,"mostra o adicional TOTAL (loja 6 + cartas 8)");
    }

    printf("\n-- buffers e indices invalidos --\n");
    {
        PlayerRunStats s; RunProgress r; char buf[64];
        check(!upgradeStatusLine(-1,s,r,buf,sizeof buf),"id negativo nao escreve");
        check(!upgradeStatusLine(UPGRADE_COUNT,s,r,buf,sizeof buf),"id acima do fim nao escreve");
        check(!upgradeStatusLine(0,s,r,nullptr,10),"buffer nulo nao estoura");
        check(!upgradeStatusLine(0,s,r,buf,0),"tamanho zero nao estoura");
        char tiny[6];
        RunProgress r2; PlayerRunStats s2; applyUpgrade(UP_DAMAGE,s2,r2);
        upgradeStatusLine(UP_DAMAGE,s2,r2,tiny,sizeof tiny);
        printf("    buffer de 6: \"%s\"\n",tiny);
        check(tiny[5]=='\0',"buffer pequeno fica terminado");
    }
    printf("\n%s\n",fails?"=== FALHAS ===":"=== TUDO OK ===");
    return fails;
}
