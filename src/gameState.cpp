// Implementacao de gameState.h - ver a documentacao dele.

#include "gameState.h"

using namespace std;

mt19937 gen{};

GameStructure GAME;

Players player;

// Com worldTimeScale = 1 e identico ao GetFrameTime(). O que deve ignorar a
// camera lenta (a animacao de morte do player, os timers do game over) continua
// usando GetFrameTime() direto.
float getWorldDeltaTime() { return GetFrameTime() * GAME.worldTimeScale; }

// Cria uma faisca no ponto de impacto, virada para a direcao do tiro.
// Fica solta de proposito: qualquer coisa que acerte algo mais tarde (bala
