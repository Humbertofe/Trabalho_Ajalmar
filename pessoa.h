#ifndef PESSOA_H
#define PESSOA_H

struct No_Pet;

struct Pessoa{
    int codigo;
    char nome[100];
    char fone[20];
    char endereco[150];
    char data_nascimento[15];
};

struct No_Pessoa {
    struct Pessoa info;
    struct No_Pessoa *ant;
    struct No_Pessoa *prox;
};

struct No_Pessoa* carregar_pessoas(const char *arquivo);
void salvar_pessoas(const char *arquivo, struct No_Pessoa *lista);
struct No_Pessoa* buscar_pessoa(struct No_Pessoa *lista, int codigo);
int inserir_pessoa(struct No_Pessoa **lista, struct Pessoa p);
int atualizar_pessoa(struct No_Pessoa *lista, struct Pessoa p);
int remover_pessoa(struct No_Pessoa **lista, int codigo, struct No_Pet *lista_pets);
void imprimir_pessoa_codigo(struct No_Pessoa *lista, int codigo);
void listar_pessoas_arvore(struct No_Pessoa *lista, int filtro_codigo);
void liberar_pessoas(struct No_Pessoa *lista);

#endif
