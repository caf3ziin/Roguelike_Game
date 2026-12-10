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
// skillValues - quanto cada nivel da de ganho, para o tooltip dizer o numero
//               em vez de uma descricao vaga. Vem por parametro porque as
//               constantes que o formam ainda sao locais do main(), onde o
//               applySkillLevels tambem as le. Quando elas forem para o
//               runProgression.h, que e o lugar delas, este parametro some.
//
// movementSpeedPerLevel - a tabela de ganho de velocidade no a no. Vem a parte
//               do skillValues porque os nos do ramo de MOVIMENTO deixaram de
//               valer todos a mesma coisa, entao o tooltip precisa do valor do
//               no sob o cursor, e nao de um numero so. Some junto com o
//               parametro de cima, pelo mesmo motivo.
void drawSkillTree(const SkillValues& skillValues, const float* movementSpeedPerLevel);

#endif   // SKILL_TREE_H
