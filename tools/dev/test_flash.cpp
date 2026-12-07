#include <cstdio>
#include <cmath>
#include <algorithm>
int fails=0;
static void check(bool ok,const char*m){ printf("  %-56s %s\n",m,ok?"ok":"FALHOU"); if(!ok) fails++; }
struct C{ unsigned char r,g,b,a; };
static float clampf(float v,float a,float b){ return v<a?a:(v>b?b:v); }
// o mesmo calculo do drawEnemySprite
static C tintDe(float timer,float total){
    C t{255,255,255,255};
    if(timer>0.0f){
        float flash=clampf(timer/total,0.0f,1.0f);
        t.g=(unsigned char)(255.0f*(1.0f-flash));
        t.b=(unsigned char)(255.0f*(1.0f-flash));
    }
    return t;
}
int main(){
    const float T=0.18f;
    printf("-- a cor ao longo do pisca (0,18s) --\n");
    printf("  %-10s %-18s %s\n","tempo","cor (r,g,b)","");
    for(int i=0;i<=6;i++){
        float dt=T*i/6.0f, timer=T-dt;
        C c=tintDe(timer,T);
        printf("  %-10.3f (%3d,%3d,%3d)%s\n",dt,c.r,c.g,c.b,
            i==0?"      <- instante do tiro (vermelho puro)":(i==6?"      <- normal de novo":""));
    }
    C ini=tintDe(T,T), fim=tintDe(0.0f,T);
    check(ini.r==255&&ini.g==0&&ini.b==0,"comeca em vermelho puro");
    check(fim.r==255&&fim.g==255&&fim.b==255,"termina em branco (sprite normal)");
    check(tintDe(-0.5f,T).g==255,"timer zerado/negativo nao tinge nada");
    // monotonia: so clareia, nunca escurece de volta
    bool mono=true; int prev=-1;
    for(int i=0;i<=200;i++){ C c=tintDe(T*(1.0f-i/200.0f),T); if(c.g<prev) mono=false; prev=c.g; }
    check(mono,"o fade so clareia, sem piscar de volta");
    // o vermelho nunca sai
    bool vermelho=true;
    for(int i=0;i<=200;i++) if(tintDe(T*i/200.0f,T).r!=255) vermelho=false;
    check(vermelho,"o canal vermelho fica em 255 o tempo todo");
    // timer maior que o total (se alguem aumentar a constante) nao estoura
    C maior=tintDe(5.0f,T);
    check(maior.g==0&&maior.b==0,"timer acima do total continua valido (Clamp)");
    printf("\n%s\n",fails?"=== FALHAS ===":"=== TUDO OK ===");
    return fails;
}
