#include <errno.h>
#include "pessoa.h"
#include "pet.h"
#include "arvore.h"
#include "fila.h"

int carregar_pessoas(const char *arquivo, struct No_Pessoa **lista, int opcional) {
    FILE *f = fopen(arquivo, "rb");
    if (!f) return opcional && errno == ENOENT;
    struct No_Pessoa *fim = NULL;
    struct Pessoa r;
    size_t n;
    int ok = 1;
    while ((n = fread(&r, 1, sizeof r, f)) != 0) {
        if (n != sizeof r || !memchr(r.nome, 0, sizeof r.nome) || !memchr(r.fone, 0, sizeof r.fone) || !memchr(r.endereco, 0, sizeof r.endereco) || !memchr(r.data_nascimento, 0, sizeof r.data_nascimento) ||
            r.codigo <= 0 || !r.nome[0] || !formato_data(r.data_nascimento) || buscar_pessoa(*lista, r.codigo)) {
            ok = 0;
            break;
        }
        struct No_Pessoa *novo = malloc(sizeof *novo);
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

int salvar_pessoas(const char *arquivo, struct No_Pessoa *lista) {
    FILE *f = fopen(arquivo, "wb");
    if (!f) return 0;
    int ok = 1;
    for (; lista; lista = lista->prox) {
        if (fwrite(&lista->info, sizeof lista->info, 1, f) != 1) { ok = 0; break; }
    }
    if (fclose(f) != 0) ok = 0;
    return ok;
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
    size_t tamanho = strlen(data);
    if (tamanho != 8 && tamanho != 10) {
        return 0;
    }

    for (size_t i = 0; i < tamanho; i++){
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

int normalizar_data(const char *data, char destino[11]) {
    if (!formato_data(data)) {
        puts("[ERRO Validacao] Use dd/mm/aaaa ou dd/mm/aa.");
        return 0;
    }
    if (strlen(data) == 10) {
        strcpy(destino, data);
    } else {
        memcpy(destino, data, 6);
        destino[6] = data[6] < '5' ? '2' : '1';
        destino[7] = data[6] < '5' ? '0' : '9';
        strcpy(destino + 8, data + 6);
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

int atualizar_pessoa(struct No_Pessoa *lista, struct Pessoa p, int tem_fone, int tem_endereco) {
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
    if (tem_fone) strcpy(node->info.fone, p.fone);
    if (tem_endereco) strcpy(node->info.endereco, p.endereco);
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

int corresponde_pessoa(const struct Pessoa *registro, struct Filtro filtro) {
    switch (filtro.campo) {
        case TODOS: return 1;
        case CODIGO: return registro->codigo == filtro.numero;
        case NOME: return strcmp(registro->nome, filtro.texto) == 0;
        case FONE: return strcmp(registro->fone, filtro.texto) == 0;
        case ENDERECO: return strcmp(registro->endereco, filtro.texto) == 0;
        case NASCIMENTO: return strcmp(registro->data_nascimento, filtro.texto) == 0;
        default: return 0;
    }
}

void listar_pessoas_arvore(struct No_Pessoa *lista, struct Filtro filtro) {
    struct No_Arvore *raiz = NULL;
    struct No_Pessoa *atual = lista;
    char buffer[400];

    while (atual) {
        if (!corresponde_pessoa(&atual->info, filtro)) {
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
