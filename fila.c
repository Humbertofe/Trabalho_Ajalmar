#include <limits.h>
#ifdef _WIN32
#include <string.h>
#include <windows.h>
#define strcasecmp _stricmp
#else
#include <strings.h>
#include <wchar.h>
#include <wctype.h>
#endif

#include "fila.h"

/* 0 = EOF limpo; 1 = linha; -1 = entrada invalida; -2 = erro de E/S. */
int ler_linha(FILE *f, char *s, size_t cap) {
    size_t n = 0;
    int c, invalida = 0;
    while ((c = fgetc(f)) != EOF && c != '\n') {
        if (!c || n + 1 >= cap) invalida = 1;
        else s[n++] = (char)c;
    }
    if (ferror(f)) return -2;
    if (c == EOF && !n && !invalida) return 0;
    if (n && s[n-1] == '\r') n--;
    s[n] = 0;
    return invalida ? -1 : 1;
}

void trim(char *str) {
    char *start = str;
    while (isspace((unsigned char)*start)) start++;
    memmove(str, start, strlen(start) + 1);

    size_t len = strlen(str);
    while (len > 0 && (isspace((unsigned char)str[len - 1]))) {
        str[--len] = '\0';
    }
}

void limpar_aspas(char *str) {
    trim(str);
    size_t len = strlen(str);
    if (len >= 2 && ((str[0] == '\'' && str[len - 1] == '\'') || (str[0] == '"' && str[len - 1] == '"'))) {
        char delimitador = str[0];
        size_t j = 0;
        for (size_t i = 1; i < len - 1; i++) {
            str[j++] = str[i];
            if (str[i] == delimitador && i + 1 < len - 1 && str[i + 1] == delimitador) i++;
        }
        str[j] = 0;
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

struct Fila_Comandos* criar_fila(void) {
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

enum Operacao { INSERIR, ALTERAR, REMOVER, CONSULTAR };
struct Consulta {
    enum Operacao operacao;
    int entidade;
    size_t inicio_set, fim_set, inicio_filtro, inicio_ordem;
};

void pular_espacos(const char **p) {
    while (isspace((unsigned char)**p)) (*p)++;
}

int consumir(const char **p, const char *palavra) {
    size_t i = 0;
    while (palavra[i] && tolower((unsigned char)(*p)[i]) == palavra[i]) i++;
    if (palavra[i]) return 0;
    *p += i;
    return 1;
}

/* Um literal entre aspas pode conter espacos, virgulas e palavras reservadas. */
static const char *fim_valor(const char *p) {
    pular_espacos(&p);
    if (*p == 39 || *p == '"') {
        char aspas = *p++;
        while (*p) {
            if (*p++ == aspas) {
                if (*p != aspas) return p;
                p++;
            }
        }
        return NULL;
    }
    const char *inicio = p;
    while (*p && !isspace((unsigned char)*p) && !strchr(",()=;\"'", *p)) p++;
    if (p - inicio == 4 && tolower((unsigned char)inicio[0]) == 'n' &&
        tolower((unsigned char)inicio[1]) == 'u' && tolower((unsigned char)inicio[2]) == 'l' &&
        tolower((unsigned char)inicio[3]) == 'l') return NULL;
    return p == inicio ? NULL : p;
}

static int identificador(const char **p) {
    pular_espacos(p);
    if (!isalpha((unsigned char)**p) && **p != '_') return 0;
    while (isalnum((unsigned char)**p) || **p == '_') (*p)++;
    return 1;
}

static int simbolo(const char **p, char c) {
    pular_espacos(p);
    if (**p != c) return 0;
    (*p)++;
    return 1;
}

static int palavra(const char **p, const char *s) {
    pular_espacos(p);
    const char *fim = *p;
    if (!consumir(&fim, s) || isalnum((unsigned char)*fim) || *fim == '_') return 0;
    *p = fim;
    return 1;
}

static int par(const char **p) {
    if (!identificador(p) || !simbolo(p, '=')) return 0;
    const char *fim = fim_valor(*p);
    if (!fim) return 0;
    *p = fim;
    return 1;
}

static int analisar(const char *cmd, struct Consulta *c) {
    if (!cmd) return 0;
    const char *p = cmd;
    if (palavra(&p, "select")) {
        c->operacao = CONSULTAR;
        if (!simbolo(&p, '*') || !palavra(&p, "from")) return 0;
    } else if (palavra(&p, "insert")) {
        c->operacao = INSERIR;
        if (!palavra(&p, "into")) return 0;
    } else if (palavra(&p, "delete")) {
        c->operacao = REMOVER;
        if (!palavra(&p, "from")) return 0;
    } else if (palavra(&p, "update")) {
        c->operacao = ALTERAR;
    } else return 0;

    pular_espacos(&p);
    if (consumir(&p, "tipo_pet")) c->entidade = 1;
    else if (consumir(&p, "pessoa")) c->entidade = 2;
    else if (consumir(&p, "pet")) c->entidade = 3;
    else return 0;
    if (c->operacao != CONSULTAR && (isalnum((unsigned char)*p) || *p == '_')) return 0;

    if (c->operacao == INSERIR) {
        if (!simbolo(&p, '(')) return 0;
        do { if (!identificador(&p)) return 0; } while (simbolo(&p, ','));
        if (!simbolo(&p, ')') || !palavra(&p, "values") || !simbolo(&p, '(')) return 0;
        do { p = fim_valor(p); if (!p) return 0; } while (simbolo(&p, ','));
        if (!simbolo(&p, ')')) return 0;
    } else {
        if (c->operacao == ALTERAR) {
            if (!palavra(&p, "set")) return 0;
            c->inicio_set = (size_t)(p - cmd);
            do { if (!par(&p)) return 0; } while (simbolo(&p, ','));
            c->fim_set = (size_t)(p - cmd);
        }
        if (palavra(&p, "where")) {
            c->inicio_filtro = (size_t)(p - cmd);
            if (!identificador(&p) || !simbolo(&p, '=')) return 0;
            pular_espacos(&p);
            const char *numero = p + strspn(p, "0123456789");
            const char *ordem = numero;
            if (c->operacao == CONSULTAR && numero > p && palavra(&ordem, "order"))
                p = numero;
            else {
                p = fim_valor(p);
                if (!p) return 0;
            }
        } else if (c->operacao != CONSULTAR) return 0;
        pular_espacos(&p);
        if (c->operacao == CONSULTAR && *p && *p != ';') {
            c->inicio_ordem = (size_t)(p - cmd);
            if (!palavra(&p, "order") || !palavra(&p, "by")) return 0;
            if (!palavra(&p, "nome") && !(c->entidade == 1 && palavra(&p, "descricao"))) return 0;
        }
    }
    pular_espacos(&p);
    return !*p;
}

int validar_comando(const char *cmd) {
    struct Consulta consulta = {0};
    return analisar(cmd, &consulta);
}

void processar_script(struct Fila_Comandos *geral, struct Fila_Comandos *f_pes,
                      struct Fila_Comandos *f_tipo, struct Fila_Comandos *f_pet) {
    struct Fila_Comandos *filas[] = {NULL, f_tipo, f_pes, f_pet};
    while (!fila_vazia(geral)) {
        char *cmd = desenfileirar(geral);
        trim(cmd);
        size_t n = strlen(cmd);
        if (n && cmd[n-1] == ';') cmd[n-1] = 0;
        struct Consulta consulta = {0};
        if (analisar(cmd, &consulta)) enfileirar(filas[consulta.entidade], cmd);
        else printf("[SCRIPT] Comando invalido descartado: %s\n", cmd);
        free(cmd);
    }
}

int ler_codigo(const char *texto, int *codigo) {
    unsigned long numero = strtoul(texto, NULL, 10);
    
    if (!*texto || texto[strspn(texto, "0123456789")] ||
        numero == 0 || numero > INT_MAX) {
        puts("[ERRO] Informe um codigo inteiro positivo.");
        return 0;
    }
    *codigo = (int)numero;
    return 1;
}

enum Campo campo_do_filtro(int entidade, const char *nome) {
    if (strcasecmp(nome, "codigo") == 0) return CODIGO;
    if (strcasecmp(nome, "nome") == 0) return entidade == 1 ? DESCRICAO : NOME;
    if (entidade == 1 && strcasecmp(nome, "descricao") == 0) return DESCRICAO;
    if (entidade == 2) {
        if (strcasecmp(nome, "fone") == 0) return FONE;
        if (strcasecmp(nome, "endereco") == 0) return ENDERECO;
        if (strcasecmp(nome, "data_nascimento") == 0) return NASCIMENTO;
    }
    if (entidade == 3) {
        if (!strcasecmp(nome, "codigo_pes") || !strcasecmp(nome, "codigo_cli")) return DONO;
        if (!strcasecmp(nome, "codigo_tipo_pet") || !strcasecmp(nome, "codigo_tipo")) return TIPO;
    }
    return TODOS;
}

int copiar_texto(char *destino, size_t capacidade, const char *valor) {
    if (strlen(valor) >= capacidade) {
        printf("[ERRO] Texto maior que o campo permite.\n");
        return 0;
    }
    strcpy(destino, valor);
    return 1;
}

/* Compoe em UTF-8 as combinacoes usadas em nomes portugueses. */
static void compor_acentos(char *texto) {
    const char *bases[] = {"AEIOUaeiou", "Aa", "AEOaeo", "AOao", "Cc", "Uu"};
    const char *letras[] = {"ÁÉÍÓÚáéíóú", "Àà", "ÂÊÔâêô", "ÃÕãõ", "Çç", "Üü"};
    const unsigned char marcas[] = {0x81, 0x80, 0x82, 0x83, 0xA7, 0x88};
    char *destino = texto;
    for (char *p = texto; *p; p++) {
        int composta = 0;
        if ((unsigned char)p[1] == 0xCC) {
            for (size_t i = 0; i < sizeof marcas; i++) {
                const char *base = strchr(bases[i], *p);
                if (!base || (unsigned char)p[2] != marcas[i]) continue;
                memcpy(destino, letras[i] + 2 * (base - bases[i]), 2);
                destino += 2;
                p += 2;
                composta = 1;
                break;
            }
        }
        if (!composta) *destino++ = *p;
    }
    *destino = 0;
}

int copiar_nome(char *destino, size_t capacidade, const char *valor) {
    char texto[512];
    if (!copiar_texto(texto, sizeof texto, valor)) return 0;
    compor_acentos(texto);
    valor = texto;
    wchar_t nome[100];
#ifdef _WIN32
    int tamanho = MultiByteToWideChar(CP_UTF8, MB_ERR_INVALID_CHARS, valor, -1, nome, 100);
    if (!tamanho)
        tamanho = MultiByteToWideChar(GetConsoleCP(), 0, valor, -1, nome, 100);
    if (!tamanho) {
#else
    if (mbstowcs(nome, valor, 100) >= 100) {
#endif
        puts("[ERRO] Nome muito longo ou com codificacao invalida.");
        return 0;
    }

    int tem_letra = 0;
    size_t i;
    for (i = 0; nome[i]; i++) {
        if (nome[i] == L' ' || nome[i] == L'-' || nome[i] == 39 || nome[i] == 0x2019)
            continue;
#ifdef _WIN32
        if (!IsCharAlphaW(nome[i])) break;
#else
        if (!iswalpha(nome[i])) break;
#endif
        tem_letra = 1;
    }
    if (nome[i] || !tem_letra) {
        puts("[ERRO] Use letras no nome; espaco, hifen e apostrofo sao permitidos.");
        return 0;
    }
    return copiar_texto(destino, capacidade, valor);
}

int ler_filtro(char *condicao, int entidade, struct Filtro *filtro) {
    char *igual = strchr(condicao, '=');
    if (!igual) {
        puts("[ERRO] Use WHERE campo = valor.");
        return 0;
    }
    *igual = '\0';
    trim(condicao);
    filtro->campo = campo_do_filtro(entidade, condicao);
    char *valor = igual + 1;
    trim(valor);
    if (filtro->campo == TODOS || !*valor) {
        puts("[ERRO] Campo ou valor invalido no WHERE.");
        return 0;
    }
    limpar_aspas(valor);
    filtro->texto = valor;
    if (filtro->campo == NOME || filtro->campo == DESCRICAO) {
        if (!copiar_nome(filtro->nome, sizeof filtro->nome, valor)) return 0;
        filtro->texto = filtro->nome;
    }
    if (filtro->campo == NASCIMENTO) {
        if (!normalizar_data(valor, filtro->data)) return 0;
        filtro->texto = filtro->data;
    }
    if (filtro->campo == CODIGO || filtro->campo == DONO || filtro->campo == TIPO)
        return ler_codigo(valor, &filtro->numero);
    return 1;
}

int preencher_pessoa(struct Pessoa *registro, const char *campo, const char *valor) {
    if (strcasecmp(campo, "nome") == 0)
        return copiar_nome(registro->nome, sizeof(registro->nome), valor);
    if (strcasecmp(campo, "fone") == 0) {
        if (*valor && (!strpbrk(valor, "0123456789") || valor[strspn(valor, "0123456789 +()-")])) {
            puts("[ERRO] Telefone invalido.");
            return 0;
        }
        return copiar_texto(registro->fone, sizeof(registro->fone), valor);
    }
    if (strcasecmp(campo, "endereco") == 0)
        return copiar_texto(registro->endereco, sizeof(registro->endereco), valor);
    if (strcasecmp(campo, "data_nascimento") == 0)
        return normalizar_data(valor, registro->data_nascimento);
    printf("[ERRO] Campo desconhecido: %s\n", campo);
    return 0;
}

int preencher_tipo(struct Tipo_Pet *registro, const char *campo, const char *valor) {
    if (strcasecmp(campo, "descricao") == 0 || strcasecmp(campo, "nome") == 0)
        return copiar_nome(registro->descricao, sizeof(registro->descricao), valor);
    printf("[ERRO] Campo desconhecido: %s\n", campo);
    return 0;
}

int preencher_pet(struct Pet *registro, const char *campo, const char *valor) {
    if (strcasecmp(campo, "nome") == 0)
        return copiar_nome(registro->nome, sizeof(registro->nome), valor);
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
    int campos_usados[TIPO + 1] = {0};
    int codigo = 0;
    for (int i = 0; i < total; i++) {
        char *campo = colunas[i], *valor = valores[i];
        enum Campo id = campo_do_filtro(tipo_entidade, campo);
        if (id != TODOS && campos_usados[id]) {
            printf("[ERRO Sintaxe INSERT] Campo repetido: %s.\n", campo);
            return;
        }
        campos_usados[id] = 1;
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
        if (pessoa.codigo > 0 && pessoa.nome[0] && !pessoa.data_nascimento[0]) {
            if (buscar_pessoa(*lp, pessoa.codigo)) {
                printf("[ERRO Integridade] Codigo Pessoa %d ja existe.\n", pessoa.codigo);
                return;
            }
            char data[512];
            printf("Informe a data de nascimento de %s (dd/mm/aaaa ou dd/mm/aa): ", pessoa.nome);
            fflush(stdout);
            if (ler_linha(stdin, data, sizeof data) != 1) {
                puts("[ERRO] Cadastro requer data de nascimento.");
                return;
            }
            data[strcspn(data, "\r\n")] = '\0';
            if (!preencher_pessoa(&pessoa, "data_nascimento", data)) return;
        }
        inserir_pessoa(lp, pessoa);
    } else {
        pet.codigo = codigo;
        inserir_pet(lpet, pet, *lp, *ltp);
    }
}

void update(char *cmd, struct Consulta c, int tipo_entidade, struct No_Pessoa *lp,
            struct No_Tipo_Pet *ltp, struct No_Pet *lpet) {
    struct Filtro filtro = {0};
    if (!ler_filtro(cmd + c.inicio_filtro, tipo_entidade, &filtro)) return;
    cmd[c.fim_set] = 0;
    char *pares[10];
    int total = separar_itens(cmd + c.inicio_set, pares, 10);
    if (total < 1) {
        printf("[ERRO Sintaxe UPDATE] Confira a lista de campos.\n");
        return;
    }

    int usados[TIPO+1] = {0};
    int tem_fone = 0, tem_endereco = 0;
    struct Pessoa pessoa = {0};
    struct Tipo_Pet tipo = {0};
    struct Pet pet = {0};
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
        enum Campo id = campo_do_filtro(tipo_entidade, campo);
        if (usados[id]++) { puts("[ERRO] Campo repetido no UPDATE."); return; }
        trim(valor);
        if (!*valor) {
            puts("[ERRO Sintaxe UPDATE] Informe um valor depois de =.");
            return;
        }
        limpar_aspas(valor);
        if (tipo_entidade == 1) {
            if (!preencher_tipo(&tipo, campo, valor)) return;
        } else if (tipo_entidade == 2) {
            if (!preencher_pessoa(&pessoa, campo, valor)) return;
            if (strcasecmp(campo, "fone") == 0) tem_fone = 1;
            if (strcasecmp(campo, "endereco") == 0) tem_endereco = 1;
        } else if (!preencher_pet(&pet, campo, valor)) return;
    }
    int encontrados = 0;
    if (tipo_entidade == 1) {
        for (struct No_Tipo_Pet *n = ltp; n; n = n->prox) {
            if (!corresponde_tipo_pet(&n->info, filtro)) continue;
            encontrados++;
            tipo.codigo = n->info.codigo;
            if (!atualizar_tipo_pet(n, tipo)) return;
        }
    } else if (tipo_entidade == 2) {
        for (struct No_Pessoa *n = lp; n; n = n->prox) {
            if (!corresponde_pessoa(&n->info, filtro)) continue;
            encontrados++;
            pessoa.codigo = n->info.codigo;
            if (!atualizar_pessoa(n, pessoa, tem_fone, tem_endereco)) return;
        }
    } else if (tipo_entidade == 3) {
        for (struct No_Pet *n = lpet; n; n = n->prox) {
            if (!corresponde_pet(&n->info, filtro)) continue;
            encontrados++;
            pet.codigo = n->info.codigo;
            if (!atualizar_pet(n, pet, lp, ltp)) return;
        }
    }
    if (!encontrados) puts("[UPDATE] Nenhum registro encontrado.");
}

void executar_fila_operacoes(struct Fila_Comandos *f, int tipo_entidade, struct No_Pessoa **lp, struct No_Tipo_Pet **ltp, struct No_Pet **lpet) {
    while (!fila_vazia(f)) {
        char *cmd = desenfileirar(f);
        struct Consulta consulta = {0};
        if (!analisar(cmd, &consulta)) { free(cmd); continue; }
        if (consulta.operacao == INSERIR) {
            insert(cmd, tipo_entidade, lp, ltp, lpet);
        } else if (consulta.operacao == ALTERAR) {
            update(cmd, consulta, tipo_entidade, *lp, *ltp, *lpet);
        } else if (consulta.operacao == REMOVER) {
            struct Filtro filtro = {0};
            if (ler_filtro(cmd + consulta.inicio_filtro, tipo_entidade, &filtro)) {
                int encontrados = 0;
                if (tipo_entidade == 1) {
                    struct No_Tipo_Pet *n = *ltp;
                    while (n) {
                        struct No_Tipo_Pet *proximo = n->prox;
                        if (corresponde_tipo_pet(&n->info, filtro)) {
                            encontrados++;
                            remover_tipo_pet(ltp, n->info.codigo, *lpet);
                        }
                        n = proximo;
                    }
                } else if (tipo_entidade == 2) {
                    struct No_Pessoa *n = *lp;
                    while (n) {
                        struct No_Pessoa *proximo = n->prox;
                        if (corresponde_pessoa(&n->info, filtro)) {
                            encontrados++;
                            remover_pessoa(lp, n->info.codigo, *lpet);
                        }
                        n = proximo;
                    }
                } else if (tipo_entidade == 3) {
                    struct No_Pet *n = *lpet;
                    while (n) {
                        struct No_Pet *proximo = n->prox;
                        if (corresponde_pet(&n->info, filtro)) {
                            encontrados++;
                            remover_pet(lpet, n->info.codigo);
                        }
                        n = proximo;
                    }
                }
                if (!encontrados) puts("[DELETE] Nenhum registro encontrado.");
            }
        } else {
            struct Filtro filtro = {0};
            if (consulta.inicio_ordem) cmd[consulta.inicio_ordem] = '\0';
            if (consulta.inicio_filtro &&
                !ler_filtro(cmd + consulta.inicio_filtro, tipo_entidade, &filtro)) {
                free(cmd);
                continue;
            }
            if (consulta.inicio_ordem) {
                if (tipo_entidade == 1) listar_tipos_pet_arvore(*ltp, filtro);
                else if (tipo_entidade == 2) listar_pessoas_arvore(*lp, filtro);
                else listar_pets_arvore(*lpet, filtro);
            } else {
                int encontrados = 0;
                if (tipo_entidade == 1) {
                    for (struct No_Tipo_Pet *n = *ltp; n; n = n->prox) {
                        if (!corresponde_tipo_pet(&n->info, filtro)) continue;
                        encontrados++;
                        imprimir_tipo_pet_codigo(n, n->info.codigo);
                    }
                } else if (tipo_entidade == 2) {
                    for (struct No_Pessoa *n = *lp; n; n = n->prox) {
                        if (!corresponde_pessoa(&n->info, filtro)) continue;
                        encontrados++;
                        imprimir_pessoa_codigo(n, n->info.codigo);
                    }
                } else if (tipo_entidade == 3) {
                    for (struct No_Pet *n = *lpet; n; n = n->prox) {
                        if (!corresponde_pet(&n->info, filtro)) continue;
                        encontrados++;
                        imprimir_pet_codigo(n, n->info.codigo);
                    }
                }
                if (!encontrados) puts("[SELECT] Nenhum registro encontrado.");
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
