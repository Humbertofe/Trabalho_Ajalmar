#include "tipo_pet.h"
#include "pet.h"
#include "arvore.h"

struct No_Tipo_Pet* carregar_tipos_pet(const char *arquivo) {
    FILE *f = fopen(arquivo, "rb");
    if (!f) return NULL;

    struct No_Tipo_Pet *inicio = NULL, *fim = NULL;
    struct Tipo_Pet tp;
    while (fread(&tp, sizeof(struct Tipo_Pet), 1, f) == 1) {
        struct No_Tipo_Pet *novo = (struct No_Tipo_Pet*) malloc(sizeof(struct No_Tipo_Pet));
        if (!novo) {
            printf("[ERRO] Falha de alocacao ao carregar tipos de pet.\n");
            exit(1);
        }
        novo->info = tp;
        novo->prox = NULL;
        novo->ant = fim;
        if (fim) fim->prox = novo;
        else inicio = novo;
        fim = novo;
    }
    fclose(f);
    return inicio;
}

void salvar_tipos_pet(const char *arquivo, struct No_Tipo_Pet *lista) {
    FILE *f = fopen(arquivo, "wb");
    if (!f) {
        printf("[ERRO] Nao foi possivel salvar %s\n", arquivo);
        return;
    }
    struct No_Tipo_Pet *atual = lista;
    while (atual) {
        fwrite(&(atual->info), sizeof(struct Tipo_Pet), 1, f);
        atual = atual->prox;
    }
    fclose(f);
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

void listar_tipos_pet_arvore(struct No_Tipo_Pet *lista, int filtro_codigo) {
    struct No_Arvore *raiz = NULL;
    struct No_Tipo_Pet *atual = lista;
    char buffer[300];

    while (atual) {
        if (filtro_codigo != 0 && atual->info.codigo != filtro_codigo) {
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
