#include "pessoa.h"
#include "pet.h"
#include "arvore.h"

struct No_Pessoa* carregar_pessoas(const char *arquivo) {
    FILE *f = fopen(arquivo, "rb");
    if (!f) return NULL;

    struct No_Pessoa *inicio = NULL, *fim = NULL;
    struct Pessoa p;
    while (fread(&p, sizeof(struct Pessoa), 1, f) == 1) {
        struct No_Pessoa *novo = (struct No_Pessoa*) malloc(sizeof(struct No_Pessoa));
        if (!novo) {
            printf("[ERRO] Falha de alocacao ao carregar pessoas.\n");
            exit(1);
        }
        novo->info = p;
        novo->prox = NULL;
        novo->ant = fim;
        if (fim) fim->prox = novo;
        else inicio = novo;
        fim = novo;
    }
    fclose(f);
    return inicio;
}

void salvar_pessoas(const char *arquivo, struct No_Pessoa *lista) {
    FILE *f = fopen(arquivo, "wb");
    if (!f) {
        printf("[ERRO] Nao foi possivel salvar %s\n", arquivo);
        return;
    }
    struct No_Pessoa *atual = lista;
    while (atual) {
        fwrite(&(atual->info), sizeof(struct Pessoa), 1, f);
        atual = atual->prox;
    }
    fclose(f);
}

struct No_Pessoa* buscar_pessoa(struct No_Pessoa *lista, int codigo) {
    struct No_Pessoa *atual = lista;
    while (atual) {
        if (atual->info.codigo == codigo) return atual;
        atual = atual->prox;
    }
    return NULL;
}

int formato_data(const char *data){
    if (strlen(data) != 10) {
        return 0;
    }

    for (int i = 0; i < 10; i++){
        if (i == 2 || i == 5){
            if (data[i] != '/'){
                return 0;
            }
        } else if (data[i] < '0' || data [i] > '9'){
            return 0;
        }
    }

    return 1;
}

int inserir_pessoa(struct No_Pessoa **lista, struct Pessoa p) {
    if (p.codigo <= 0 || strlen(p.nome) == 0 || strlen(p.data_nascimento) == 0) {
        printf("[ERRO Validacao] Pessoa deve ter codigo, nome e data_nascimento obrigatorios.\n");
        return 0;
    }

    if(!formato_data(p.data_nascimento)) {
        printf("[ERRO Validacao] Use dd/mm/yyyy na data de nascimento.\n");
        return 0;
    }

    if (buscar_pessoa(*lista, p.codigo) != NULL) {
        printf("[ERRO Integridade] Codigo Pessoa %d ja existe.\n", p.codigo);
        return 0;
    }

    struct No_Pessoa *novo = (struct No_Pessoa*) malloc(sizeof(struct No_Pessoa));
    if (!novo) {
        printf("[ERRO] Falha de alocacao ao inserir pessoa.\n");
        exit(1);
    }
    novo->info = p;
    novo->ant = NULL;
    novo->prox = *lista;
    if (*lista) (*lista)->ant = novo;
    *lista = novo;
    printf("[OK] Pessoa inserida: %d - %s\n", p.codigo, p.nome);
    return 1;
}

int atualizar_pessoa(struct No_Pessoa *lista, struct Pessoa p) {
    struct No_Pessoa *node = buscar_pessoa(lista, p.codigo);
    if (!node) {
        printf("[ERRO] Pessoa %d nao encontrada para atualizacao.\n", p.codigo);
        return 0;
    }

    if (p.data_nascimento[0] != '\0' && !formato_data(p.data_nascimento)) {
        printf("[ERRO Validacao] Use dd/mm/yyyy na data de nascimento.\n");
        return 0;
    }
    
    if (strlen(p.nome) > 0) strcpy(node->info.nome, p.nome);
    if (strlen(p.fone) > 0) strcpy(node->info.fone, p.fone);
    if (strlen(p.endereco) > 0) strcpy(node->info.endereco, p.endereco);
    if (strlen(p.data_nascimento) > 0) strcpy(node->info.data_nascimento, p.data_nascimento);
    printf("[OK] Pessoa %d atualizada.\n", p.codigo);
    return 1;
}

int remover_pessoa(struct No_Pessoa **lista, int codigo, struct No_Pet *lista_pets) {
    if (pessoa_possui_pet(lista_pets, codigo)) {
        printf("[ERRO Integridade] Impossivel remover Pessoa %d: possui pets vinculados.\n", codigo);
        return 0;
    }
    struct No_Pessoa *node = buscar_pessoa(*lista, codigo);
    if (!node) {
        printf("[ERRO] Pessoa %d nao encontrada para remocao.\n", codigo);
        return 0;
    }

    if (node->ant) node->ant->prox = node->prox;
    else *lista = node->prox;

    if (node->prox) node->prox->ant = node->ant;

    free(node);
    printf("[OK] Pessoa %d removida.\n", codigo);
    return 1;
}

void imprimir_pessoa_codigo(struct No_Pessoa *lista, int codigo) {
    struct No_Pessoa *p = buscar_pessoa(lista, codigo);
    if (!p) {
        printf("[SELECT Pessoa] Nenhum registro encontrado com codigo %d.\n", codigo);
        return;
    }
    printf("[SELECT Pessoa] ID: %d | Nome: %s | Fone: %s | Endereco: %s | Nasc: %s\n",
           p->info.codigo, p->info.nome,
           strlen(p->info.fone) ? p->info.fone : "-",
           strlen(p->info.endereco) ? p->info.endereco : "-",
           p->info.data_nascimento);
}

void listar_pessoas_arvore(struct No_Pessoa *lista, int filtro_codigo) {
    struct No_Arvore *raiz = NULL;
    struct No_Pessoa *atual = lista;
    char buffer[400];

    while (atual) {
        if (filtro_codigo != 0 && atual->info.codigo != filtro_codigo) {
            atual = atual->prox;
            continue;
        }
        snprintf(buffer, sizeof(buffer), "ID: %d | Nome: %s | Fone: %s | Endereco: %s | Nasc: %s",
                 atual->info.codigo, atual->info.nome,
                 strlen(atual->info.fone) ? atual->info.fone : "-",
                 strlen(atual->info.endereco) ? atual->info.endereco : "-",
                 atual->info.data_nascimento);
        raiz = inserir_arvore(raiz, atual->info.nome, buffer);
        atual = atual->prox;
    }
    printf("\n--- SELECT PESSOAS (ORDER BY NOME - ARVORE BINARIA) ---\n");
    if (!raiz) printf("  (Nenhum registro)\n");
    else em_ordem(raiz);
    printf("-------------------------------------------------------\n");
    liberar_arvore(raiz);
}

void liberar_pessoas(struct No_Pessoa *lista) {
    struct No_Pessoa *aux;
    while (lista) {
        aux = lista;
        lista = lista->prox;
        free(aux);
    }
}
