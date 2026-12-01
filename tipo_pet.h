#ifndef TIPO_PET_H
#define TIPO_PET_H

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

struct Filtro;

struct No_Pet;

struct Tipo_Pet {
    int codigo;
    char descricao[100];
};

struct No_Tipo_Pet {
    struct Tipo_Pet info;
    struct No_Tipo_Pet *ant;
    struct No_Tipo_Pet *prox;
};

int carregar_tipos_pet(const char *arquivo, struct No_Tipo_Pet **lista, int opcional);
int salvar_tipos_pet(const char *arquivo, struct No_Tipo_Pet *lista);
struct No_Tipo_Pet* buscar_tipo_pet(struct No_Tipo_Pet *lista, int codigo);
int inserir_tipo_pet(struct No_Tipo_Pet **lista, struct Tipo_Pet tp);
int atualizar_tipo_pet(struct No_Tipo_Pet *lista, struct Tipo_Pet tp);
int remover_tipo_pet(struct No_Tipo_Pet **lista, int codigo, struct No_Pet *lista_pets);
void imprimir_tipo_pet_codigo(struct No_Tipo_Pet *lista, int codigo);
int corresponde_tipo_pet(const struct Tipo_Pet *registro, struct Filtro filtro);
void listar_tipos_pet_arvore(struct No_Tipo_Pet *lista, struct Filtro filtro);
void liberar_tipos_pet(struct No_Tipo_Pet *lista);

#endif
