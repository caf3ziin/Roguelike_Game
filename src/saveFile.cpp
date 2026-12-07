// Implementacao de saveFile.h - ver a documentacao dele.

#include "saveFile.h"
#include "gameState.h"
#include "skillTreeDescriptions.h"

#include <cstring>   // strstr e strlen, usados na leitura de "chave=valor"

using namespace std;


// ---------------- CONFIGURACOES SALVAS EM DISCO ----------------
// Um txt simples ao lado do executavel. O ChangeDirectory no inicio da main
// garante que esse caminho relativo caia na pasta certa.
const char* settingsFilePath = "settings.txt";
const char* saveFilePath = "save.txt";

// Le "chave=valor" de QUALQUER linha do texto, e nao so da primeira.
// O sscanf cru so olha o comeco do arquivo, e era por isso que varias linhas
// nao davam para ler de uma vez. Serve tanto para o settings.txt quanto para
// o save.txt. Chave ausente devolve defaultValue, entao um arquivo gravado por
// uma versao com menos campos continua carregando o que tem.
int readKeyedInt(const char* fileText, const char* key, int defaultValue) {
    const char* found = strstr(fileText, key);

    while (found != nullptr) {
        // A chave tem que comecar a linha e vir seguida de '='. Sem isso, uma
        // chave nova que termine com o nome de outra leria o numero errado.
        const bool atLineStart = found == fileText || *(found - 1) == '\n';
        const char* afterKey = found + strlen(key);

        if (atLineStart && *afterKey == '=') {
            int value = defaultValue;

            if (sscanf(afterKey + 1, "%d", &value) != 1)
                return defaultValue;   // chave certa, numero quebrado

            return value;
        }

        found = strstr(found + 1, key);
    }

    return defaultValue;
}

// Carrega volume e tela cheia de uma vez. Passa pelo readKeyedInt porque agora
// o settings.txt tem mais de uma linha, e o sscanf cru so lia a primeira.
void loadSettings(int& volume, bool& fullscreen, XpOrbMode& xpOrbMode) {
    if (!FileExists(settingsFilePath))
        return;   // primeira vez abrindo: ficam os valores de fabrica

    char* fileText = LoadFileText(settingsFilePath);
    if (fileText == nullptr)
        return;

    volume = readKeyedInt(fileText, "musicVolume", volume);
    fullscreen = readKeyedInt(fileText, "fullscreen", fullscreen ? 1 : 0) != 0;

    const int savedOrbMode = readKeyedInt(fileText, "xpOrbMode", (int)xpOrbMode);
    const int savedDifficulty =
        readKeyedInt(fileText, "difficulty", (int)GAME.difficulty);

    UnloadFileText(fileText);

    // o arquivo pode ter sido editado na mao: nao confie no numero
    volume = (int)Clamp((float)volume, 0.0f, 100.0f);
    xpOrbMode = (savedOrbMode == (int)XP_ORBS_SINGLE) ? XP_ORBS_SINGLE : XP_ORBS_MANY;

    // Fora da faixa (arquivo de outra versao, ou editado na mao) cai no
    // normal, e nao num indice que leria fora da tabela.
    GAME.difficulty = (savedDifficulty >= 0 && savedDifficulty < DIFFICULTY_COUNT)
        ? (Difficulty)savedDifficulty
        : DIFFICULTY_NORMAL;
}

void saveSettings(int volume, bool fullscreen, XpOrbMode xpOrbMode) {
    // SaveFileText pede char* (nao const), dai o cast
    SaveFileText(settingsFilePath, (char*)TextFormat(
        "musicVolume=%d\n"
        "fullscreen=%d\n"
        "xpOrbMode=%d\n"
        "difficulty=%d\n",
        volume, fullscreen ? 1 : 0, (int)xpOrbMode, (int)GAME.difficulty));
}

// ---------------- PROGRESSO SALVO EM DISCO ----------------
// O save guarda o que sobrevive a morte do player: o ouro e os nos comprados
// na arvore. O que e da partida (vida, inimigos, machado) nao entra aqui.

// O save.txt usa o mesmo leitor do settings.txt.
int readSavedInt(const char* fileText, const char* key, int defaultValue) {
    return readKeyedInt(fileText, key, defaultValue);
}

// Carrega o progresso. Cada campo cai no valor que o struct ja tinha quando
// nao esta no arquivo, entao nao existe save "pela metade" que zere o resto.
void loadSaveState() {
    if (!FileExists(saveFilePath))
        return;   // primeira vez abrindo o jogo: ficam os valores de fabrica

    char* fileText = LoadFileText(saveFilePath);
    if (fileText == nullptr)
        return;

    GAME.gold = readSavedInt(fileText, "goldAcquired", GAME.gold);

    player.attackLevel     = readSavedInt(fileText, "attackLevel",     player.attackLevel);
    player.defenseLevel    = readSavedInt(fileText, "defenseLevel",    player.defenseLevel);
    player.movementLevel   = readSavedInt(fileText, "movementLevel",   player.movementLevel);
    player.goldLevel       = readSavedInt(fileText, "goldLevel",       player.goldLevel);
    player.goldDropLevel   = readSavedInt(fileText, "goldDropLevel",   player.goldDropLevel);
    player.goldAmountLevel = readSavedInt(fileText, "goldAmountLevel", player.goldAmountLevel);
    player.vitalityLevel   = readSavedInt(fileText, "vitalityLevel",   player.vitalityLevel);
    player.arcaneLevel     = readSavedInt(fileText, "arcaneLevel",     player.arcaneLevel);
    player.experienceLevel = readSavedInt(fileText, "experienceLevel", player.experienceLevel);
    player.choiceLevel     = readSavedInt(fileText, "choiceLevel",     player.choiceLevel);
    player.reviveLevel     = readSavedInt(fileText, "reviveLevel",     player.reviveLevel);

    UnloadFileText(fileText);

    // O arquivo pode ter sido editado na mao: nao confie nos numeros. Cada
    // ramo tem o SEU teto agora - um nivel acima dele deixaria o ramo comprado
    // e sem no para clicar, ou pior, leria custo fora da tabela.
    auto clampLevel = [](int level, SkillBranch branch) {
        const int top = getSkillNodeCount(branch);
        return level < 0 ? 0 : (level > top ? top : level);
    };

    if (GAME.gold < 0)
        GAME.gold = 0;

    player.attackLevel     = clampLevel(player.attackLevel,     SKILL_ATTACK);
    player.defenseLevel    = clampLevel(player.defenseLevel,    SKILL_DEFENSE);
    player.movementLevel   = clampLevel(player.movementLevel,   SKILL_MOVEMENT);
    player.goldLevel       = clampLevel(player.goldLevel,       SKILL_GOLD);
    player.vitalityLevel   = clampLevel(player.vitalityLevel,   SKILL_VITALITY);
    player.arcaneLevel     = clampLevel(player.arcaneLevel,     SKILL_ARCANE);
    player.experienceLevel = clampLevel(player.experienceLevel, SKILL_EXPERIENCE);
    player.choiceLevel     = clampLevel(player.choiceLevel,     SKILL_CHOICE);
    player.reviveLevel     = clampLevel(player.reviveLevel,     SKILL_REVIVE);

    // Os dois contadores do ouro sao derivados do nivel do ramo, entao nao
    // precisam de teto proprio: so nao podem ser negativos.
    if (player.goldDropLevel < 0) player.goldDropLevel = 0;
    if (player.goldAmountLevel < 0) player.goldAmountLevel = 0;
}

// Grava os niveis, e nao o attackPower/defense/speed que sai deles: assim
// mexer no balanceamento reajusta os saves antigos sozinho.
void saveGame() {
    // SaveFileText pede char* (nao const), dai o cast
    SaveFileText(saveFilePath, (char*)TextFormat(
        "goldAcquired=%d\n"
        "attackLevel=%d\n"
        "defenseLevel=%d\n"
        "movementLevel=%d\n"
        "goldLevel=%d\n"
        "goldDropLevel=%d\n"
        "goldAmountLevel=%d\n"
        "vitalityLevel=%d\n"
        "arcaneLevel=%d\n"
        "experienceLevel=%d\n"
        "choiceLevel=%d\n"
        "reviveLevel=%d\n",
        GAME.gold,
        player.attackLevel,
        player.defenseLevel,
        player.movementLevel,
        player.goldLevel,
        player.goldDropLevel,
        player.goldAmountLevel,
        player.vitalityLevel,
        player.arcaneLevel,
        player.experienceLevel,
        player.choiceLevel,
        player.reviveLevel));
}

