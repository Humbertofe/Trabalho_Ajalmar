#ifndef STRUCTS_H
#define STRUCTS_H

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>

struct Pessoa{
    int codigo;
    char nome[100];
    char fone[20];
    char endereco[150];
    char data_nascimento[15];
};

struct Tipo_Pet{
    int codigo;
    char descricao[100];
};

struct Pet{
    int codigo;
    int codigo_pes;
    char nome[100];
    int codigo_tipo_pet;
};

struct No_Pessoa {
    struct Pessoa info;
    struct No_Pessoa *ant;
    struct No_Pessoa *prox;
};

struct No_Tipo_Pet {
    struct Tipo_Pet info;
    struct No_Tipo_Pet *ant;
    struct No_Tipo_Pet *prox;
};

struct No_Pet {
    struct Pet info;
    struct No_Pet *ant;
    struct No_Pet *prox;
};

struct No_Comando {
    char comando[512];
    struct No_Comando *prox;
};

struct Fila_Comandos{
    struct No_Comando *inicio;
    struct No_Comando *fim;
};

#endif
