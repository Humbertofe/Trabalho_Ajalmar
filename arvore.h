#ifndef ARVORE_H
#define ARVORE_H

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

struct No_Arvore {
    int altura;
    char *chave;
    char *detalhe;
    struct No_Arvore *esq;
    struct No_Arvore *dir;
};

struct No_Arvore* inserir_arvore(struct No_Arvore *raiz, const char *chave, const char *detalhe);
void em_ordem(struct No_Arvore *raiz);
void liberar_arvore(struct No_Arvore *raiz);

#endif
