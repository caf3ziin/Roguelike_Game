// ---------------------------------------------------------------------------
// AUDIO
// ---------------------------------------------------------------------------
// As duas musicas do jogo e o dispositivo de audio. Antes isto eram dois
// `Music` soltos no main(), tocados e parados em cinco lugares diferentes.
//
// O modulo nasceu agora, antes dos efeitos sonoros chegarem, e de proposito:
// com dois `Music` dentro ele custa pouco, e com vinte sons depois custaria o
// dobro - cada som novo teria virado mais uma variavel local do main() para
// mover depois.
//
// AS STREAMS NAO SAO EXPOSTAS. Quem quiser trocar de musica chama
// audioPlayMenuMusic() ou audioPlayGameMusic(), e cada uma ja para a outra. No
// main() isso eram cinco pares de StopMusicStream + PlayMusicStream escritos a
// mao, e um par e exatamente o tipo de coisa que se esquece pela metade: parar
// sem tocar deixa o jogo mudo, tocar sem parar deixa as duas musicas juntas.
//
// O VOLUME NAO MORA AQUI. Ele e uma configuracao, vive junto das outras
// (`fullscreenEnabled`, `xpOrbMode`) no main() e vai e volta do disco pelo
// saveFile. Este modulo so recebe o numero e aplica.

#ifndef AUDIO_H
#define AUDIO_H

#include "gameTypes.h"

// Liga o dispositivo e carrega as duas musicas, as duas em loop. Chamar uma
// vez, depois do InitWindow.
void audioInit();

// Descarrega as musicas e desliga o dispositivo. Ultima coisa antes de fechar.
void audioShutdown();

// Aplica o volume nas duas musicas. Recebe em PORCENTAGEM (0 a 100), que e
// como a configuracao guarda e como o slider mostra - a conversao para o 0..1
// do raylib e feita aqui dentro, num lugar so.
void audioSetMusicVolume(int percent);

// Troca a musica que esta tocando. Cada uma para a outra antes de comecar.
void audioPlayMenuMusic();
void audioPlayGameMusic();

// Um frame de audio: alimenta a stream que deve estar tocando agora. Precisa
// ser chamada todo frame, ou a musica engasga.
//
// settingsReturnState - de que tela as CONFIGURACOES foram abertas. E o unico
//                       dado que este modulo nao tem como saber sozinho, e sem
//                       ele a tela de configuracoes alimentaria sempre a mesma
//                       musica: aberta pelo menu quem toca e a do menu, aberta
//                       pela pausa quem toca e a do jogo.
void audioUpdate(GameState settingsReturnState);

#endif   // AUDIO_H
