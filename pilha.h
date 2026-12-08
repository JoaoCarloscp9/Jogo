#ifndef PILHA_H
#define PILHA_H

#include <stdbool.h>

#define CAPACIDADE_PILHA 5

typedef enum {
    ITEM_CURA,
    ITEM_EXP
} TipoItem;

typedef struct {
    TipoItem itens[CAPACIDADE_PILHA];
    int quantidade;
} Pilha;

void pilhaIniciar(Pilha *p);
bool pilhaVazia(const Pilha *p);
bool pilhaCheia(const Pilha *p);
bool pilhaEmpilhar(Pilha *p, TipoItem item);
bool pilhaDesempilhar(Pilha *p, TipoItem *item);

#endif