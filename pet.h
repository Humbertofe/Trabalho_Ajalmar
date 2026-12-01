#ifndef PET_H
#define PET_H

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

struct Filtro;

struct No_Pessoa;
struct No_Tipo_Pet;

struct Pet {
    int codigo;
    int codigo_pes;
    char nome[100];
    int codigo_tipo_pet;
};

struct No_Pet {
    struct Pet info;
    struct No_Pet *ant;
    struct No_Pet *prox;
};

int carregar_pets(const char *arquivo, struct No_Pet **lista, int opcional);
int salvar_pets(const char *arquivo, struct No_Pet *lista);
struct No_Pet* buscar_pet(struct No_Pet *lista, int codigo);
int inserir_pet(struct No_Pet **lista, struct Pet p, struct No_Pessoa *lp, struct No_Tipo_Pet *ltp);
int atualizar_pet(struct No_Pet *lista, struct Pet p, struct No_Pessoa *lp, struct No_Tipo_Pet *ltp);
int remover_pet(struct No_Pet **lista, int codigo);
int pessoa_possui_pet(struct No_Pet *lista, int codigo_pes);
int tipo_possui_pet(struct No_Pet *lista, int codigo_tipo);
void imprimir_pet_codigo(struct No_Pet *lista, int codigo);
int corresponde_pet(const struct Pet *registro, struct Filtro filtro);
void listar_pets_arvore(struct No_Pet *lista, struct Filtro filtro);
void liberar_pets(struct No_Pet *lista);

#endif
