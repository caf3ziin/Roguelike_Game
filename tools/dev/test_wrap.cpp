// Testa a quebra de linha das cartas de dificuldade, do jeito que ela esta no
// main.cpp - e o unico pedaco novo que mexe com buffer de char na mao.
#include "runProgression.h"
#include <cstdio>
#include <cstring>
#include <vector>
#include <string>
using namespace std;

// stubs das funcoes de raylib usadas pela quebra
static int myMeasure(const char* t,int size){ return (int)strlen(t)*(size/2); }
#define MeasureText myMeasure
static void myCopy(char* dst,const char* src){ strcpy(dst,src); }
#define TextCopy myCopy
static int myLen(const char* t){ return (int)strlen(t); }
#define TextLength myLen

static vector<string> saidas;
static void myDraw(const char* t,int,int,int,int){ saidas.push_back(t); }
#define DrawText myDraw

static int wrap(const char* detail, float textLimit, int fontSize){
    saidas.clear();
    char line[96] = { 0 };
    int lineLength = 0;
    int lineY = 0;
    int voltas = 0;

    for (int c = 0; ; c++) {
        if(++voltas > 100000) return -1;          // trava de laco infinito
        const char letter = detail[c];
        const bool endOfText = (letter == '\0');

        if (!endOfText && letter != ' ' && lineLength < (int)sizeof(line) - 1) {
            line[lineLength++] = letter; line[lineLength] = '\0'; continue;
        }
        int wordLength = 0;
        if (!endOfText)
            while (detail[c + 1 + wordLength] != '\0' && detail[c + 1 + wordLength] != ' ')
                wordLength++;
        char candidate[96];
        TextCopy(candidate, line);
        if (!endOfText && wordLength > 0) {
            const int used = TextLength(candidate);
            if (used + 1 + wordLength < (int)sizeof(candidate)) {
                candidate[used] = ' ';
                for (int k = 0; k < wordLength; k++) candidate[used+1+k] = detail[c+1+k];
                candidate[used+1+wordLength] = '\0';
            }
        }
        const bool mustBreak = endOfText || MeasureText(candidate, fontSize) > (int)textLimit;
        if (mustBreak) {
            DrawText(line, 0, lineY, fontSize, 0);
            lineY += 20; lineLength = 0; line[0] = '\0';
            if (endOfText) break;
        } else if (lineLength > 0) {
            line[lineLength++] = ' '; line[lineLength] = '\0';
        }
    }
    return (int)saidas.size();
}

int fails=0;
static void check(bool ok,const char*m){ printf("  %-56s %s\n",m,ok?"ok":"FALHOU"); if(!ok) fails++; }

// o texto remontado tem de bater com o original (nada perdido, nada duplicado)
static bool preserva(const char* original){
    string junto;
    for(size_t i=0;i<saidas.size();i++){ if(i) junto+=" "; junto+=saidas[i]; }
    // tira espacos duplos e das pontas
    string a,b; bool esp=false;
    for(char ch:junto){ if(ch==' '){esp=true;} else { if(esp&&!a.empty())a+=' '; esp=false; a+=ch; } }
    esp=false;
    for(const char* p=original;*p;p++){ if(*p==' '){esp=true;} else { if(esp&&!b.empty())b+=' '; esp=false; b+=*p; } }
    if(a!=b) printf("    esperado [%s]\n    saiu     [%s]\n",b.c_str(),a.c_str());
    return a==b;
}

int main(){
    const float limite = 240.0f - 32.0f;   // largura real da carta
    printf("-- os tres textos de verdade, na largura real da carta --\n");
    for(int d=0;d<DIFFICULTY_COUNT;d++){
        int n=wrap(DIFFICULTIES[d].detail,limite,14);
        printf("  %s (%d linhas):\n",DIFFICULTIES[d].name,n);
        for(auto&l:saidas) printf("      |%s|\n",l.c_str());
        char m[80];
        snprintf(m,80,"%s: terminou e cabe na carta",DIFFICULTIES[d].name);
        check(n>0 && n<=6, m);
        snprintf(m,80,"%s: nenhuma palavra perdida",DIFFICULTIES[d].name);
        check(preserva(DIFFICULTIES[d].detail), m);
        bool coube=true;
        for(auto&l:saidas) if(MeasureText(l.c_str(),14) > (int)limite) coube=false;
        snprintf(m,80,"%s: nenhuma linha estourou a largura",DIFFICULTIES[d].name);
        check(coube,m);
    }

    printf("\n-- casos de borda --\n");
    struct C { const char* nome; const char* txt; };
    const C casos[] = {
        {"vazio",""},
        {"uma palavra","vida"},
        {"so espacos","   "},
        {"espaco no comeco"," abc def"},
        {"espaco no fim","abc def "},
        {"espacos duplos","abc  def   ghi"},
        {"palavra maior que a linha","supercalifragilisticoexpialidocio e mais"},
        {"palavra maior que o buffer de 96","aaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaa fim"},
        {"texto bem mais longo que a carta","inimigos com quarenta por cento mais de vida e bem mais rapidos no andar e tambem no ataque alem de comecarem a perseguir de muito mais longe que o normal"},
    };
    for(auto&c:casos){
        int n=wrap(c.txt,limite,14);
        printf("  %-32s -> %d linha(s)\n",c.nome,n);
        char m[80]; snprintf(m,80,"%s: terminou sem travar",c.nome);
        check(n>=0,m);
    }

    printf("\n-- larguras absurdas nao travam --\n");
    for(float w : {1.0f, 5.0f, 12.0f, 10000.0f}){
        int n=wrap(DIFFICULTIES[DIFFICULTY_HARD].detail,w,14);
        printf("  limite %-8.0f -> %d linha(s)\n",w,n);
        char m[64]; snprintf(m,64,"limite %.0f: terminou",w);
        check(n>=0,m);
    }
    printf("\n%s\n",fails?"=== FALHAS ===":"=== TUDO OK ===");
    return fails;
}
