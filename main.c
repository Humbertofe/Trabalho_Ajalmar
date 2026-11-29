#ifdef _WIN32
#include <string.h>
#define strcasecmp _stricmp
#else
#include <strings.h>
#endif

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "pessoa.h"
#include "tipo_pet.h"
#include "pet.h"
#include "fila.h"

int ler_linha_comando(FILE *entrada, char *linha, int tamanho) {
    if (!fgets(linha, tamanho, entrada)) return 0;
    if (!strchr(linha, '\n')) {
        int c = fgetc(entrada);
        if (c != '\n' && c != EOF) {
            while (c != '\n' && c != EOF) c = fgetc(entrada);
            printf("[ERRO] Comando muito longo. Linha descartada.\n");
            linha[0] = '\0';
            return 1;
        }
    }
    linha[strcspn(linha, "\r\n")] = '\0';
    return 1;
}

void carregar_script_arquivo(struct Fila_Comandos *f, const char *caminho) {
    FILE *file = fopen(caminho, "r");
    if (!file) {
        printf("[ERRO] Nao foi possivel abrir o arquivo '%s'.\n", caminho);
        return;
    }
    char linha[512];
    int count = 0;
    while (ler_linha_comando(file, linha, sizeof(linha))) {
        if (strlen(linha) > 0) {
            enfileirar(f, linha);
            count++;
        }
    }
    fclose(file);
    printf("[OK] %d linhas carregadas do arquivo '%s'.\n", count, caminho);
}

void ler_script_usuario(struct Fila_Comandos *f) {
    char linha[512];
    printf("\nDigite os comandos SQL (digite 'FIM' em uma linha para executar):\n");
    while (1) {
        printf("SQL> ");
        if (!ler_linha_comando(stdin, linha, sizeof(linha))) break;
        if (strcasecmp(linha, "FIM") == 0) break;
        if (strlen(linha) > 0) {
            enfileirar(f, linha);
        }
    }
}

void carregar_script_padrao(struct Fila_Comandos *f) {
    enfileirar(f, "insert into tipo_pet(codigo, descricao) values(1, 'cachorro');");
    enfileirar(f, "insert into tipo_pet(codigo, descricao) values (2, 'gato');");
    enfileirar(f, "insert into pessoa (codigo, nome, fone, data_nascimento) values(1, 'joao', '859995566', '04/10/2002');");
    enfileirar(f, "insert into pessoa (codigo, nome, fone, endereco, data_nascimento) values (2, 'maria', '859996677', 'rua b, nr 202', '15/05/1999');");
    enfileirar(f, "insert into pet(codigo, codigo_cli, nome, codigo_tipo) values(1, 1, 'bilu', 2);");
    enfileirar(f, "insert into pessoa (codigo, nome, fone, data_nascimento) values (3, jose, '859997788', '04/10/2001');");
    enfileirar(f, "insert into pet(codigo, codigo_cli, nome, codigo_tipo) values (2, 1, 'brother', 1);");
    enfileirar(f, "insert into pet(codigo, codigo_cli, nome, codigo_tipo) values (3, 2, 'minie', 1);");
    enfileirar(f, "select * from pet where codigo = 3;");
    enfileirar(f, "delete from pet where codigo = 3;");
    enfileirar(f, "select * from pet order by nome;");
    enfileirar(f, "select * from pessoa order by nome;");
}

int main() {
    struct No_Pessoa *lista_pessoas = carregar_pessoas("pessoas.bin");
    struct No_Tipo_Pet *lista_tipos = carregar_tipos_pet("tipos_pet.bin");
    struct No_Pet *lista_pets = carregar_pets("pets.bin");

    struct Fila_Comandos *fila_geral = criar_fila();
    struct Fila_Comandos *fila_pessoas = criar_fila();
    struct Fila_Comandos *fila_tipos = criar_fila();
    struct Fila_Comandos *fila_pets = criar_fila();

    int opcao = 0;
    printf("==================================================\n");
    printf("   SISTEMA DE GERENCIAMENTO DE PETS (ED - IFCE)   \n");
    printf("==================================================\n");
    printf("1 - Ler script de um arquivo (.txt / .sql)\n");
    printf("2 - Digitar comandos manualmente no terminal\n");
    printf("3 - Executar script de exemplo do enunciado\n");
    printf("Escolha uma opcao: ");
    if (scanf("%d", &opcao) != 1) opcao = 3;
    getchar();

    if (opcao == 1) {
        char caminho[256];
        printf("Informe o nome/caminho do arquivo: ");
        if (fgets(caminho, sizeof(caminho), stdin)) {
            caminho[strcspn(caminho, "\r\n")] = '\0';
            carregar_script_arquivo(fila_geral, caminho);
        }
    } else if (opcao == 2) {
        ler_script_usuario(fila_geral);
    } else {
        carregar_script_padrao(fila_geral);
    }

    printf("\n--- VALIDANDO E DISTRIBUINDO COMANDOS ---\n");
    processar_script(fila_geral, fila_pessoas, fila_tipos, fila_pets);

    printf("\n--- EXECUTANDO OPERACOES NAS LISTAS ---\n");
    executar_fila_operacoes(fila_tipos, 1, &lista_pessoas, &lista_tipos, &lista_pets);
    executar_fila_operacoes(fila_pessoas, 2, &lista_pessoas, &lista_tipos, &lista_pets);
    executar_fila_operacoes(fila_pets, 3, &lista_pessoas, &lista_tipos, &lista_pets);

    salvar_pessoas("pessoas.bin", lista_pessoas);
    salvar_tipos_pet("tipos_pet.bin", lista_tipos);
    salvar_pets("pets.bin", lista_pets);

    liberar_pessoas(lista_pessoas);
    liberar_tipos_pet(lista_tipos);
    liberar_pets(lista_pets);
    liberar_fila(fila_geral);
    liberar_fila(fila_pessoas);
    liberar_fila(fila_tipos);
    liberar_fila(fila_pets);

    printf("\nDados salvos em 'pessoas.bin', 'tipos_pet.bin' e 'pets.bin'.\n");
    return 0;
}
