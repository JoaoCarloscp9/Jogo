#include "pilha.h"

void pilhaIniciar(Pilha *p) { 
    p->quantidade = 0; 
}

bool pilhaVazia(const Pilha *p) { 
    return p->quantidade == 0; 
}

bool pilhaCheia(const Pilha *p) {
    return p->quantidade == CAPACIDADE_PILHA; 
}

bool pilhaEmpilhar(Pilha *p, TipoItem item) {
    if (pilhaCheia(p)) return false;
    p->itens[p->quantidade++] = item;
    return true;
}

bool pilhaDesempilhar(Pilha *p, TipoItem *item) {
    if (pilhaVazia(p)) return false;
    *item = p->itens[--p->quantidade];
    return true;
}