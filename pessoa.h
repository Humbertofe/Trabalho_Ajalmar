#ifndef PESSOA_H
#define PESSOA_H

struct Filtro;

struct No_Pet;
int formato_data(const char *data);
int normalizar_data(const char *data, char destino[11]);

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

int carregar_pessoas(const char *arquivo, struct No_Pessoa **lista, int opcional);
int salvar_pessoas(const char *arquivo, struct No_Pessoa *lista);
struct No_Pessoa* buscar_pessoa(struct No_Pessoa *lista, int codigo);
int inserir_pessoa(struct No_Pessoa **lista, struct Pessoa p);
int atualizar_pessoa(struct No_Pessoa *lista, struct Pessoa p, int tem_fone, int tem_endereco);
int remover_pessoa(struct No_Pessoa **lista, int codigo, struct No_Pet *lista_pets);
void imprimir_pessoa_codigo(struct No_Pessoa *lista, int codigo);
int corresponde_pessoa(const struct Pessoa *registro, struct Filtro filtro);
void listar_pessoas_arvore(struct No_Pessoa *lista, struct Filtro filtro);
void liberar_pessoas(struct No_Pessoa *lista);

#endif
