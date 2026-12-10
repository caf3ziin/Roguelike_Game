// ---------------------------------------------------------------------------
// A ARVORE DE HABILIDADES
// ---------------------------------------------------------------------------
// A tabela dos ramos, a geometria dos nos e o desenho da tela.
//
// A ARQUITETURA.md listava esta tabela como pendencia dificil, "porque guarda
// ponteiros para campos do player". O bloqueio era real, mas era de DESTINO e
// nao da tabela: o alvo cogitado era o runProgression.h, que e header de
// balanceamento e nao pode conhecer o player. Num modulo proprio, que inclui
// gameState.h e sprites.h, nao ha problema nenhum - `player` e `uiTextures`
// sao globais, entao &player.attackLevel e endereco constante e a tabela vive
// em escopo de arquivo sem nenhuma indirecao nova.
//
// O que NAO esta aqui: o clique. Comprar um no mexe no ouro e nos niveis do
// player, e isso e o main() que faz. Aqui ficam os dados, as contas de
// posicao e o desenho.

#ifndef SKILL_TREE_H
#define SKILL_TREE_H

#include "gameTypes.h"
#include "skillTreeDescriptions.h"   // o enum SkillBranch

struct SkillBranchInfo {
    SkillBranch id;
    int* level;            // aponta para o campo do player; nullptr = nao compravel
    const int* costs;
    int costCount;         // quantos custos a tabela acima tem de verdade
    float angleDegrees;    // direcao em que o ramo cresce, a partir do centro
    float firstRadius;     // distancia do centro ate o primeiro no
    Texture2D* icon;       // nullptr = no sem icone
};

// A tabela dos ramos e o tamanho dela. O skillBranchCount vem separado porque
// o sizeof do array nao atravessa o header.
extern const SkillBranchInfo skillBranches[];
extern const int skillBranchCount;


// Quantos nos este ramo REALMENTE tem. O tamanho vem do descricoes, mas
// nunca passa do numero de custos escritos aqui: se alguem acrescentar um
// no la e esquecer o preco aqui, o ramo fica um no menor em vez de ler
// memoria fora da tabela.
int skillBranchNodes(const SkillBranchInfo& branch);

// Posicao de um no: anda em linha reta na direcao do ramo. Calcular em vez
// de escrever a mao e o que torna "mais um no" uma mudanca de um numero.
Vector2 skillNodePosition(const SkillBranchInfo& branch, int node);

// De coordenada da ARVORE para coordenada de TELA, aplicando o zoom e o
// deslocamento atual do arraste (UI.skillTreePan).
Vector2 skillTreeToScreen(Vector2 point);

// Prende o deslocamento do arraste dentro da imagem de fundo, para nao dar
// para arrastar a arvore para fora da tela. Chamar depois de toda mudanca em
// UI.skillTreePan.
void clampSkillTreePan();

// Desenha a tela da arvore: o fundo, as linhas dos ramos, os nos com os
// icones, o ouro, e o tooltip do no sob o cursor.
//
// Sem parametro: os numeros que o tooltip mostra vem das constantes de ganho
// do runProgression.h, que e onde o applySkillLevels tambem as le.
void drawSkillTree();

// ---------------- STATS QUE SAEM DOS NIVEIS SALVOS ----------------
// Os niveis vieram do save la em cima, mas o ganho de cada nivel so existe
// aqui. Remontar em vez de salvar o valor pronto faz com que mudar o
// balanceamento reajuste quem ja tinha save.
//
// A base sai de um Players recem-criado, e nao de numeros repetidos aqui,
// para nao sair de sincronia com os valores padrao do struct.
void applySkillLevels();

// Zera o progresso permanente e apaga o save do disco.
// Tambem reaplica os stats (para voltarem a base) e acende o aviso na tela.
void resetSaveState();

// O clique e o scroll na tela da arvore: arrastar, comprar no, voltar.
//
// Mora aqui, e nao no main(), porque com a resolucao virtual um retangulo do
// uiLayout.h serve para DESENHAR e para testar CLIQUE - entao o clique e o
// desenho de uma tela sao o mesmo assunto, e ficam no mesmo arquivo.
//
// Le o estado da tela do UI e o instantaneo do frame do proprio GAME: o teste
// de frameState fica no main(), que e quem tira o instantaneo.
void handleSkillTreeInput();

#endif   // SKILL_TREE_H