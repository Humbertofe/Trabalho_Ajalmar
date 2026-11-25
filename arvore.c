#include "arvore.h"

struct No_Arvore* inserir_arvore(struct No_Arvore *raiz, const char *chave, const char *detalhe) {
    if (raiz == NULL) {
        struct No_Arvore *novo = (struct No_Arvore*) malloc(sizeof(struct No_Arvore));
        if (novo == NULL) {
            printf("[ERRO] Falha de alocacao de memoria na Arvore.\n");
            exit(1);
        }
        strncpy(novo->chave, chave, sizeof(novo->chave) - 1);
        novo->chave[sizeof(novo->chave) - 1] = '\0';
        strncpy(novo->detalhe, detalhe, sizeof(novo->detalhe) - 1);
        novo->detalhe[sizeof(novo->detalhe) - 1] = '\0';
        novo->esq = NULL;
        novo->dir = NULL;
        return novo;
    }

    if (strcasecmp(chave, raiz->chave) < 0) {
        raiz->esq = inserir_arvore(raiz->esq, chave, detalhe);
    } else {
        raiz->dir = inserir_arvore(raiz->dir, chave, detalhe);
    }
    return raiz;
}

void em_ordem(struct No_Arvore *raiz) {
    if (raiz != NULL) {
        em_ordem(raiz->esq);
        printf("  %s\n", raiz->detalhe);
        em_ordem(raiz->dir);
    }
}

void liberar_arvore(struct No_Arvore *raiz) {
    if (raiz != NULL) {
        liberar_arvore(raiz->esq);
        liberar_arvore(raiz->dir);
        free(raiz);
    }
}
