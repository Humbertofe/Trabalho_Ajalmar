#include <errno.h>
#include "pet.h"
#include "pessoa.h"
#include "tipo_pet.h"
#include "arvore.h"
#include "fila.h"

int carregar_pets(const char *arquivo, struct No_Pet **lista, int opcional) {
    FILE *f = fopen(arquivo, "rb");
    if (!f) return opcional && errno == ENOENT;
    struct No_Pet *fim = NULL;
    struct Pet r;
    size_t n;
    int ok = 1;
    while ((n = fread(&r, 1, sizeof r, f)) != 0) {
        if (n != sizeof r || !memchr(r.nome, 0, sizeof r.nome) ||
            r.codigo <= 0 || !r.nome[0] || r.codigo_pes <= 0 || r.codigo_tipo_pet <= 0 || buscar_pet(*lista, r.codigo)) {
            ok = 0;
            break;
        }
        struct No_Pet *novo = malloc(sizeof *novo);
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

int salvar_pets(const char *arquivo, struct No_Pet *lista) {
    FILE *f = fopen(arquivo, "wb");
    if (!f) return 0;
    int ok = 1;
    for (; lista; lista = lista->prox) {
        if (fwrite(&lista->info, sizeof lista->info, 1, f) != 1) { ok = 0; break; }
    }
    if (fclose(f) != 0) ok = 0;
    return ok;
}

struct No_Pet* buscar_pet(struct No_Pet *lista, int codigo) {
    struct No_Pet *atual = lista;
    while (atual) {
        if (atual->info.codigo == codigo) return atual;
        atual = atual->prox;
    }
    return NULL;
}

int pessoa_possui_pet(struct No_Pet *lista, int codigo_pes) {
    struct No_Pet *atual = lista;
    while (atual) {
        if (atual->info.codigo_pes == codigo_pes) return 1;
        atual = atual->prox;
    }
    return 0;
}

int tipo_possui_pet(struct No_Pet *lista, int codigo_tipo) {
    struct No_Pet *atual = lista;
    while (atual) {
        if (atual->info.codigo_tipo_pet == codigo_tipo) return 1;
        atual = atual->prox;
    }
    return 0;
}

int inserir_pet(struct No_Pet **lista, struct Pet p, struct No_Pessoa *lp, struct No_Tipo_Pet *ltp) {
    if (p.codigo <= 0 || p.codigo_pes <= 0 || p.codigo_tipo_pet <= 0 || strlen(p.nome) == 0) {
        printf("[ERRO Validacao] Pet deve ter codigo, codigo_pes, nome e codigo_tipo obrigatorios.\n");
        return 0;
    }
    if (buscar_pet(*lista, p.codigo) != NULL) {
        printf("[ERRO Integridade] Pet ID %d ja existe.\n", p.codigo);
        return 0;
    }
    if (buscar_pessoa(lp, p.codigo_pes) == NULL) {
        printf("[ERRO FK] Pessoa ID %d nao cadastrada.\n", p.codigo_pes);
        return 0;
    }
    if (buscar_tipo_pet(ltp, p.codigo_tipo_pet) == NULL) {
        printf("[ERRO FK] Tipo Pet ID %d nao cadastrado.\n", p.codigo_tipo_pet);
        return 0;
    }

    struct No_Pet *novo = (struct No_Pet*) malloc(sizeof(struct No_Pet));
    if (!novo) {
        printf("[ERRO] Falha de alocacao ao inserir pet.\n");
        exit(1);
    }
    novo->info = p;
    novo->ant = NULL;
    novo->prox = *lista;
    if (*lista) (*lista)->ant = novo;
    *lista = novo;
    printf("[OK] Pet inserido: %d - %s (Dono: %d, Tipo: %d)\n",
           p.codigo, p.nome, p.codigo_pes, p.codigo_tipo_pet);
    return 1;
}

int atualizar_pet(struct No_Pet *lista, struct Pet p, struct No_Pessoa *lp, struct No_Tipo_Pet *ltp) {
    struct No_Pet *node = buscar_pet(lista, p.codigo);

    if (node == NULL) {
        printf("[ERRO] Pet %d nao encontrado para atualizacao.\n", p.codigo);
        return 0;
    }

    if (p.codigo_pes > 0 && buscar_pessoa(lp, p.codigo_pes) == NULL) {
        printf("[ERRO FK] Atualizacao negada: Pessoa ID %d nao existe.\n",
               p.codigo_pes);
        return 0;
    }

    if (p.codigo_tipo_pet > 0 && buscar_tipo_pet(ltp, p.codigo_tipo_pet) == NULL) {
        printf("[ERRO FK] Atualizacao negada: TipoPet ID %d nao existe.\n",
               p.codigo_tipo_pet);
        return 0;
    }

    if (p.codigo_pes > 0) {
        node->info.codigo_pes = p.codigo_pes;
    }

    if (p.codigo_tipo_pet > 0) {
        node->info.codigo_tipo_pet = p.codigo_tipo_pet;
    }

    if (p.nome[0] != '\0') {
        strcpy(node->info.nome, p.nome);
    }

    printf("[OK] Pet %d atualizado.\n", p.codigo);
    return 1;
}

int remover_pet(struct No_Pet **lista, int codigo) {
    struct No_Pet *node = buscar_pet(*lista, codigo);
    if (!node) {
        printf("[ERRO] Pet %d nao encontrado para remocao.\n", codigo);
        return 0;
    }
    if (node->ant) node->ant->prox = node->prox;
    else *lista = node->prox;
    if (node->prox) node->prox->ant = node->ant;

    free(node);
    printf("[OK] Pet %d removido.\n", codigo);
    return 1;
}

void imprimir_pet_codigo(struct No_Pet *lista, int codigo) {
    struct No_Pet *pt = buscar_pet(lista, codigo);
    if (!pt) {
        printf("[SELECT Pet] Nenhum registro encontrado com codigo %d.\n", codigo);
        return;
    }
    printf("[SELECT Pet] ID: %d | Nome: %s | Dono ID: %d | Tipo ID: %d\n",
           pt->info.codigo, pt->info.nome, pt->info.codigo_pes, pt->info.codigo_tipo_pet);
}

int corresponde_pet(const struct Pet *registro, struct Filtro filtro) {
    switch (filtro.campo) {
        case TODOS: return 1;
        case CODIGO: return registro->codigo == filtro.numero;
        case NOME: return strcmp(registro->nome, filtro.texto) == 0;
        case DONO: return registro->codigo_pes == filtro.numero;
        case TIPO: return registro->codigo_tipo_pet == filtro.numero;
        default: return 0;
    }
}

void listar_pets_arvore(struct No_Pet *lista, struct Filtro filtro) {
    struct No_Arvore *raiz = NULL;
    struct No_Pet *atual = lista;
    char buffer[300];

    while (atual) {
        if (!corresponde_pet(&atual->info, filtro)) {
            atual = atual->prox;
            continue;
        }
        snprintf(buffer, sizeof(buffer), "ID Pet: %d | Nome: %s | Dono ID: %d | Tipo ID: %d",
                 atual->info.codigo, atual->info.nome, atual->info.codigo_pes, atual->info.codigo_tipo_pet);
        raiz = inserir_arvore(raiz, atual->info.nome, buffer);
        atual = atual->prox;
    }
    printf("\n--- SELECT PETS (ORDER BY NOME - ARVORE BINARIA) ---\n");
    if (!raiz) printf("  (Nenhum registro)\n");
    else em_ordem(raiz);
    printf("----------------------------------------------------\n");
    liberar_arvore(raiz);
}

void liberar_pets(struct No_Pet *lista) {
    struct No_Pet *aux;
    while (lista) {
        aux = lista;
        lista = lista->prox;
        free(aux);
    }
}
