#ifdef _WIN32
#include <string.h>
#define strcasecmp _stricmp
#else
#include <strings.h>
#endif

#include "fila.h"
#include <errno.h>
#include <limits.h>

void trim(char *str) {
    char *start = str;
    while (isspace((unsigned char)*start)) start++;
    memmove(str, start, strlen(start) + 1);

    size_t len = strlen(str);
    while (len > 0 && (isspace((unsigned char)str[len - 1]) || str[len - 1] == ';')) {
        str[--len] = '\0';
    }
}

void limpar_aspas(char *str) {
    trim(str);
    size_t len = strlen(str);
    if (len >= 2 && ((str[0] == '\'' && str[len - 1] == '\'') || (str[0] == '"' && str[len - 1] == '"'))) {
        memmove(str, str + 1, len - 2);
        str[len - 2] = '\0';
    }
}

int separar_itens(char *texto, char *itens[], int limite) {
    int quantidade = 0;
    char aspas = '\0';
    char *inicio = texto;

    for (char *p = texto; ; p++) {
        char c = *p;

        if (c == '\0' || (c == ',' && aspas == '\0')) {
            if (aspas != '\0' || quantidade == limite) return -1;

            *p = '\0';
            trim(inicio);
            if (*inicio == '\0') return -1;

            itens[quantidade++] = inicio;
            if (c == '\0') return quantidade;
            inicio = p + 1;
        } else if (c == aspas) {
            aspas = '\0';
        } else if (aspas == '\0' && (c == '\'' || c == '"')) {
            aspas = c;
        }
    }
}

struct Fila_Comandos* criar_fila() {
    struct Fila_Comandos *f = (struct Fila_Comandos*) malloc(sizeof(struct Fila_Comandos));
    if (!f) {
        printf("[ERRO] Falha de alocacao na Fila.\n");
        exit(1);
    }
    f->inicio = NULL;
    f->fim = NULL;
    return f;
}

void enfileirar(struct Fila_Comandos *f, const char *cmd) {
    struct No_Comando *novo = malloc(sizeof(struct No_Comando));
    if (novo == NULL) {
        printf("[ERRO] Falha de alocacao ao enfileirar comando.\n");
        exit(1);
    }

    novo->comando = malloc(strlen(cmd) + 1);
    if (novo->comando == NULL) {
        free(novo);
        printf("[ERRO] Falha de alocacao do texto do comando.\n");
        exit(1);
    }

    strcpy(novo->comando, cmd);
    novo->prox = NULL;

    if (f->fim) {
        f->fim->prox = novo;
    } else {
        f->inicio = novo;
    }

    f->fim = novo;
}

char *desenfileirar(struct Fila_Comandos *f) {
    if (fila_vazia(f)) {
        return NULL;
    }

    struct No_Comando *primeiro = f->inicio;
    char *cmd = primeiro->comando;

    f->inicio = primeiro->prox;
    if (f->inicio == NULL) {
        f->fim = NULL;
    }

    free(primeiro);
    return cmd;
}

int fila_vazia(struct Fila_Comandos *f) {
    return (f->inicio == NULL);
}

int validar_comando(const char *cmd) {
    if (!cmd || strlen(cmd) < 10) return 0;

    char copia[512];
    strncpy(copia, cmd, sizeof(copia) - 1);
    copia[sizeof(copia) - 1] = '\0';
    for (int i = 0; copia[i]; i++) copia[i] = (char)tolower((unsigned char)copia[i]);

    int tem_tabela = (strstr(copia, "tipo_pet") != NULL ||
                      strstr(copia, "pessoa") != NULL ||
                      strstr(copia, "pet") != NULL);
    if (!tem_tabela) return 0;

    if (strncmp(copia, "insert into", 11) == 0 && strstr(copia, "values") != NULL) return 1;
    if (strncmp(copia, "update ", 7) == 0 && strstr(copia, " set ") != NULL && strstr(copia, " where ") != NULL) return 1;
    if (strncmp(copia, "delete from", 11) == 0 && strstr(copia, " where ") != NULL) return 1;
    if (strncmp(copia, "select * from", 13) == 0 && (strstr(copia, " where ") != NULL || strstr(copia, " order by ") != NULL)) return 1;

    return 0;
}

void processar_script(struct Fila_Comandos *geral, struct Fila_Comandos *f_pes, struct Fila_Comandos *f_tipo, struct Fila_Comandos *f_pet) {
    while (!fila_vazia(geral)) {
        char *cmd = desenfileirar(geral);
        trim(cmd);
        if (validar_comando(cmd)) {
            char copia_comando[512];
            strncpy(copia_comando, cmd, sizeof(copia_comando) - 1);
            copia_comando[sizeof(copia_comando) - 1] = '\0';
            for (int i = 0; copia_comando[i]; i++) copia_comando[i] = (char)tolower((unsigned char)copia_comando[i]);
            
            char *operacao = strtok(copia_comando, " \t(");

            if (strcmp(operacao, "select") == 0) {
            strtok(NULL, " \t(");
            }
            if (strcmp(operacao, "update") != 0) {
            strtok(NULL, " \t(");
            }
            char *tabela = strtok(NULL, " \t(");

            if (tabela != NULL && strcmp(tabela, "pet") == 0) {
            enfileirar(f_pet, cmd);
            } else if (tabela != NULL && strcmp(tabela, "pessoa") == 0) {
            enfileirar(f_pes, cmd);
            } else if (tabela != NULL && strcmp(tabela, "tipo_pet") == 0) {
            enfileirar(f_tipo, cmd);
            } else {
            printf("[SCRIPT] Tabela invalida: %s\n", cmd);
            }
            
        } else {
            printf("[SCRIPT] Comando invalido descartado: %s\n", cmd);
        }
        free(cmd);
    }
}

int ler_codigo(const char *texto, int *codigo) {
    char *fim;
    errno = 0;
    long numero = strtol(texto, &fim, 10);
    if (fim == texto || *fim != '\0' || errno == ERANGE || numero <= 0 || numero > INT_MAX) {
        printf("[ERRO] Informe um codigo inteiro positivo.\n");
        return 0;
    }
    *codigo = (int)numero;
    return 1;
}

int ler_filtro(char *condicao, int *codigo) {
    char *igual = strchr(condicao, '=');
    if (igual) {
        *igual = '\0';
        trim(condicao);
        trim(igual + 1);
        if (strcasecmp(condicao, "codigo") == 0) return ler_codigo(igual + 1, codigo);
    }
    printf("[ERRO] Use WHERE codigo = numero.\n");
    return 0;
}

int copiar_texto(char *destino, size_t capacidade, const char *valor) {
    if (strlen(valor) >= capacidade) {
        printf("[ERRO] Texto maior que o campo permite.\n");
        return 0;
    }
    strcpy(destino, valor);
    return 1;
}

int preencher_pessoa(struct Pessoa *registro, const char *campo, const char *valor) {
    if (strcasecmp(campo, "nome") == 0)
        return copiar_texto(registro->nome, sizeof(registro->nome), valor);
    if (strcasecmp(campo, "fone") == 0)
        return copiar_texto(registro->fone, sizeof(registro->fone), valor);
    if (strcasecmp(campo, "endereco") == 0)
        return copiar_texto(registro->endereco, sizeof(registro->endereco), valor);
    if (strcasecmp(campo, "data_nascimento") == 0 && strlen(valor) != 10) {
        printf("[ERRO Validacao] Use dd/mm/yyyy na data de nascimento.\n");
        return 0;
    }
    if (strcasecmp(campo, "data_nascimento") == 0)
        return copiar_texto(registro->data_nascimento, sizeof(registro->data_nascimento), valor);
    printf("[ERRO] Campo desconhecido: %s\n", campo);
    return 0;
}

int preencher_tipo(struct Tipo_Pet *registro, const char *campo, const char *valor) {
    if (strcasecmp(campo, "descricao") == 0 || strcasecmp(campo, "nome") == 0)
        return copiar_texto(registro->descricao, sizeof(registro->descricao), valor);
    printf("[ERRO] Campo desconhecido: %s\n", campo);
    return 0;
}

int preencher_pet(struct Pet *registro, const char *campo, const char *valor) {
    if (strcasecmp(campo, "nome") == 0)
        return copiar_texto(registro->nome, sizeof(registro->nome), valor);
    if (strcasecmp(campo, "codigo_pes") == 0 || strcasecmp(campo, "codigo_cli") == 0)
        return ler_codigo(valor, &registro->codigo_pes);
    if (strcasecmp(campo, "codigo_tipo_pet") == 0 || strcasecmp(campo, "codigo_tipo") == 0)
        return ler_codigo(valor, &registro->codigo_tipo_pet);
    printf("[ERRO] Campo desconhecido: %s\n", campo);
    return 0;
}

void insert(const char *cmd, int tipo_entidade, struct No_Pessoa **lp, struct No_Tipo_Pet **ltp, struct No_Pet **lpet) {
    char copia[512];
    if (!copiar_texto(copia, sizeof(copia), cmd)) return;
    char *p1 = strchr(copia, '(');
    char *p2 = p1 ? strchr(p1 + 1, ')') : NULL;
    char *p3 = p2 ? strchr(p2 + 1, '(') : NULL;
    char *p4 = p3 ? strrchr(p3 + 1, ')') : NULL;
    if (!p4) {
        printf("[ERRO Sintaxe INSERT] Confira os parenteses.\n");
        return;
    }
    *p2 = '\0';
    *p4 = '\0';
    char *colunas[10], *valores[10];
    int total = separar_itens(p1 + 1, colunas, 10);
    if (total < 1 || total != separar_itens(p3 + 1, valores, 10)) {
        printf("[ERRO Sintaxe INSERT] Confira as colunas e os valores.\n");
        return;
    }

    struct Pessoa pessoa = {0};
    struct Tipo_Pet tipo = {0};
    struct Pet pet = {0};
    int codigo = 0;
    for (int i = 0; i < total; i++) {
        char *campo = colunas[i], *valor = valores[i];
        limpar_aspas(valor);
        if (strcasecmp(campo, "codigo") == 0) {
            if (!ler_codigo(valor, &codigo)) return;
        } else if (tipo_entidade == 1) {
            if (!preencher_tipo(&tipo, campo, valor)) return;
        } else if (tipo_entidade == 2) {
            if (!preencher_pessoa(&pessoa, campo, valor)) return;
        } else if (!preencher_pet(&pet, campo, valor)) return;
    }
    if (tipo_entidade == 1) {
        tipo.codigo = codigo;
        inserir_tipo_pet(ltp, tipo);
    } else if (tipo_entidade == 2) {
        pessoa.codigo = codigo;
        inserir_pessoa(lp, pessoa);
    } else {
        pet.codigo = codigo;
        inserir_pet(lpet, pet, *lp, *ltp);
    }
}

char *localizar_where(char *texto) {
    char aspas = '\0';
    for (char *p = texto; *p; p++) {
        if (aspas) {
            if (*p == aspas) aspas = '\0';
        } else if (*p == '\'' || *p == '"') {
            aspas = *p;
        } else if (strncmp(p, " where ", 7) == 0) {
            return p;
        }
    }
    return NULL;
}

void update(char *cmd, char *copia_comando, int tipo_entidade, struct No_Pessoa *lp, struct No_Tipo_Pet *ltp, struct No_Pet *lpet) {
    char *set = strstr(copia_comando, " set ");
    char *where = set ? localizar_where(set + 5) : NULL;
    if (!where) {
        printf("[ERRO Sintaxe UPDATE] Confira SET e WHERE.\n");
        return;
    }
    int codigo;
    if (!ler_filtro(where + 7, &codigo)) return;
    cmd[where - copia_comando] = '\0';
    char *pares[10];
    int total = separar_itens(cmd + (set - copia_comando) + 5, pares, 10);
    if (total < 1) {
        printf("[ERRO Sintaxe UPDATE] Confira a lista de campos.\n");
        return;
    }

    struct Pessoa pessoa = {.codigo = codigo};
    struct Tipo_Pet tipo = {.codigo = codigo};
    struct Pet pet = {.codigo = codigo};
    for (int i = 0; i < total; i++) {
        char *campo = pares[i];
        char *igual = strchr(campo, '=');
        if (!igual) {
            printf("[ERRO Sintaxe UPDATE] Use campo = valor.\n");
            return;
        }
        *igual = '\0';
        char *valor = igual + 1;
        trim(campo);
        limpar_aspas(valor);
        if (tipo_entidade == 1) {
            if (!preencher_tipo(&tipo, campo, valor)) return;
        } else if (tipo_entidade == 2) {
            if (!preencher_pessoa(&pessoa, campo, valor)) return;
        } else if (!preencher_pet(&pet, campo, valor)) return;
    }
    if (tipo_entidade == 1) atualizar_tipo_pet(ltp, tipo);
    else if (tipo_entidade == 2) atualizar_pessoa(lp, pessoa);
    else atualizar_pet(lpet, pet, lp, ltp);
}

void executar_fila_operacoes(struct Fila_Comandos *f, int tipo_entidade, struct No_Pessoa **lp, struct No_Tipo_Pet **ltp, struct No_Pet **lpet) {
    while (!fila_vazia(f)) {
        char *cmd = desenfileirar(f);
        char copia_comando[512];
        strncpy(copia_comando, cmd, sizeof(copia_comando) - 1);
        copia_comando[sizeof(copia_comando) - 1] = '\0';
        for (int i = 0; copia_comando[i]; i++) copia_comando[i] = (char)tolower((unsigned char)copia_comando[i]);

        if (strncmp(copia_comando, "insert", 6) == 0) {
            insert(cmd, tipo_entidade, lp, ltp, lpet);
        } else if (strncmp(copia_comando, "update", 6) == 0) {
            update(cmd, copia_comando, tipo_entidade, *lp, *ltp, *lpet);
        } else if (strncmp(copia_comando, "delete", 6) == 0) {
            char *where = strstr(copia_comando, " where ");
            int codigo;
            if (where && ler_filtro(where + 7, &codigo)) {
                if (tipo_entidade == 1) remover_tipo_pet(ltp, codigo, *lpet);
                else if (tipo_entidade == 2) remover_pessoa(lp, codigo, *lpet);
                else remover_pet(lpet, codigo);
            }
        } else if (strncmp(copia_comando, "select", 6) == 0) {
            char *ordem = strstr(copia_comando, " order by ");
            int codigo = 0;
            if (ordem) {
                char *campo = ordem + 10;
                trim(campo);
                if (strcmp(campo, "nome") != 0 &&
                    !(tipo_entidade == 1 && strcmp(campo, "descricao") == 0)) {
                    printf("[ERRO] Campo de ordenacao invalido.\n");
                    free(cmd);
                    continue;
                }
                *ordem = '\0';
            }
            char *where = strstr(copia_comando, " where ");
            if (where && !ler_filtro(where + 7, &codigo)) {
                free(cmd);
                continue;
            }
            if (ordem) {
                if (tipo_entidade == 1) listar_tipos_pet_arvore(*ltp, codigo);
                else if (tipo_entidade == 2) listar_pessoas_arvore(*lp, codigo);
                else listar_pets_arvore(*lpet, codigo);
            } else if (where) {
                if (tipo_entidade == 1) imprimir_tipo_pet_codigo(*ltp, codigo);
                else if (tipo_entidade == 2) imprimir_pessoa_codigo(*lp, codigo);
                else imprimir_pet_codigo(*lpet, codigo);
            }
        }
        free(cmd);
    }
}

void liberar_fila(struct Fila_Comandos *f) {
    if (!f) return;
    while (!fila_vazia(f)) {
        free(desenfileirar(f));
    }
    free(f);
}
