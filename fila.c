#include "fila.h"

static void trim(char *str) {
    char *start = str;
    while (isspace((unsigned char)*start)) start++;
    memmove(str, start, strlen(start) + 1);

    size_t len = strlen(str);
    while (len > 0 && (isspace((unsigned char)str[len - 1]) || str[len - 1] == ';')) {
        str[--len] = '\0';
    }
}

static void limpar_aspas(char *str) {
    trim(str);
    size_t len = strlen(str);
    if (len >= 2 && ((str[0] == '\'' && str[len - 1] == '\'') || (str[0] == '"' && str[len - 1] == '"'))) {
        memmove(str, str + 1, len - 2);
        str[len - 2] = '\0';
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
    struct No_Comando *novo = (struct No_Comando*) malloc(sizeof(struct No_Comando));
    if (!novo) {
        printf("[ERRO] Falha de alocacao ao enfileirar comando.\n");
        exit(1);
    }
    strncpy(novo->comando, cmd, sizeof(novo->comando) - 1);
    novo->comando[sizeof(novo->comando) - 1] = '\0';
    novo->prox = NULL;

    if (f->fim) f->fim->prox = novo;
    else f->inicio = novo;
    f->fim = novo;
}

char* desenfileirar(struct Fila_Comandos *f) {
    if (fila_vazia(f)) return NULL;
    struct No_Comando *aux = f->inicio;
    char *cmd = (char*) malloc(strlen(aux->comando) + 1);
    if (!cmd) {
        printf("[ERRO] Falha de alocacao ao desenfileirar.\n");
        exit(1);
    }
    strcpy(cmd, aux->comando);

    f->inicio = f->inicio->prox;
    if (!f->inicio) f->fim = NULL;
    free(aux);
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
            char lower[512];
            strncpy(lower, cmd, sizeof(lower) - 1);
            lower[sizeof(lower) - 1] = '\0';
            for (int i = 0; lower[i]; i++) lower[i] = (char)tolower((unsigned char)lower[i]);

            if (strstr(lower, "tipo_pet") != NULL) {
                enfileirar(f_tipo, cmd);
            } else if (strstr(lower, "pessoa") != NULL) {
                enfileirar(f_pes, cmd);
            } else if (strstr(lower, "pet") != NULL) {
                enfileirar(f_pet, cmd);
            }
        } else {
            printf("[SCRIPT] Comando invalido descartado: %s\n", cmd);
        }
        free(cmd);
    }
}

static void parse_insert(const char *cmd, int tipo_entidade, struct No_Pessoa **lp, struct No_Tipo_Pet **ltp, struct No_Pet **lpet) {
    const char *p1 = strchr(cmd, '(');
    const char *p2 = p1 ? strchr(p1 + 1, ')') : NULL;
    const char *p3 = p2 ? strchr(p2 + 1, '(') : NULL;
    const char *p4 = p3 ? strrchr(p3 + 1, ')') : NULL;

    if (!p1 || !p2 || !p3 || !p4) {
        printf("[ERRO Sintaxe INSERT] %s\n", cmd);
        return;
    }

    char cols_str[256], vals_str[256];
    strncpy(cols_str, p1 + 1, p2 - p1 - 1);
    cols_str[p2 - p1 - 1] = '\0';
    strncpy(vals_str, p3 + 1, p4 - p3 - 1);
    vals_str[p4 - p3 - 1] = '\0';

    char *cols[10], *vals[10];
    int n_cols = 0, n_vals = 0;

    char *tok = strtok(cols_str, ",");
    while (tok && n_cols < 10) {
        trim(tok);
        cols[n_cols++] = tok;
        tok = strtok(NULL, ",");
    }

    tok = strtok(vals_str, ",");
    while (tok && n_vals < 10) {
        limpar_aspas(tok);
        vals[n_vals++] = tok;
        tok = strtok(NULL, ",");
    }

    if (n_cols != n_vals) {
        printf("[ERRO Sintaxe INSERT] Numero de colunas diferente dos valores.\n");
        return;
    }

    if (tipo_entidade == 1) {
        struct Tipo_Pet tp;
        memset(&tp, 0, sizeof(struct Tipo_Pet));
        for (int i = 0; i < n_cols; i++) {
            if (strcasecmp(cols[i], "codigo") == 0) tp.codigo = atoi(vals[i]);
            else if (strcasecmp(cols[i], "descricao") == 0 || strcasecmp(cols[i], "nome") == 0)
                strncpy(tp.descricao, vals[i], sizeof(tp.descricao) - 1);
        }
        inserir_tipo_pet(ltp, tp);
    } else if (tipo_entidade == 2) {
        struct Pessoa p;
        memset(&p, 0, sizeof(struct Pessoa));
        for (int i = 0; i < n_cols; i++) {
            if (strcasecmp(cols[i], "codigo") == 0) p.codigo = atoi(vals[i]);
            else if (strcasecmp(cols[i], "nome") == 0) strncpy(p.nome, vals[i], sizeof(p.nome) - 1);
            else if (strcasecmp(cols[i], "fone") == 0) strncpy(p.fone, vals[i], sizeof(p.fone) - 1);
            else if (strcasecmp(cols[i], "endereco") == 0) strncpy(p.endereco, vals[i], sizeof(p.endereco) - 1);
            else if (strcasecmp(cols[i], "data_nascimento") == 0) strncpy(p.data_nascimento, vals[i], sizeof(p.data_nascimento) - 1);
        }
        inserir_pessoa(lp, p);
    } else if (tipo_entidade == 3) {
        struct Pet pt;
        memset(&pt, 0, sizeof(struct Pet));
        for (int i = 0; i < n_cols; i++) {
            if (strcasecmp(cols[i], "codigo") == 0) pt.codigo = atoi(vals[i]);
            else if (strcasecmp(cols[i], "codigo_cli") == 0 || strcasecmp(cols[i], "codigo_pes") == 0)
                pt.codigo_pes = atoi(vals[i]);
            else if (strcasecmp(cols[i], "nome") == 0) strncpy(pt.nome, vals[i], sizeof(pt.nome) - 1);
            else if (strcasecmp(cols[i], "codigo_tipo") == 0 || strcasecmp(cols[i], "codigo_tipo_pet") == 0)
                pt.codigo_tipo_pet = atoi(vals[i]);
        }
        inserir_pet(lpet, pt, *lp, *ltp);
    }
}

static void parse_update(const char *cmd, int tipo_entidade, struct No_Pessoa *lp, struct No_Tipo_Pet *ltp, struct No_Pet *lpet) {
    char copia[512];
    strncpy(copia, cmd, sizeof(copia) - 1);
    copia[sizeof(copia) - 1] = '\0';

    char lower[512];
    for (int i = 0; copia[i]; i++) lower[i] = (char)tolower((unsigned char)copia[i]);
    lower[strlen(copia)] = '\0';

    char *pos_set = strstr(lower, " set ");
    char *pos_where = strstr(lower, " where ");
    if (!pos_set || !pos_where) return;

    int offset_set = (int)(pos_set - lower) + 5;
    int offset_where = (int)(pos_where - lower);

    char set_part[256], where_part[128];
    strncpy(set_part, copia + offset_set, offset_where - offset_set);
    set_part[offset_where - offset_set] = '\0';
    strcpy(where_part, copia + offset_where + 7);

    int codigo_where = 0;
    char *eq_where = strchr(where_part, '=');
    if (eq_where) codigo_where = atoi(eq_where + 1);

    struct Pessoa p; memset(&p, 0, sizeof(struct Pessoa)); p.codigo = codigo_where;
    struct Tipo_Pet tp; memset(&tp, 0, sizeof(struct Tipo_Pet)); tp.codigo = codigo_where;
    struct Pet pt; memset(&pt, 0, sizeof(struct Pet)); pt.codigo = codigo_where;

    char *pair = strtok(set_part, ",");
    while (pair) {
        char *eq = strchr(pair, '=');
        if (eq) {
            *eq = '\0';
            char campo[64], valor[150];
            strcpy(campo, pair);
            strcpy(valor, eq + 1);
            trim(campo);
            limpar_aspas(valor);

            if (tipo_entidade == 1) {
                if (strcasecmp(campo, "descricao") == 0 || strcasecmp(campo, "nome") == 0)
                    strcpy(tp.descricao, valor);
            } else if (tipo_entidade == 2) {
                if (strcasecmp(campo, "nome") == 0) strcpy(p.nome, valor);
                else if (strcasecmp(campo, "fone") == 0) strcpy(p.fone, valor);
                else if (strcasecmp(campo, "endereco") == 0) strcpy(p.endereco, valor);
                else if (strcasecmp(campo, "data_nascimento") == 0) strcpy(p.data_nascimento, valor);
            } else if (tipo_entidade == 3) {
                if (strcasecmp(campo, "nome") == 0) strcpy(pt.nome, valor);
                else if (strcasecmp(campo, "codigo_cli") == 0 || strcasecmp(campo, "codigo_pes") == 0)
                    pt.codigo_pes = atoi(valor);
                else if (strcasecmp(campo, "codigo_tipo") == 0 || strcasecmp(campo, "codigo_tipo_pet") == 0)
                    pt.codigo_tipo_pet = atoi(valor);
            }
        }
        pair = strtok(NULL, ",");
    }

    if (tipo_entidade == 1) atualizar_tipo_pet(ltp, tp);
    else if (tipo_entidade == 2) atualizar_pessoa(lp, p);
    else if (tipo_entidade == 3) atualizar_pet(lpet, pt, lp, ltp);
}

void executar_fila_operacoes(struct Fila_Comandos *f, int tipo_entidade, struct No_Pessoa **lp, struct No_Tipo_Pet **ltp, struct No_Pet **lpet) {
    while (!fila_vazia(f)) {
        char *cmd = desenfileirar(f);
        char lower[512];
        strncpy(lower, cmd, sizeof(lower) - 1);
        lower[sizeof(lower) - 1] = '\0';
        for (int i = 0; lower[i]; i++) lower[i] = (char)tolower((unsigned char)lower[i]);

        if (strncmp(lower, "insert", 6) == 0) {
            parse_insert(cmd, tipo_entidade, lp, ltp, lpet);
        } else if (strncmp(lower, "update", 6) == 0) {
            parse_update(cmd, tipo_entidade, *lp, *ltp, *lpet);
        } else if (strncmp(lower, "delete", 6) == 0) {
            char *eq = strchr(lower, '=');
            if (eq) {
                int codigo = atoi(eq + 1);
                if (tipo_entidade == 1) remover_tipo_pet(ltp, codigo, *lpet);
                else if (tipo_entidade == 2) remover_pessoa(lp, codigo, *lpet);
                else if (tipo_entidade == 3) remover_pet(lpet, codigo);
            }
        } else if (strncmp(lower, "select", 6) == 0) {
            if (strstr(lower, "order by") != NULL) {
                if (tipo_entidade == 1) listar_tipos_pet_arvore(*ltp);
                else if (tipo_entidade == 2) listar_pessoas_arvore(*lp);
                else if (tipo_entidade == 3) listar_pets_arvore(*lpet);
            } else if (strstr(lower, "where") != NULL) {
                char *eq = strchr(lower, '=');
                if (eq) {
                    int codigo = atoi(eq + 1);
                    if (tipo_entidade == 1) imprimir_tipo_pet_codigo(*ltp, codigo);
                    else if (tipo_entidade == 2) imprimir_pessoa_codigo(*lp, codigo);
                    else if (tipo_entidade == 3) imprimir_pet_codigo(*lpet, codigo);
                }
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
