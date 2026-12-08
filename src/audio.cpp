// Implementacao de audio.h - ver a documentacao dele.

#include "audio.h"
#include "gameState.h"

#include "raylib.h"

using namespace std;

// As duas streams. static de proposito: ninguem fora deste arquivo as alcanca,
// e e isso que garante que toda troca de musica passe pelas funcoes abaixo.
static Music menuMusic;
static Music gameMusic;

void audioInit() {
    InitAudioDevice();

    menuMusic = LoadMusicStream("resources/audio/menuMusic.ogg");
    gameMusic = LoadMusicStream("resources/audio/gameMusic.ogg");

    menuMusic.looping = true;
    gameMusic.looping = true;
}

void audioShutdown() {
    UnloadMusicStream(menuMusic);
    UnloadMusicStream(gameMusic);
    CloseAudioDevice();
}

void audioSetMusicVolume(int percent) {
    const float volume = percent / 100.0f;

    SetMusicVolume(menuMusic, volume);
    SetMusicVolume(gameMusic, volume);
}

void audioPlayMenuMusic() {
    StopMusicStream(gameMusic);
    PlayMusicStream(menuMusic);
}

void audioPlayGameMusic() {
    StopMusicStream(menuMusic);
    PlayMusicStream(gameMusic);
}

void audioUpdate(GameState settingsReturnState) {
    // Nas configuracoes, quem manda e a tela de tras: aberta pelo menu, quem
    // precisa continuar sendo alimentada e a musica do menu.
    bool onMenuMusic = GAME.gameState == MENU || GAME.gameState == STATUS_TREE ||
        GAME.gameState == INSTRUCTIONS || GAME.gameState == DIFFICULTY ||
        (GAME.gameState == SETTINGS && settingsReturnState == MENU);

    if (onMenuMusic)
        UpdateMusicStream(menuMusic);
    else
        UpdateMusicStream(gameMusic);
}
