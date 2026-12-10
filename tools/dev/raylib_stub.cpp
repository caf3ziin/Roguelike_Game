// Dubles das funcoes de raylib que os .cpp do jogo chamam, para os testes
// linkarem sem abrir janela nem ler arquivo de imagem.
//
// Regra: funcao de DESENHO e no-op (teste nenhum olha pixel), e funcao de
// CONSULTA devolve valor fixo e deterministico, para a impressao digital dar o
// mesmo resultado em toda execucao. O aleatorio e um gerador proprio,
// deterministico, porque a impressao digital compara numero a numero.
#include "raylib.h"
#include "raymath.h"

#include <cstring>
#include <cstdio>
#include <cstdarg>

// ---------------- ALEATORIO DETERMINISTICO ----------------
// xorshift simples. Nao e o do raylib, e nao precisa ser: o que a impressao
// digital exige e que a MESMA sequencia saia antes e depois da refatoracao.
static unsigned int stubRandomState = 1u;

void SetRandomSeed(unsigned int seed) {
    stubRandomState = seed ? seed : 1u;
}

int GetRandomValue(int min, int max) {
    stubRandomState ^= stubRandomState << 13;
    stubRandomState ^= stubRandomState >> 17;
    stubRandomState ^= stubRandomState << 5;

    if (max < min) {
        const int swap = min;
        min = max;
        max = swap;
    }

    const unsigned int span = (unsigned int)(max - min + 1);
    return min + (int)(stubRandomState % span);
}

// ---------------- TEMPO ----------------
// Fixo em 60 fps: um frame de duracao variavel tornaria a impressao digital
// diferente a cada execucao.
float GetFrameTime(void) { return 1.0f / 60.0f; }
double GetTime(void)     { return 0.0; }

// ---------------- TEXTO ----------------
// Copia fiel do rtext.c, inclusive os QUATRO buffers rotativos: e justamente
// esse numero que causou o bug do quadro de status, e o teste
// test_textformat.cpp depende de o duble se comportar igual ao de verdade.
#define STUB_TEXTFORMAT_BUFFERS 4
#define STUB_TEXT_BUFFER_LENGTH 1024

const char* TextFormat(const char* text, ...) {
    static char buffers[STUB_TEXTFORMAT_BUFFERS][STUB_TEXT_BUFFER_LENGTH] = { { 0 } };
    static int index = 0;

    char* current = buffers[index];
    memset(current, 0, STUB_TEXT_BUFFER_LENGTH);

    if (text != NULL) {
        va_list args;
        va_start(args, text);
        vsnprintf(current, STUB_TEXT_BUFFER_LENGTH, text, args);
        va_end(args);

        index += 1;
        if (index >= STUB_TEXTFORMAT_BUFFERS) index = 0;
    }

    return current;
}

// Largura aproximada da fonte padrao do raylib. Fixa, e nao medida: os testes
// de layout conferem se a conta cabe, nao a tipografia.
int MeasureText(const char* text, int fontSize) {
    if (text == NULL) return 0;
    return (int)(strlen(text) * (size_t)fontSize / 2);
}

// Fade e CONSULTA, nao desenho: ela devolve uma cor, e o valor devolvido pode
// acabar comparado. Entao e a conta de verdade do raylib, nao um valor fixo.
Color Fade(Color color, float alpha) {
    if (alpha < 0.0f) alpha = 0.0f;
    if (alpha > 1.0f) alpha = 1.0f;

    return (Color){ color.r, color.g, color.b, (unsigned char)(255.0f * alpha) };
}

// O cursor fica parado na origem. Teste nenhum move o mouse, e um valor fixo e
// o que mantem a impressao digital igual em toda execucao.
Vector2 GetMousePosition(void) {
    return (Vector2){ 0.0f, 0.0f };
}

// Entrada: ninguem aperta nada. Sao CONSULTAS, entao devolvem valor fixo em
// vez de no-op - e o que mantem a impressao digital igual em toda execucao.
// Um teste que precise simular clique vai ter que trocar isto por um stub que
// GRAVE o que foi perguntado, nao um que responda sempre a mesma coisa.
bool IsKeyPressed(int key)             { (void)key; return false; }
bool IsKeyDown(int key)                { (void)key; return false; }
bool IsMouseButtonPressed(int button)  { (void)button; return false; }
bool IsMouseButtonDown(int button)     { (void)button; return false; }
bool IsMouseButtonReleased(int button) { (void)button; return false; }
float GetMouseWheelMove(void)          { return 0.0f; }

// Janela e monitor: o teste roda sem janela nenhuma. Devolvem numeros fixos
// para a conta do letterbox dar sempre o mesmo resultado.
bool CheckCollisionPointCircle(Vector2 p, Vector2 c, float r) { (void)p;(void)c;(void)r; return false; }

bool IsWindowFullscreen(void)      { return false; }
void ToggleFullscreen(void)        { }
void SetWindowSize(int w, int h)   { (void)w;(void)h; }
int  GetCurrentMonitor(void)       { return 0; }
int  GetMonitorWidth(int monitor)  { (void)monitor; return 1920; }
int  GetMonitorHeight(int monitor) { (void)monitor; return 1080; }

// A janela devolve exatamente os 1280x720 da resolucao virtual. Com isso o
// fitViewportToWindow() da scale 1.0 e offset zero, ou seja, o caso sem
// letterbox - que e o unico determinavel sem janela de verdade, e o que torna
// qualquer teste da conta legivel: qualquer numero diferente de 1 e 0 vem da
// conta, e nao do tamanho da tela.
int  GetScreenWidth(void)          { return 1280; }
int  GetScreenHeight(void)         { return 720; }

// Setters do mouse: no-op. Quem consulta e o GetMousePosition, que devolve a
// origem fixa de qualquer jeito.
void SetMouseOffset(int x, int y)       { (void)x;(void)y; }
void SetMouseScale(float sx, float sy)  { (void)sx;(void)sy; }

// Audio: o dispositivo nunca e aberto. Tudo no-op; nada aqui devolve valor
// que alguem compare.
void  InitAudioDevice(void)                        { }
void  CloseAudioDevice(void)                       { }
Music LoadMusicStream(const char* f)               { (void)f; Music m = {}; return m; }
void  UnloadMusicStream(Music m)                   { (void)m; }
void  PlayMusicStream(Music m)                     { (void)m; }
void  StopMusicStream(Music m)                     { (void)m; }
void  UpdateMusicStream(Music m)                   { (void)m; }
void  SetMusicVolume(Music m, float v)             { (void)m;(void)v; }

// Estas duas sao texto puro, sem nada de janela: valem a implementacao de
// verdade. Um stub que devolvesse valor fixo faria o teste medir o stub.
unsigned int TextLength(const char* text) {
    if (text == NULL) return 0u;
    return (unsigned int)strlen(text);
}

int TextCopy(char* dst, const char* src) {
    if (dst == NULL || src == NULL) return 0;

    const int tamanho = (int)strlen(src);
    memcpy(dst, src, (size_t)tamanho + 1);

    return tamanho;
}

// ---------------- ARQUIVO ----------------
// Devolve vazio: cada teste que precisa de conteudo de save monta o texto dele
// e chama readKeyedInt direto.
char* LoadFileText(const char* fileName)  { (void)fileName; return NULL; }
void  UnloadFileText(char* text)          { (void)text; }
bool  SaveFileText(const char* f, const char* t){ (void)f; (void)t; return true; }
bool  FileExists(const char* fileName)    { (void)fileName; return false; }

// ---------------- IMAGEM E TEXTURA ----------------
// Textura falsa com id 0 e tamanho conhecido: o codigo do jogo divide a largura
// da folha pelo numero de quadros, entao o tamanho precisa ser divisivel por
// bastante coisa para nao dar divisao por zero nem resto estranho.
Image LoadImage(const char* fileName) {
    (void)fileName;
    Image img = { 0 };
    img.width = 1024;
    img.height = 1024;
    img.mipmaps = 1;
    return img;
}

void ImageColorReplace(Image* image, Color color, Color replace) {
    (void)image; (void)color; (void)replace;
}

void UnloadImage(Image image) { (void)image; }

Texture2D LoadTextureFromImage(Image image) {
    Texture2D tex = { 0 };
    tex.id = 1;
    tex.width = image.width;
    tex.height = image.height;
    tex.mipmaps = 1;
    return tex;
}

Texture2D LoadTexture(const char* fileName) {
    (void)fileName;
    Texture2D tex = { 0 };
    tex.id = 1;
    tex.width = 1024;
    tex.height = 1024;
    tex.mipmaps = 1;
    return tex;
}

void UnloadTexture(Texture2D texture) { (void)texture; }

// ---------------- COLISAO (consulta de verdade) ----------------
// Estas duas sao conta pura, entao o duble implementa de verdade: a impressao
// digital da colisao depende delas.
bool CheckCollisionRecs(Rectangle a, Rectangle b) {
    return (a.x < b.x + b.width && b.x < a.x + a.width &&
            a.y < b.y + b.height && b.y < a.y + a.height);
}

bool CheckCollisionPointRec(Vector2 point, Rectangle rec) {
    return (point.x >= rec.x && point.x < rec.x + rec.width &&
            point.y >= rec.y && point.y < rec.y + rec.height);
}

bool CheckCollisionCircleRec(Vector2 center, float radius, Rectangle rec) {
    const float nearestX = (center.x < rec.x) ? rec.x
        : (center.x > rec.x + rec.width ? rec.x + rec.width : center.x);
    const float nearestY = (center.y < rec.y) ? rec.y
        : (center.y > rec.y + rec.height ? rec.y + rec.height : center.y);

    const float dx = center.x - nearestX;
    const float dy = center.y - nearestY;

    return (dx * dx + dy * dy) <= (radius * radius);
}

// ---------------- DESENHO (no-op) ----------------
void DrawText(const char* t, int x, int y, int s, Color c) { (void)t;(void)x;(void)y;(void)s;(void)c; }
void DrawTexturePro(Texture2D t, Rectangle s, Rectangle d, Vector2 o, float r, Color c) { (void)t;(void)s;(void)d;(void)o;(void)r;(void)c; }
void DrawRectangleRec(Rectangle r, Color c) { (void)r;(void)c; }
void DrawRectangle(int x, int y, int w, int h, Color c) { (void)x;(void)y;(void)w;(void)h;(void)c; }
void DrawLineV(Vector2 a, Vector2 b, Color c) { (void)a;(void)b;(void)c; }
void DrawCircle(int x, int y, float r, Color c) { (void)x;(void)y;(void)r;(void)c; }
void DrawRectangleLines(int x, int y, int w, int h, Color c) { (void)x;(void)y;(void)w;(void)h;(void)c; }
void DrawRectangleLinesEx(Rectangle r, float t, Color c) { (void)r;(void)t;(void)c; }
void DrawCircleV(Vector2 center, float radius, Color c) { (void)center;(void)radius;(void)c; }
void DrawCircleLines(int x, int y, float radius, Color c) { (void)x;(void)y;(void)radius;(void)c; }
void DrawLineEx(Vector2 a, Vector2 b, float thick, Color c) { (void)a;(void)b;(void)thick;(void)c; }
void DrawPoly(Vector2 center, int sides, float radius, float rot, Color c) { (void)center;(void)sides;(void)radius;(void)rot;(void)c; }

// Ajustes de textura: no-op, nao ha GPU aqui.
void SetTextureFilter(Texture2D texture, int filter) { (void)texture; (void)filter; }
void SetTextureWrap(Texture2D texture, int wrap)     { (void)texture; (void)wrap; }