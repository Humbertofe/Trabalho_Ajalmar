#ifdef _WIN32
#include <string.h>
#define strcasecmp _stricmp
#else
#include <strings.h>
#endif

#include "arvore.h"

static int altura(const struct No_Arvore *n) { return n ? n->altura : 0; }

static void medir(struct No_Arvore *n) {
    int e = altura(n->esq), d = altura(n->dir);
    n->altura = 1 + (e > d ? e : d);
}

static struct No_Arvore *girar_direita(struct No_Arvore *n) {
    struct No_Arvore *topo = n->esq;
    n->esq = topo->dir;
    topo->dir = n;
    medir(n);
    medir(topo);
    return topo;
}

static struct No_Arvore *girar_esquerda(struct No_Arvore *n) {
    struct No_Arvore *topo = n->dir;
    n->dir = topo->esq;
    topo->esq = n;
    medir(n);
    medir(topo);
    return topo;
}

struct No_Arvore* inserir_arvore(struct No_Arvore *raiz, const char *chave, const char *detalhe){
    if (raiz == NULL) {
        struct No_Arvore *novo = malloc(sizeof(struct No_Arvore));
        if (novo == NULL) {
            printf("[ERRO] Falha de alocacao de memoria na Arvore.\n");
            exit(1);
        }
        novo->chave = malloc(strlen(chave) + 1);
        novo->detalhe = malloc(strlen(detalhe) + 1);

        if (novo->chave == NULL || novo->detalhe == NULL){
            free(novo->chave);
            free(novo->detalhe);
            free(novo);
            printf("[ERRO] Falha de alocacao dos textos da arvore.\n");
            exit(1);
        }    
        strcpy(novo->chave, chave);
        strcpy(novo->detalhe, detalhe);
        novo->altura = 1;
        novo->esq = NULL;
        novo->dir = NULL;
        return novo;
        
    }


    if (strcasecmp(chave, raiz->chave) < 0) {
        raiz->esq = inserir_arvore(raiz->esq, chave, detalhe);
    } else {
        raiz->dir = inserir_arvore(raiz->dir, chave, detalhe);
    }
    medir(raiz);
    int equilibrio = altura(raiz->esq) - altura(raiz->dir);
    if (equilibrio > 1) {
        if (altura(raiz->esq->dir) > altura(raiz->esq->esq))
            raiz->esq = girar_esquerda(raiz->esq);
        return girar_direita(raiz);
    }
    if (equilibrio < -1) {
        if (altura(raiz->dir->esq) > altura(raiz->dir->dir))
            raiz->dir = girar_direita(raiz->dir);
        return girar_esquerda(raiz);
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
        free(raiz->chave);
        free(raiz->detalhe);
        free(raiz);
    }
}
