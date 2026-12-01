#ifndef FILA_H
#define FILA_H

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>
enum Campo {
    TODOS, CODIGO, NOME, DESCRICAO, FONE, ENDERECO, NASCIMENTO, DONO, TIPO
};

struct Filtro {
    enum Campo campo;
    const char *texto;
    char data[11];
    char nome[100];
    int numero;
};

#include "pessoa.h"
#include "tipo_pet.h"
#include "pet.h"

struct No_Comando {
    char *comando;
    struct No_Comando *prox;
};

struct Fila_Comandos {
    struct No_Comando *inicio;
    struct No_Comando *fim;
};

int ler_linha(FILE *f, char *s, size_t cap);
struct Fila_Comandos* criar_fila(void);
void enfileirar(struct Fila_Comandos *f, const char *cmd);
char* desenfileirar(struct Fila_Comandos *f);
int fila_vazia(struct Fila_Comandos *f);
int validar_comando(const char *cmd);
void processar_script(struct Fila_Comandos *geral, struct Fila_Comandos *f_pes, struct Fila_Comandos *f_tipo, struct Fila_Comandos *f_pet);
void executar_fila_operacoes(struct Fila_Comandos *f, int tipo_entidade, struct No_Pessoa **lp, struct No_Tipo_Pet **ltp, struct No_Pet **lpet);
void liberar_fila(struct Fila_Comandos *f);

#endif
