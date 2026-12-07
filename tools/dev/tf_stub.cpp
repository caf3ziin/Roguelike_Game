// Stub do TextFormat da raylib (buffer rotativo), so para os testes.
#include <cstdarg>
#include <cstdio>
extern "C" const char* TextFormat(const char* text, ...){
    static char pool[8][256]; static int slot=0;
    slot=(slot+1)%8;
    va_list a; va_start(a,text); vsnprintf(pool[slot],256,text,a); va_end(a);
    return pool[slot];
}
