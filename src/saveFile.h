// ---------------------------------------------------------------------------
// SETTINGS E SAVE EM DISCO
// ---------------------------------------------------------------------------
// Dois txt de "chave=valor" ao lado do executavel: settings.txt (volume, tela
// cheia) e save.txt (ouro e niveis da arvore).
//
// readKeyedInt() le a chave de QUALQUER linha, e nao so da primeira - um sscanf
// cru so olha o comeco do arquivo, que foi o motivo de varias chaves nao darem
// para ler de uma vez.
//
// Chave nova no save: acrescente em loadSaveState E em saveGame. Esquecer um
// dos dois nao da erro de compilacao, so perde o valor no proximo carregamento.

#ifndef SAVE_FILE_H
#define SAVE_FILE_H

#include "gameTypes.h"


// ---- o que este modulo oferece ----
extern const char* settingsFilePath;
extern const char* saveFilePath;
int readKeyedInt(const char* fileText, const char* key, int defaultValue);
void loadSettings(int& volume, bool& fullscreen, XpOrbMode& xpOrbMode);
void saveSettings(int volume, bool fullscreen, XpOrbMode xpOrbMode);
int readSavedInt(const char* fileText, const char* key, int defaultValue);
void loadSaveState();
void saveGame();

#endif   // SAVE_FILE_H
