#include <errno.h>
#include "tipo_pet.h"
#include "pet.h"
#include "arvore.h"
#include "fila.h"

int carregar_tipos_pet(const char *arquivo, struct No_Tipo_Pet **lista, int opcional) {
    FILE *f = fopen(arquivo, "rb");
    if (!f) return opcional && errno == ENOENT;
    struct No_Tipo_Pet *fim = NULL;
    struct Tipo_Pet r;
    size_t n;
    int ok = 1;
    while ((n = fread(&r, 1, sizeof r, f)) != 0) {
        if (n != sizeof r || !memchr(r.descricao, 0, sizeof r.descricao) ||
            r.codigo <= 0 || !r.descricao[0] || buscar_tipo_pet(*lista, r.codigo)) {
            ok = 0;
            break;
        }
        struct No_Tipo_Pet *novo = malloc(sizeof *novo);
        if (!novo) { ok = 0; break; }
        novo->info = r;
        novo->ant = fim;
        novo->prox = NULL;
        if (fim) fim->prox = novo;
        else *lista = novo;
        fim = novo;
    }
    if (ferror(f)) ok = 0;
    if (fclose(f) != 0) ok = 0;
    return ok;
}

int salvar_tipos_pet(const char *arquivo, struct No_Tipo_Pet *lista) {
    FILE *f = fopen(arquivo, "wb");
    if (!f) return 0;
    int ok = 1;
    for (; lista; lista = lista->prox) {
        if (fwrite(&lista->info, sizeof lista->info, 1, f) != 1) { ok = 0; break; }
    }
    if (fclose(f) != 0) ok = 0;
    return ok;
}

struct No_Tipo_Pet* buscar_tipo_pet(struct No_Tipo_Pet *lista, int codigo) {
    struct No_Tipo_Pet *atual = lista;
    while (atual) {
        if (atual->info.codigo == codigo) return atual;
        atual = atual->prox;
    }
    return NULL;
}

int inserir_tipo_pet(struct No_Tipo_Pet **lista, struct Tipo_Pet tp) {
    if (tp.codigo <= 0 || strlen(tp.descricao) == 0) {
        printf("[ERRO Validacao] TipoPet deve ter codigo e descricao obrigatorios.\n");
        return 0;
    }
    if (buscar_tipo_pet(*lista, tp.codigo) != NULL) {
        printf("[ERRO Integridade] Tipo Pet ID %d ja existe.\n", tp.codigo);
        return 0;
    }

    struct No_Tipo_Pet *novo = (struct No_Tipo_Pet*) malloc(sizeof(struct No_Tipo_Pet));
    if (!novo) {
        printf("[ERRO] Falha de alocacao ao inserir tipo_pet.\n");
        exit(1);
    }
    novo->info = tp;
    novo->ant = NULL;
    novo->prox = *lista;
    if (*lista) (*lista)->ant = novo;
    *lista = novo;
    printf("[OK] TipoPet inserido: %d - %s\n", tp.codigo, tp.descricao);
    return 1;
}

int atualizar_tipo_pet(struct No_Tipo_Pet *lista, struct Tipo_Pet tp) {
    struct No_Tipo_Pet *node = buscar_tipo_pet(lista, tp.codigo);
    if (!node) {
        printf("[ERRO] TipoPet %d nao encontrado.\n", tp.codigo);
        return 0;
    }
    if (strlen(tp.descricao) > 0) strcpy(node->info.descricao, tp.descricao);
    printf("[OK] TipoPet %d atualizado.\n", tp.codigo);
    return 1;
}

int remover_tipo_pet(struct No_Tipo_Pet **lista, int codigo, struct No_Pet *lista_pets) {
    if (tipo_possui_pet(lista_pets, codigo)) {
        printf("[ERRO Integridade] Impossivel remover TipoPet %d: existem pets vinculados.\n", codigo);
        return 0;
    }
    struct No_Tipo_Pet *node = buscar_tipo_pet(*lista, codigo);
    if (!node) {
        printf("[ERRO] TipoPet %d nao encontrado.\n", codigo);
        return 0;
    }
    if (node->ant) node->ant->prox = node->prox;
    else *lista = node->prox;
    if (node->prox) node->prox->ant = node->ant;

    free(node);
    printf("[OK] TipoPet %d removido.\n", codigo);
    return 1;
}

void imprimir_tipo_pet_codigo(struct No_Tipo_Pet *lista, int codigo) {
    struct No_Tipo_Pet *tp = buscar_tipo_pet(lista, codigo);
    if (!tp) {
        printf("[SELECT TipoPet] Nenhum registro encontrado com codigo %d.\n", codigo);
        return;
    }
    printf("[SELECT TipoPet] ID: %d | Descricao: %s\n", tp->info.codigo, tp->info.descricao);
}

int corresponde_tipo_pet(const struct Tipo_Pet *registro, struct Filtro filtro) {
    switch (filtro.campo) {
        case TODOS: return 1;
        case CODIGO: return registro->codigo == filtro.numero;
        case DESCRICAO: return strcmp(registro->descricao, filtro.texto) == 0;
        default: return 0;
    }
}

void listar_tipos_pet_arvore(struct No_Tipo_Pet *lista, struct Filtro filtro) {
    struct No_Arvore *raiz = NULL;
    struct No_Tipo_Pet *atual = lista;
    char buffer[300];

    while (atual) {
        if (!corresponde_tipo_pet(&atual->info, filtro)) {
            atual = atual->prox;
            continue;
        }
        snprintf(buffer, sizeof(buffer), "ID: %d | Descricao: %s",
                 atual->info.codigo, atual->info.descricao);
        raiz = inserir_arvore(raiz, atual->info.descricao, buffer);
        atual = atual->prox;
    }
    printf("\n--- SELECT TIPOS DE PET (ORDER BY NOME/DESCRICAO - ARVORE BINARIA) ---\n");
    if (!raiz) printf("  (Nenhum registro)\n");
    else em_ordem(raiz);
    printf("--------------------------------------------------------------------\n");
    liberar_arvore(raiz);
}

void liberar_tipos_pet(struct No_Tipo_Pet *lista) {
    struct No_Tipo_Pet *aux;
    while (lista) {
        aux = lista;
        lista = lista->prox;
        free(aux);
    }
}
